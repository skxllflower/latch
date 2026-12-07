#include "extract.h"

#include "bootstrap.h"
#include "paths.h"
#include "process.h"
#include "progress.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace latch {

namespace fs = std::filesystem;

#ifdef _WIN32
static fs::path path_from_utf8(const std::string& utf8) {
  return fs::path(utf8_to_utf16(utf8));
}
static std::string path_to_utf8(const fs::path& p) {
  return utf16_to_utf8(p.wstring());
}
#else
static fs::path path_from_utf8(const std::string& utf8) { return fs::path(utf8); }
static std::string path_to_utf8(const fs::path& p) { return p.string(); }
#endif

static std::string ytdlp_path() {
  return resolved_ytdlp();
}

static std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
  while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
  return s.substr(a, b - a);
}

namespace {

// What one yt-dlp invocation produced. The ladder inspects this to decide
// whether a rung succeeded and, on total failure, what to surface.
struct Attempt {
  int rc = -1;
  bool had_error = false;                // saw an "ERROR:" line
  bool fatal_error = false;              // saw one outside the thumbnail steps
  bool cancelled = false;                // user aborted mid-run
  std::string final_path;                // from LATCH_DONE (after_move)
  std::string last_error;                // the last "ERROR:" line, verbatim
  std::string error_step;                // the yt-dlp step it came from ("ThumbnailsConvertor")
  std::string step;                      // the latest "[Step]" line's tag
  std::vector<std::pair<std::string, std::string>> errors_seen;  // error line -> its step
  std::deque<std::string> raw_tail;      // trailing non-protocol output
};

// The tag of a yt-dlp status line ("[ThumbnailsConvertor] Converting ..." ->
// "ThumbnailsConvertor"); empty for any other line.
std::string step_tag(const std::string& line) {
  if (line.size() < 3 || line[0] != '[') return std::string();
  const size_t close = line.find(']');
  if (close == std::string::npos || close < 2 || close > 40) return std::string();
  for (size_t i = 1; i < close; ++i) {
    if (std::isspace(static_cast<unsigned char>(line[i]))) return std::string();
  }
  return line.substr(1, close - 1);
}

// The steps that only make the cover art. Their failure must not cost the
// media: yt-dlp still downloads it after a failed before-download thumbnail
// conversion, reports the error at the end and exits 1.
bool is_thumbnail_step(const std::string& step) {
  return step == "ThumbnailsConvertor" || step == "EmbedThumbnail";
}

// "Preprocessing: X" / "Postprocessing: X" (yt-dlp's wrapper for a failed
// post-processor, which names no step): the message after the prefix, or
// empty when the line is another kind of error.
std::string pp_message(const std::string& error_line, bool* before_download = nullptr) {
  std::string s = error_line;
  if (s.rfind("ERROR: ", 0) == 0) s = s.substr(7);
  static const std::string kPre = "Preprocessing: ", kPost = "Postprocessing: ";
  if (s.rfind(kPre, 0) == 0) {
    if (before_download) *before_download = true;
    return s.substr(kPre.size());
  }
  if (s.rfind(kPost, 0) == 0) {
    if (before_download) *before_download = false;
    return s.substr(kPost.size());
  }
  return std::string();
}

// What a yt-dlp post-processor does, in the words the error shows (empty: a
// step this list does not know, or a tag that is no post-processor's).
std::string step_words(const std::string& step) {
  if (step == "ThumbnailsConvertor") return "converting the thumbnail";
  if (step == "EmbedThumbnail")      return "embedding the thumbnail";
  if (step == "Merger")              return "merging the video and audio";
  if (step == "Metadata")            return "writing the tags";
  if (step == "ExtractAudio")        return "extracting the audio";
  if (step == "VideoConvertor" || step == "VideoRemuxer") return "converting the video";
  if (step.rfind("Fixup", 0) == 0)   return "repairing the downloaded stream";
  if (step == "MoveFiles")           return "moving the finished file";
  return std::string();
}

// The human-readable cause of a failed attempt: the yt-dlp/ffmpeg error line
// if there was one, else the last thing the child printed, else the exit code.
// A post-processor's error says which step failed: yt-dlp's own line is only
// "Preprocessing: Conversion failed!" (ffmpeg's last stderr line).
std::string essence_of(const Attempt& at) {
  if (!at.last_error.empty()) {
    bool before = false;
    const std::string msg = pp_message(at.last_error, &before);
    if (msg.empty()) return at.last_error;
    const std::string words = step_words(at.error_step);
    if (words.empty()) {
      return std::string(before ? "a yt-dlp step before the download"
                                : "a yt-dlp step after the download") + " failed: " + msg;
    }
    return words + " failed (yt-dlp " + at.error_step + "): " + msg;
  }
  for (auto it = at.raw_tail.rbegin(); it != at.raw_tail.rend(); ++it) {
    if (!it->empty()) return *it;
  }
  return "exit " + std::to_string(at.rc);
}

// The attempt delivered its media: a file landed and no error touched more
// than the cover art.
bool attempt_landed(const Attempt& at) {
  return !at.final_path.empty() && !at.fatal_error;
}

// --crop-thumbnail: a centred square as wide and tall as the picture's SHORT
// side. (iw+ih-abs(iw-ih))/2 is min(iw,ih) written comma-free: every comma
// inside -vf is a filtergraph separator, and an escaped one (\,) loses its
// backslash to yt-dlp's shlex split of --ppa. It used to be crop=ih:ih, which
// asks for more width than a portrait picture has (an X / TikTok / Shorts
// thumbnail, 675x1200), so ffmpeg failed and so did the whole download.
const char* const kCropThumbnailPpa =
    "ThumbnailsConvertor+ffmpeg_o:-vf crop=(iw+ih-abs(iw-ih))/2:(iw+ih-abs(iw-ih))/2";

// One rung of a resilience ladder: a human label for the log and the yt-dlp
// -f selector it tries. Shared by the audio and video ladders below.
struct Rung {
  std::string label;
  std::string selector;
};

// Target container + ffmpeg encoder for a rung-3 local extraction. `codec_args`
// empty means "let the muxer pick the default encoder for the extension".
struct AudioTarget {
  std::string ext;
  std::vector<std::string> codec_args;
};

AudioTarget audio_target_for(const std::string& fmt) {
  if (fmt == "mp3")                  return {"mp3",  {"-c:a", "libmp3lame", "-q:a", "2"}};
  if (fmt == "m4a" || fmt == "aac")  return {"m4a",  {"-c:a", "aac", "-b:a", "192k"}};
  if (fmt == "opus")                 return {"opus", {"-c:a", "libopus", "-b:a", "160k"}};
  if (fmt == "ogg" || fmt == "vorbis") return {"ogg", {"-c:a", "libvorbis", "-q:a", "5"}};
  if (fmt == "flac")                 return {"flac", {"-c:a", "flac"}};
  if (fmt == "wav")                  return {"wav",  {"-c:a", "pcm_s16le"}};
  // Unknown label: trust the extension to drive ffmpeg's default encoder.
  return {fmt.empty() ? "m4a" : fmt, {}};
}

// Extension a raw stream copy can safely land in, keyed by ffprobe codec_name.
// Empty = no clean copy container known, so the caller transcodes instead.
// PCM keeps its bytes: little-endian in WAV, big-endian (an AIFF's) in AIFF;
// it used to fall to MP3, a lossy copy of a lossless source.
std::string copy_ext_for_codec(const std::string& codec) {
  if (codec == "aac" || codec == "alac") return "m4a";
  if (codec == "mp3")                    return "mp3";
  if (codec == "opus")                   return "opus";
  if (codec == "vorbis")                 return "ogg";
  if (codec == "flac")                   return "flac";
  if (codec == "ac3")                    return "ac3";
  if (codec == "pcm_s16le" || codec == "pcm_s24le" || codec == "pcm_s32le" ||
      codec == "pcm_u8"    || codec == "pcm_f32le" || codec == "pcm_f64le" ||
      codec == "pcm_alaw"  || codec == "pcm_mulaw")
    return "wav";
  if (codec == "pcm_s16be" || codec == "pcm_s24be" || codec == "pcm_s32be" ||
      codec == "pcm_f32be" || codec == "pcm_f64be" || codec == "pcm_s8")
    return "aiff";
  return "";
}

// --audio-quality as yt-dlp's own -x would apply it (FFmpegExtractAudioPP):
// 0..10 is VBR (0 = best), above 10 (or "128K") a bitrate in kbps. libopus has
// no VBR scale, so 0..10 maps onto 256..64 kbps. Empty when the value does not
// parse or the encoder takes none (flac, pcm).
std::vector<std::string> quality_args(const std::string& encoder, const std::string& quality) {
  std::string q = trim(quality);
  if (!q.empty() && (q.back() == 'k' || q.back() == 'K')) q.pop_back();
  double v = 0.0;
  try {
    size_t used = 0;
    v = std::stod(q, &used);
    if (used != q.size()) return {};
  } catch (...) {
    return {};
  }
  if (v < 0.0) return {};
  const bool lossy = encoder == "libmp3lame" || encoder == "aac" ||
                     encoder == "libopus" || encoder == "libvorbis";
  if (!lossy) return {};
  auto num = [](double x) { char b[32]; std::snprintf(b, sizeof(b), "%g", x); return std::string(b); };
  if (v > 10.0) return {"-b:a", num(v) + "k"};
  if (encoder == "libmp3lame") return {"-q:a", num(v)};
  if (encoder == "libvorbis")  return {"-q:a", num(10.0 - v)};
  if (encoder == "aac")        return {"-q:a", num(4.0 - 0.39 * v)};
  return {"-b:a", num(256.0 - 19.2 * v) + "k"};
}

// The first regular file directly in `dir` (none: empty).
fs::path first_file_in(const fs::path& dir) {
  std::error_code ec;
  for (auto& e : fs::directory_iterator(dir, ec)) {
    if (e.is_regular_file(ec)) return e.path();
  }
  return fs::path();
}

std::string probe_audio_codec(const std::string& file) {
  std::vector<std::string> argv = {
    resolved_ffprobe(),
    "-v", "error",
    "-select_streams", "a:0",
    "-show_entries", "stream=codec_name",
    "-of", "default=nokey=1:noprint_wrappers=1",
    file,
  };
  std::string codec;
  run_subprocess(argv, [&](const std::string& line) {
    std::string t = trim(line);
    if (codec.empty() && !t.empty()) codec = t;
  });
  return codec;
}

// remove_all a directory tree when it goes out of scope unless disarmed.
struct DirSweeper {
  fs::path dir;
  bool armed = true;
  ~DirSweeper() {
    if (armed) { std::error_code ec; fs::remove_all(dir, ec); }
  }
};

// Creates `p` empty, failing when anything is there already (atomic: two
// processes never both get it).
bool create_exclusive(const fs::path& p) {
#ifdef _WIN32
  HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  CloseHandle(h);
  return true;
#else
  int fd = ::open(p.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
  if (fd < 0) return false;
  ::close(fd);
  return true;
#endif
}

// Claims `dir/stem.ext`, else `dir/stem (1).ext`, `(2)`... by creating it
// empty. Two links with one title (at once or one after the other) each get a
// name of their own; checking with exists() let two parallel extracts pick the
// same free name and the second write over the first. `ext` keeps its dot.
// Empty when the folder takes no new file at all.
fs::path reserve_unique(const fs::path& dir, const std::string& stem, const std::string& ext) {
  for (int n = 0; n < 10000; ++n) {
    fs::path p = dir / path_from_utf8(n ? stem + " (" + std::to_string(n) + ")" + ext : stem + ext);
    if (create_exclusive(p)) return p;
    std::error_code ec;
    if (!fs::exists(p, ec)) return fs::path();
  }
  return fs::path();
}

bool is_image_ext(std::string x) {
  std::transform(x.begin(), x.end(), x.begin(),
    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return x == ".png" || x == ".jpg" || x == ".jpeg" || x == ".webp";
}

bool is_partial_ext(const std::string& x) {
  return x == ".part" || x == ".ytdl" || x == ".temp";
}

// Moves `from` onto the reserved `to` (a rename on one drive; a copy if that
// fails). False leaves `to` removed.
bool move_onto(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  fs::rename(from, to, ec);
  if (!ec) return true;
  ec.clear();
  fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
  if (!ec) return true;
  fs::remove(to, ec);
  return false;
}

// Moves what a video download left in `stage` into `out_dir`, each media file
// under a name of its own (reserve_unique) and its thumbnail under the same
// stem. Returns the media file `reported` names (yt-dlp's %(filepath)s), else
// the last one moved; empty when none landed.
fs::path settle_staged(const fs::path& stage, const fs::path& out_dir, const std::string& reported) {
  std::vector<fs::path> media, images;
  std::error_code ec;
  for (auto& e : fs::directory_iterator(stage, ec)) {
    if (!e.is_regular_file(ec)) continue;
    const std::string x = path_to_utf8(e.path().extension());
    if (is_partial_ext(x)) continue;
    (is_image_ext(x) ? images : media).push_back(e.path());
  }
  const std::string want = path_to_utf8(path_from_utf8(reported).filename());
  fs::path chosen, last;
  std::vector<bool> paired(images.size(), false);
  for (const fs::path& m : media) {
    const std::string stem = path_to_utf8(m.stem());
    fs::path to = reserve_unique(out_dir, stem, path_to_utf8(m.extension()));
    if (to.empty() || !move_onto(m, to)) continue;
    last = to;
    if (path_to_utf8(m.filename()) == want) chosen = to;
    for (size_t i = 0; i < images.size(); ++i) {
      if (paired[i] || path_to_utf8(images[i].stem()) != stem) continue;
      paired[i] = true;
      fs::path side = to;
      side.replace_extension(images[i].extension());
      if (create_exclusive(side)) {
        if (!move_onto(images[i], side)) progress_log("rung", "thumbnail not written: " + path_to_utf8(side));
      } else {
        progress_log("rung", "thumbnail not written: " + path_to_utf8(side) + " exists");
      }
    }
  }
  for (size_t i = 0; i < images.size(); ++i) {
    if (paired[i]) continue;
    fs::path to = reserve_unique(out_dir, path_to_utf8(images[i].stem()), path_to_utf8(images[i].extension()));
    if (!to.empty()) move_onto(images[i], to);
  }
  return chosen.empty() ? last : chosen;
}

}  // namespace

ExtractResult extract(const std::string& url,
                      const std::string& output_dir,
                      const ExtractOptions& opts) {
  if (!ensure_required()) {
    progress_error("required binary (yt-dlp / ffmpeg) not available; bootstrap failed");
    return ExtractResult::BootstrapFailed;
  }

  fs::path out_dir_path = path_from_utf8(output_dir);
  std::error_code ec;
  fs::create_directories(out_dir_path, ec);

  if (!fs::exists(path_from_utf8(ytdlp_path()), ec)) {
    progress_error("yt-dlp.exe not found; run `latch bootstrap` first");
    return ExtractResult::YtdlpMissing;
  }

  progress_start(url);

  std::string out_template = path_to_utf8(out_dir_path / "%(title)s.%(ext)s");

  // Base argv shared by every mode and every rung: process-hermetic flags,
  // vendor cache dir, the progress/print protocol, and the resolved ffmpeg.
  //
  // --js-runtimes deno --js-runtimes node:
  //   YouTube's "n-parameter" challenge needs a JS runtime to solve; without
  //   one yt-dlp sees only a restricted format set for some videos and format
  //   selection fails outright. We try deno first (yt-dlp's preferred) then
  //   Node, both from PATH; if neither is installed yt-dlp falls back to
  //   clients that don't require nsig, which is exactly the case the download
  //   ladder below exists to recover from.
  std::vector<std::string> base = {
    ytdlp_path(),
    "--ignore-config",
    "--encoding", "utf-8",   // (piped, yt-dlp writes the ANSI code page: CJK and the rest became nothing)
    "--cache-dir", ytdlp_cache_dir(),
    "--no-warnings",
    "--no-colors",
    "--newline",
    // (--print alone implies --quiet, which hides the "[Step] ..." lines: a
    // failed post-processor's error would not say which step it was)
    "--no-quiet",
    "--progress",
    "--js-runtimes", "deno",
    "--js-runtimes", "node",
    "--ffmpeg-location", resolved_ffmpeg(),
    "--progress-template",
    "download:LATCH_PROG\t%(progress._percent_str)s\t%(progress._speed_str)s\t%(progress._eta_str)s",
    "--print", "before_dl:LATCH_INFO\t%(title)s\t%(duration)s",
    "--print", "after_move:LATCH_DONE\t%(filepath)s",
  };

  if (opts.restrict_filenames) {
    // ASCII-only, space-free names so a reported %(filepath)s round-trips
    // byte-for-byte (used by the chop window's internal temp downloads).
    base.push_back("--restrict-filenames");
  }
  if (opts.no_playlist) {
    base.push_back("--no-playlist");
  } else {
    base.push_back("--yes-playlist");
  }
  if (!opts.cookies_from_browser.empty()) {
    base.push_back("--cookies-from-browser");
    base.push_back(opts.cookies_from_browser);
  }
  if (!opts.cookies_file.empty()) {
    base.push_back("--cookies");
    base.push_back(opts.cookies_file);
  }
  if (!opts.section.empty()) {
    base.push_back("--download-sections");
    base.push_back(std::string("*") + opts.section);
    base.push_back("--force-keyframes-at-cuts");
  }

  // Post-processing extras for video mode, where yt-dlp owns the output. Audio
  // mode encodes locally: it asks yt-dlp for the tags and the thumbnail only and
  // carries them into the file itself (below).
  std::vector<std::string> extras;
  if (!opts.audio_quality.empty()) {
    extras.push_back("--audio-quality");
    extras.push_back(opts.audio_quality);
  }
  if (opts.embed_metadata) {
    extras.push_back("--embed-metadata");
  }
  const bool touches_thumbnail = opts.write_thumbnail || opts.embed_thumbnail;
  if (opts.write_thumbnail) {
    extras.push_back("--write-thumbnail");
  }
  if (touches_thumbnail) {
    extras.push_back("--convert-thumbnails");
    extras.push_back("png");
    if (opts.crop_thumbnail) {
      extras.push_back("--ppa");
      extras.push_back(kCropThumbnailPpa);
    }
  }
  if (opts.embed_thumbnail) {
    extras.push_back("--embed-thumbnail");
  }

  using clock = std::chrono::steady_clock;
  auto now_ms = [] {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
             clock::now().time_since_epoch()).count();
  };
  auto fmt1 = [](double v) {
    char b[32]; std::snprintf(b, sizeof(b), "%.1f", v); return std::string(b);
  };

  // Run one yt-dlp invocation, streaming its progress/info to the GUI and
  // capturing the outcome. `phase` labels the stall log ("resolving" until the
  // first byte, then "downloading"). Does NOT emit the terminal done/error
  // event: the ladder decides that after inspecting the result.
  auto run_ytdlp = [&](const std::vector<std::string>& argv) -> Attempt {
    Attempt at;

    // Log the exact invocation (cookie file path redacted) so a failed or slow
    // download names itself in the log stream.
    {
      std::string summary;
      summary.reserve(512);
      for (size_t i = 0; i < argv.size(); ++i) {
        if (i) summary += ' ';
        if (i > 0 && argv[i - 1] == "--cookies") { summary += "<redacted>"; continue; }
        summary += argv[i];
      }
      progress_log("invoke", summary);
    }

    const size_t kRawTailMax = 12;
    long long last_activity  = now_ms();
    long long last_stall_log = 0;
    bool      downloading    = false;
    auto t0 = clock::now();

    auto on_idle = [&] {
      long long n = now_ms();
      if (n - last_activity >= 30000 && n - last_stall_log >= 30000) {
        last_stall_log = n;
        progress_log("stall",
          "no progress for " + std::to_string((n - last_activity) / 1000) +
          "s (phase: " + (downloading ? "downloading" : "resolving") + ")");
      }
    };

    at.rc = run_subprocess(argv, [&](const std::string& line) {
      last_activity = now_ms();
      if (line.rfind("LATCH_PROG\t", 0) == 0) {
        downloading = true;
        std::string rest = line.substr(11);
        std::string parts[3];
        size_t pi = 0, start = 0;
        for (size_t j = 0; j < rest.size() && pi < 3; ++j) {
          if (rest[j] == '\t') {
            parts[pi++] = rest.substr(start, j - start);
            start = j + 1;
          }
        }
        if (pi < 3) parts[pi] = rest.substr(start);

        double percent = 0.0;
        std::string pct = trim(parts[0]);
        auto pct_pos = pct.find('%');
        if (pct_pos != std::string::npos) pct = pct.substr(0, pct_pos);
        try { percent = std::stod(pct); } catch (...) {}

        progress_update(percent, trim(parts[1]), trim(parts[2]));
        return;
      }
      if (line.rfind("LATCH_INFO\t", 0) == 0) {
        downloading = true;
        std::string rest = line.substr(11);
        std::string title = rest;
        double duration = 0.0;
        auto tab = rest.find('\t');
        if (tab != std::string::npos) {
          title = rest.substr(0, tab);
          std::string dur = trim(rest.substr(tab + 1));
          if (dur != "NA") {
            try { duration = std::stod(dur); } catch (...) {}
          }
        }
        progress_info(title, duration);
        return;
      }
      if (line.rfind("LATCH_DONE\t", 0) == 0) {
        at.final_path = line.substr(11);
        return;
      }
      if (line.rfind("ERROR:", 0) == 0) {
        // The step the error belongs to is the latest "[Step]" line, except
        // that yt-dlp repeats a failed before-download step's error at the
        // end, after other steps' lines: a repeat keeps its first step.
        std::string step = at.step;
        bool repeat = false;
        for (const auto& e : at.errors_seen) {
          if (e.first == line) { step = e.second; repeat = true; break; }
        }
        if (!repeat) at.errors_seen.emplace_back(line, step);
        at.last_error = line;
        at.error_step = step;
        at.had_error = true;
        if (pp_message(line).empty() || !is_thumbnail_step(step)) at.fatal_error = true;
        // fall through so the error also lands in the tail buffer
      } else {
        const std::string tag = step_tag(line);
        if (!tag.empty()) at.step = tag;
      }
      at.raw_tail.push_back(line);
      if (at.raw_tail.size() > kRawTailMax) at.raw_tail.pop_front();
    }, on_idle);

    double elapsed_s = std::chrono::duration<double>(clock::now() - t0).count();

    if (was_cancelled()) {
      at.cancelled = true;
      progress_log("cancelled",
        "yt-dlp cancelled after " + fmt1(elapsed_s) + "s (exit " +
        std::to_string(at.rc) + ")");
      return at;
    }

    if (!attempt_landed(at)) {
      progress_log("failed",
        "yt-dlp exit " + std::to_string(at.rc) + " after " + fmt1(elapsed_s) + "s");
      for (const auto& l : at.raw_tail) progress_log("stderr", l);
    } else if (at.had_error) {
      // (the picture as downloaded stays the cover when only its conversion failed)
      progress_log("done", "yt-dlp landed the media in " + fmt1(elapsed_s) +
        "s (exit " + std::to_string(at.rc) + ") but " + essence_of(at));
    } else {
      progress_log("done", "yt-dlp ok in " + fmt1(elapsed_s) + "s (exit " +
        std::to_string(at.rc) + ")");
    }
    return at;
  };

  // A persisted browser-cookie profile can occasionally make YouTube expose a
  // restricted player manifest with none of the otherwise-public formats.
  // Keep cookies for authenticated/private media, but when yt-dlp specifically
  // reports that the requested format is unavailable, retry the same request
  // once without either cookie source. Chop does not normally pass the saved
  // GUI cookie preference, which is why the same public URL could work there
  // while failing every selector in the main extractor.
  auto run_ytdlp_with_cookie_format_fallback =
      [&](const std::vector<std::string>& argv) -> Attempt {
    Attempt at = run_ytdlp(argv);
    if (at.cancelled || attempt_landed(at)) return at;

    std::string cause = essence_of(at);
    std::transform(cause.begin(), cause.end(), cause.begin(),
      [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (cause.find("requested format is not available") == std::string::npos) {
      return at;
    }

    std::vector<std::string> cookie_free;
    cookie_free.reserve(argv.size());
    bool removed_cookies = false;
    for (size_t i = 0; i < argv.size(); ++i) {
      if (argv[i] == "--cookies" || argv[i] == "--cookies-from-browser") {
        removed_cookies = true;
        if (i + 1 < argv.size()) ++i;
        continue;
      }
      cookie_free.push_back(argv[i]);
    }
    if (!removed_cookies) return at;

    progress_log("rung",
      "cookie-backed format manifest unavailable; retrying without cookies");
    return run_ytdlp(cookie_free);
  };

  // Build argv for one VIDEO rung: a muxed/merged download yt-dlp writes
  // straight to out_template. This IS the media a chop session wants (its
  // audio companion is pulled later by `latch clip --preview`), so unlike the
  // audio ladder there is no local re-extract step — the rungs just relax the
  // format selector.
  auto build_video_argv = [&](const std::string& selector) {
    std::vector<std::string> argv = base;
    argv.insert(argv.end(), extras.begin(), extras.end());
    argv.push_back("-o");
    argv.push_back(out_template);
    argv.push_back("-f");
    argv.push_back(selector);
    if (!opts.video_format.empty()) {
      argv.push_back("--merge-output-format");
      argv.push_back(opts.video_format);
    }
    argv.push_back(url);
    return argv;
  };

  // Try each selector rung in turn; first success wins. Every rung is its OWN
  // yt-dlp invocation with its own receipts, so an extractor error that aborts
  // one selector (not merely a format-unavailable) still lets the next rung
  // recover — yt-dlp's in-selector `A/B/C` chaining can't do that. Returns:
  //    1  a rung landed a file (progress_done already emitted)
  //    0  every rung failed (last_essence holds the cause to surface)
  //   -1  the user cancelled mid-rung
  auto run_ladder = [&](const std::vector<Rung>& rungs,
                        const std::function<std::vector<std::string>(const std::string&)>& build,
                        std::string& last_essence, std::string& landed) -> int {
    for (const auto& r : rungs) {
      progress_log("rung", r.label + ": -f " + r.selector);
      Attempt at = run_ytdlp_with_cookie_format_fallback(build(r.selector));
      if (at.cancelled) return -1;
      if (attempt_landed(at)) {
        landed = at.final_path;
        return 1;
      }
      last_essence = essence_of(at);
      progress_log("rung", r.label + " failed: " + last_essence);
    }
    return 0;
  };

  // ---- Video mode: resilience ladder (mirrors audio, first success wins) ---
  // Chop was failing here: the old video path was a SINGLE yt-dlp attempt, so
  // one aborted extraction sank the whole session with no recovery — while the
  // audio path already laddered. Each rung below is a fresh invocation that
  // relaxes the selector: the quality target first, then any merge, then a
  // bare `best` single muxed stream as the last resort.
  if (opts.video) {
    std::vector<Rung> vrungs;
    if (opts.video_max_height > 0) {
      // A height cap means this is the chop window's low-res PREVIEW proxy, and
      // the preview is played by the native decoder (`lathe decode-server`), NOT
      // <video>. That decoder has no software AV1 path — on macOS AV1 is
      // hardware-only ("Your platform doesn't support hardware accelerated AV1
      // decoding" -> zero frames -> a black pane while audio still plays). But
      // YouTube's `bestvideo` under any height cap is usually AV1/VP9, so the
      // proxy has to be pinned to H.264 (avc1) or the preview never paints.
      // rung 1 prefers avc1; the any-codec rungs below still recover if a link
      // truly has no H.264 (rare on YouTube; the HD export path stays uncapped
      // best and is decoder-agnostic, so quality there is unaffected).
      const std::string cap =
          std::string("[height<=") + std::to_string(opts.video_max_height) + "]";
      vrungs.push_back({std::string("1/4 ") + std::to_string(opts.video_max_height) +
                          "p H.264 preview (avc1)",
                        std::string("bestvideo[vcodec^=avc1]") + cap +
                          "+bestaudio/best[vcodec^=avc1]" + cap});
      vrungs.push_back({std::string("2/4 ") + std::to_string(opts.video_max_height) +
                          "p (bestvideo+bestaudio, any codec)",
                        std::string("bestvideo") + cap + "+bestaudio/best" + cap});
      vrungs.push_back({"3/4 uncapped bestvideo+bestaudio", "bestvideo*+bestaudio/best"});
      vrungs.push_back({"4/4 best (any single muxed stream)", "best"});
    } else {
      vrungs.push_back({"1/2 bestvideo+bestaudio", "bestvideo*+bestaudio/best"});
      vrungs.push_back({"2/2 best (any single muxed stream)", "best"});
    }

    std::string last_essence;
    // yt-dlp writes into a staging folder inside the output folder (one drive:
    // the move out is a rename), never into the output folder itself: there a
    // file of the same title was "already downloaded" to it, so a second link
    // with that title came back as the first link's file.
    const fs::path stage = out_dir_path / path_from_utf8(".latch-" + unique_token());
    fs::create_directories(stage, ec);
#ifdef _WIN32
    SetFileAttributesW(stage.c_str(), FILE_ATTRIBUTE_HIDDEN);
#endif
    DirSweeper stage_sweeper{stage};
    out_template = path_to_utf8(stage / "%(title)s.%(ext)s");
    auto staged_argv = [&](const std::string& selector) {
      std::error_code sec;   // (a failed rung's pieces never ride out with the next one's file)
      for (auto& e : fs::directory_iterator(stage, sec)) fs::remove_all(e.path(), sec);
      return build_video_argv(selector);
    };
    std::string landed;
    int rc = run_ladder(vrungs, staged_argv, last_essence, landed);
    if (rc < 0) { progress_cancelled(); return ExtractResult::Cancelled; }
    if (rc == 1) {
      const fs::path out = settle_staged(stage, out_dir_path, landed);
      if (!out.empty()) {
        progress_done(path_to_utf8(out));
        return ExtractResult::Ok;
      }
      last_essence = "the download could not be moved into " + output_dir;
    }
    progress_error("all video download methods failed. last error: " +
      (last_essence.empty() ? std::string("no video stream could be downloaded")
                            : last_essence));
    return ExtractResult::DownloadFailed;
  }

  // ---- Audio mode: acquire source first, encode locally --------------------
  // Output format is never a yt-dlp selection concern. Download the highest
  // quality audio source (falling back to a muxed `best` stream), then use our
  // own ffmpeg for stream-copy / requested conversion. This keeps WAV/FLAC/
  // MP3/M4A/OPUS choices from making a perfectly valid URL un-downloadable.
  std::string last_essence;
  // Download into our own temp area, then extract/convert locally. Sweep the
  // temp on every exit path.
  {
    const char* kRung3 = "source + local audio conversion";
    progress_log("rung", std::string(kRung3) +
      ": downloading highest-quality audio source (-f bestaudio/best)");

    // (the pid and a counter too: two extracts started in the same ms shared
    // one dir, and the first to finish swept the other's download)
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
    fs::path tempdir = path_from_utf8(latch_temp_dir()) /
                       path_from_utf8("rungc-" + std::to_string(ms) + "-" + unique_token());
    fs::remove_all(tempdir, ec);
    fs::create_directories(tempdir, ec);
    DirSweeper sweeper{tempdir};

    std::string temp_template = path_to_utf8(tempdir / "%(title)s.%(ext)s");
    // The thumbnail lands in its own subfolder, so the media file stays the
    // only file in tempdir (enumerated below).
    const fs::path thumb_dir = tempdir / "thumb";
    std::vector<std::string> argv = base;
    argv.push_back("-o");
    argv.push_back(temp_template);
    if (opts.embed_metadata) {
      argv.push_back("--embed-metadata");   // (into the source: the ffmpeg pass maps it across)
    }
    if (touches_thumbnail) {
      argv.push_back("-o");
      argv.push_back("thumbnail:" + path_to_utf8(thumb_dir / "%(title)s.%(ext)s"));
      argv.push_back("--write-thumbnail");
      argv.push_back("--convert-thumbnails");
      argv.push_back("png");
      if (opts.crop_thumbnail) {
        argv.push_back("--ppa");
        argv.push_back(kCropThumbnailPpa);
      }
    }
    argv.push_back("-f");
    argv.push_back("bestaudio/best");
    argv.push_back(url);

    Attempt at = run_ytdlp_with_cookie_format_fallback(argv);
    if (at.cancelled) { progress_cancelled(); return ExtractResult::Cancelled; }
    if (!attempt_landed(at)) {
      last_essence = essence_of(at);
      progress_log("rung", std::string(kRung3) +
        " bestaudio failed: " + last_essence + "; retrying -f best");
      fs::remove_all(tempdir, ec);
      fs::create_directories(tempdir, ec);
      argv[argv.size() - 2] = "best";
      at = run_ytdlp_with_cookie_format_fallback(argv);
      if (at.cancelled) { progress_cancelled(); return ExtractResult::Cancelled; }
    }
    if (!attempt_landed(at)) {
      last_essence = essence_of(at);
      progress_log("rung", std::string(kRung3) + " download failed: " + last_essence);
      progress_error("all download methods failed. last error: " + last_essence);
      return ExtractResult::DownloadFailed;
    }

    // The reported %(filepath)s can lose non-ASCII characters on stdout, so we
    // never reopen it by that name: enumerate the temp dir for the one media
    // file we just wrote (its on-disk name is correct Unicode).
    // A picture is taken only when nothing else landed: a thumbnail step that
    // failed (no longer fatal) could leave its picture here, not in thumb/.
    fs::path video_path, picture;
    for (auto& e : fs::directory_iterator(tempdir, ec)) {
      if (!e.is_regular_file(ec)) continue;
      const std::string x = path_to_utf8(e.path().extension());
      if (is_partial_ext(x)) continue;
      if (is_image_ext(x)) {
        if (picture.empty()) picture = e.path();
        continue;
      }
      video_path = e.path();
      break;
    }
    if (video_path.empty()) video_path = picture;
    if (video_path.empty()) {
      progress_log("rung", std::string(kRung3) + " failed: no file landed in temp");
      progress_error("all download methods failed. last error: " +
        (last_essence.empty() ? std::string("rung 3 produced no file") : last_essence));
      return ExtractResult::DownloadFailed;
    }

    // Pick the output container/codec. An explicit --format transcodes to it;
    // with no format requested we preserve the source codec via a stream copy
    // (matching audio mode's default), falling back to mp3 for codecs that have
    // no clean copy container.
    std::string fmt = opts.audio_format;
    AudioTarget tgt;
    bool copy = false;
    if (fmt.empty()) {
      std::string codec = probe_audio_codec(path_to_utf8(video_path));
      std::string cext = copy_ext_for_codec(codec);
      if (!cext.empty()) { copy = true; tgt.ext = cext; }
      else if (codec.rfind("pcm_", 0) == 0) { tgt = {"wav", {"-c:a", "pcm_s24le"}}; }  // (PCM no container takes as is: still lossless)
      else { tgt = audio_target_for("mp3"); }
    } else {
      tgt = audio_target_for(fmt);
    }
    if (!copy && !opts.audio_quality.empty() && tgt.codec_args.size() >= 2) {
      std::vector<std::string> q = quality_args(tgt.codec_args[1], opts.audio_quality);
      if (!q.empty()) {
        tgt.codec_args.resize(2);   // (the encoder kept, its default quality replaced)
        tgt.codec_args.insert(tgt.codec_args.end(), q.begin(), q.end());
      } else {
        progress_log("rung", "audio quality " + opts.audio_quality + " does not apply to " + tgt.ext);
      }
    }

    // The thumbnail yt-dlp wrote (png; its original if the conversion failed).
    // Cover art goes into the containers ffmpeg writes a picture into, copied
    // as is, so only a PNG or a JPEG (the original of a failed conversion can
    // be a WebP, which those containers refuse: the whole encode would fail).
    const fs::path thumb = touches_thumbnail ? first_file_in(thumb_dir) : fs::path();
    std::string thumb_ext = path_to_utf8(thumb.extension());
    std::transform(thumb_ext.begin(), thumb_ext.end(), thumb_ext.begin(),
      [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const bool picture_ok = thumb_ext == ".png" || thumb_ext == ".jpg" || thumb_ext == ".jpeg";
    const bool cover_ok = tgt.ext == "mp3" || tgt.ext == "m4a" || tgt.ext == "flac";
    const bool cover = opts.embed_thumbnail && !thumb.empty() && cover_ok && picture_ok;
    if (opts.embed_thumbnail && !cover) {
      progress_log("rung", thumb.empty() ? std::string("no thumbnail to embed")
                           : !cover_ok   ? "cover art not embedded: " + tgt.ext + " takes none here"
                                         : "cover art not embedded: the thumbnail is " + thumb_ext);
    }

    std::string stem = path_to_utf8(video_path.stem());
    fs::path out_audio = reserve_unique(out_dir_path, stem, "." + tgt.ext);
    if (out_audio.empty()) {
      progress_error("could not write a new file in " + output_dir);
      return ExtractResult::DownloadFailed;
    }

    progress_log("rung", std::string(kRung3) + ": extracting audio via ffmpeg -> " +
      tgt.ext + (copy ? " (stream copy)" : " (transcode)"));

    // -loglevel error: only real errors print, and the outcome is the exit code
    // and the file. (Judging by output text failed any title with "Error" in
    // it: ffmpeg prints the input and output names.)
    std::vector<std::string> fargv = {
      resolved_ffmpeg(),
      "-hide_banner", "-nostdin", "-loglevel", "error", "-y",
      "-i", path_to_utf8(video_path),
    };
    if (cover) {
      fargv.insert(fargv.end(), {"-i", path_to_utf8(thumb),
                                 "-map", "0:a:0", "-map", "1:0",
                                 "-c:v", "copy", "-disposition:v:0", "attached_pic"});
    } else {
      fargv.insert(fargv.end(), {"-vn", "-map", "0:a:0"});
    }
    if (copy) {
      fargv.push_back("-c:a");
      fargv.push_back("copy");
    } else {
      for (const auto& a : tgt.codec_args) fargv.push_back(a);
    }
    if (opts.embed_metadata) {
      fargv.insert(fargv.end(), {"-map_metadata", "0"});
      // (Ogg keeps its tags on the stream, not the file)
      if (tgt.ext == "opus" || tgt.ext == "ogg") fargv.insert(fargv.end(), {"-map_metadata:s:a:0", "0:g"});
    }
    if (tgt.ext == "mp3" && (opts.embed_metadata || cover)) {
      fargv.insert(fargv.end(), {"-id3v2_version", "3"});
    }
    fargv.push_back(path_to_utf8(out_audio));

    std::deque<std::string> ff_tail;
    int frc = run_subprocess(fargv, [&](const std::string& line) {
      ff_tail.push_back(line);
      if (ff_tail.size() > 12) ff_tail.pop_front();
    });

    if (was_cancelled()) {
      std::error_code rec;
      fs::remove(out_audio, rec);   // (the name reserve_unique claimed)
      progress_cancelled();
      return ExtractResult::Cancelled;
    }

    std::error_code out_ec;
    const bool wrote = fs::exists(out_audio, out_ec) &&
                       fs::file_size(out_audio, out_ec) > 0;
    if (frc != 0 || !wrote) {
      std::string tail;
      for (auto it = ff_tail.rbegin(); it != ff_tail.rend(); ++it) {
        if (!it->empty()) { tail = *it; break; }
      }
      if (tail.empty()) tail = "ffmpeg exit " + std::to_string(frc);
      fs::remove(out_audio, out_ec);
      progress_log("rung", std::string(kRung3) + " extract failed: " + tail);
      progress_error("all download methods failed. audio extraction error: " + tail);
      return ExtractResult::DownloadFailed;
    }

    // The sidecar thumbnail beside the output, named as it is (yt-dlp's own
    // --write-thumbnail layout); one already there is left alone.
    if (opts.write_thumbnail && !thumb.empty()) {
      fs::path side = out_audio;
      side.replace_extension(thumb.extension());
      std::error_code tec;
      if (fs::exists(side, tec)) {
        progress_log("rung", "thumbnail not written: " + path_to_utf8(side) + " exists");
      } else {
        fs::rename(thumb, side, tec);
        if (tec) {
          tec.clear();
          fs::copy_file(thumb, side, tec);
        }
        if (tec) progress_log("rung", "thumbnail not written: " + tec.message());
      }
    }

    progress_log("rung", std::string(kRung3) + " ok");
    progress_done(path_to_utf8(out_audio));
    return ExtractResult::Ok;
  }
}

}
