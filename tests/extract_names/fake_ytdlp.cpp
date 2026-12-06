// A stand-in yt-dlp for Latch's output-name test: every link's title is the t= value; the file's size carries the
// link's id= (1000 frames per id), so two links with one title write different files. Like yt-dlp, a file already at
// the target name is reported as this download ("has already been downloaded"). ms= sets how long a download takes
// (1500 ms when absent).
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
namespace fs = std::filesystem;

static std::string param(const std::string& url, const std::string& k) {
    size_t at = url.find(k + "=");
    if (at == std::string::npos) return "";
    size_t e = url.find('&', at);
    return url.substr(at + k.size() + 1, e == std::string::npos ? std::string::npos : e - at - k.size() - 1);
}
static void rep(std::string& s, const std::string& a, const std::string& b) {
    for (size_t p; (p = s.find(a)) != std::string::npos;) s.replace(p, a.size(), b);
}
static void wav(const fs::path& p, int frames) {
    std::ofstream f(p, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write((const char*)&v, 4); };
    auto u16 = [&](uint16_t v) { f.write((const char*)&v, 2); };
    f.write("RIFF", 4); u32(36 + frames * 2); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32(44100); u32(88200);
    u16(2); u16(16); f.write("data", 4); u32(frames * 2);
    for (int i = 0; i < frames; ++i) u16((uint16_t)((i * 37) % 20));   // (near silence: the GUI checks audition it aloud)
}

int main(int argc, char** argv) {
    std::vector<std::string> a(argv + 1, argv + argc);
    if (!a.empty() && a[0] == "--version") { std::puts("2099.01.01"); return 0; }
    std::string tmpl, thumb, sel, url = a.empty() ? "" : a.back();
    bool writeThumb = false;
    for (size_t i = 0; i + 1 < a.size(); ++i) {
        if (a[i] == "-o") { (a[i + 1].rfind("thumbnail:", 0) == 0 ? thumb : tmpl) = a[i + 1]; }
        if (a[i] == "-f") sel = a[i + 1];
    }
    for (auto& s : a) if (s == "--write-thumbnail") writeThumb = true;
    const std::string title = param(url, "t");
    for (auto& s : a) {   // (latch probe / expand: the link's facts alone, as the GUI's queue asks first)
        if (s.rfind("LATCH_PROBE", 0) == 0) { std::printf("LATCH_PROBE\t%s\t1\tfake\tnull\n", title.c_str()); return 0; }
        if (s.rfind("LATCH_TRACK", 0) == 0) { std::printf("LATCH_TRACK\t%s\t%s\t1\tfake\t\n", url.c_str(), title.c_str()); return 0; }
    }
    const int id = std::atoi(param(url, "id").c_str());
    const bool video = sel.find("bestvideo") != std::string::npos || sel == "best";
    std::string out = tmpl;
    rep(out, "%(title)s", title);
    rep(out, "%(ext)s", video ? "mp4" : "wav");
    std::printf("LATCH_INFO\t%s\t1\n", title.c_str());
    std::fflush(stdout);
    const std::string ms = param(url, "ms");   // (how long the download takes: the GUI's checks hold a row live)
    std::this_thread::sleep_for(std::chrono::milliseconds(ms.empty() ? 1500 : std::atoi(ms.c_str())));
    if (fs::exists(fs::u8path(out))) {
        std::printf("[download] %s has already been downloaded\n", out.c_str());
    } else {
        std::printf("LATCH_PROG\t50.0%%\t1MiB/s\t00:01\n");
        if (video) { std::ofstream f(fs::u8path(out), std::ios::binary); f << std::string(1000 * id, 'v'); }
        else wav(fs::u8path(out), 1000 * id);
        if (writeThumb) {
            std::string t = thumb.empty() ? tmpl : thumb.substr(10);
            rep(t, "%(title)s", title); rep(t, "%(ext)s", "png");
            std::ofstream f(fs::u8path(t), std::ios::binary); f << "png" << id;
        }
    }
    std::printf("LATCH_DONE\t%s\n", out.c_str());
    return 0;
}
