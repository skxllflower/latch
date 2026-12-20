# Changelog

What changed, newest first. One or two lines per entry: what it does for the user, plus the
non-obvious why. The commit body is the detail; this file is the skim layer.

**Every commit that changes behavior adds its entry here, in the same commit.** Pure chores
(formatting, ignore files) are exempt. Cross-repo rounds add a line in each repo they touched.
Short hashes are optional and get backfilled; never block a commit on one.

## 2026-12-20

- Chop: Etch 0.2.1 (Tab / Shift+Tab step the cue through transients; a loop marker caught in a deleted span no longer sticks at the file's start or end). Pins: vacant-labs 1a110af4, wavdesk 38fa8901.

## 2026-12-19

- Version 0.2.0 (not released yet; a second-decimal bump for the round). Pins: vacant-labs f8427faf (Etch 0.2.0), wavdesk b4da1973 (WAVdesk 0.5.0).
- Chop: stopping a play no longer clicks (Etch fades a stopped play out over 8 ms). Pins: vacant-labs 93ab8303, wavdesk 8f51786f.
- Chop moves to the newest Etch and WAVdesk shell (vacant-labs a923d82c, wavdesk da466100): a region dragged along moves (reversed ones too), a region's edge can be dragged into its own FX tail, Detect Tempo puts bar 1 on the beat, one-click Trim Silence, VX sliders. Warp markers and Quantize stay out of chop.

## 2026-12-18

- **The Mac and Windows icon is black and white, as Etch's.** icon.icns and icon.ico (and source.svg) move from the #141414 ground and #e5e5e5 shapes to #000000 and #ffffff, every grey in between mapped in proportion so edges and accents keep their place. On macOS 26 the Dock showed the #141414 icons greyer than Etch's black one; the five suite icons now share one ground.

## 2026-12-16

- Version 0.1.23.
- **The WAVdesk pin moves to main 4f431755.** Latch builds on the commit WAVdesk releases from (tools beside a long Uncompress, the VX search caret); neither change is in a window Latch shows, so nothing looks different.
- **The pins move to WAVdesk main 3ed26cd8 and vacant-labs main 0d3f728e.** Latch builds on the same shell and Etch as the current WAVdesk (the Duplicates, Trim Silence and Settings polish in the shared windows).
- **Latch wears the VX title bar.** Pinned to WAVdesk main 553abf6d and vacant-labs main 8b0960bc: in the VX skin the main window, Settings, About and the chop window draw the VX Popup Window bar, frame and X as WAVdesk's windows do (other skins unchanged); with them every shared-window change since c722dc33 (Ctrl-drag copy, rename fence, the Etch spectral and menu rounds).

## 2026-12-11

- **Version 0.1.22.** WAVdesk main c722dc33's shared windows: the multithreading round (dupes, palette, Compress), Compress names its archive and makes 7z, the InfoPanel holds its picture through a pick, menu section titles stand out more.

## 2026-12-09

- Pin: WAVdesk main c722dc33 (the multithreading round: a file's duplicate check reads only its size group and the sound-alike scan runs on half the cores; palette renders and batch-tool Redo run several files at once; Compress packs several files at once with the archive's bytes unchanged). None of the WAVdesk files Latch compiles changed.
- Pin: WAVdesk main 2cdc4c8a. Its shared menus and dialogs gain opt-in pieces only (an inline field's prefill, a prompt's hint, refuse, option lines and reviseDialog) that Latch does not use; the round is WAVdesk's Compress naming its archive and making 7z. The Outputs window checks pass on it.
- Pin: WAVdesk main 366ab264. Its shared windows are unchanged (the round is WAVdesk's InfoPanel: it holds its last picture through a pick, no flash between files); the pin keeps Latch on WAVdesk's main.
- Pin: WAVdesk main 88a0b3c2. Its shared windows are unchanged (the round is WAVdesk's main window and Settings: file ops go first, the Settings Library fixes, the database move); the pin keeps Latch on WAVdesk's main.
- Pin: WAVdesk main d33ed7c9. Its shared windows: menus' section titles (the tab list's, Settings > Audio's, the visualizer menu's) stand out more, their band twice as strong.
- **Version 0.1.21.** WAVdesk 0.3.17's shared windows (pinned WAVdesk 3736515d, vacant-labs dbad0798): keys reach the files without a click, Tab searches, tips for cut-short names, menus close after leave, .m4a chop, the popup close crash fix.
- Pin: WAVdesk main 3736515d + vacant-labs main dbad0798. Its shared windows: the keyboard reaches the file list without a click on it (tabs, sidebar picks, the launch, the search left), Tab always lands in the search field, Alt+Left / Right / Up and Shift+F10; nothing changes in the chop window's own keys.
- Pin: WAVdesk main 747ff4cb + vacant-labs main 5c53a1cc. Its shared windows: a file or folder name cut short (mini mode, a narrow column, deep in the tree) shows its full name as a tip, and tips may run past the window's edge (vpf's `Editor::setTip`, a click-through window of their own).
- Pin: WAVdesk main 4c1af77a. Its shared windows: a tool run on one file from the right-click menu runs at once, a folder's tool window says Include subfolders, every tool asks past the batch threshold.
- Pin: WAVdesk main 7db2b742, vacant-labs main 422696a4. Chop: Etch's right-click menu as WAVdesk's rows, without Gain >, and it closes 0.75 s after the pointer leaves it; a bass one-shot pitched in Etch moves cleanly.

## 2026-12-07

- Pin: WAVdesk main b916d30b, vacant-labs main 3ecde8a2. Chop: Etch's playhead drawn where the sound is heard (the device latency reported), .m4a / .aac open in chop (decoded on a worker); rename keeps its first key.
- Pin: WAVdesk main b93638a8, vacant-labs main c3c879c8. vpf: a window closed by a click in it no longer crashes (Etch's Stack window double-click).
- Pin: WAVdesk main b986100f, vacant-labs main 274a7ac0. Etch: the Pitch Shift window's Duration and Algorithm dropdowns open, Ctrl+D dismisses the selection, Ctrl+A puts the cue at the start.
- Pin: WAVdesk main 7885472e, vacant-labs main 9b91129a. Latch Chop: resizing a region while it plays moves where the play stops (or loops) with the edge.
- Crop thumbnail no longer fails portrait videos (X, TikTok, Shorts) with "Preprocessing: Conversion failed!": the square crop was the picture's height wide (`crop=ih:ih`), wider than a portrait thumbnail, and is now its short side. A failed thumbnail step no longer costs the download either (yt-dlp had already landed the media; any ERROR line sank it), and a failed yt-dlp post-processing step's error now names the step ("converting the thumbnail failed (yt-dlp ThumbnailsConvertor): ...").
- Pin: WAVdesk main d3618b17, vacant-labs main cc9bd5e0. Latch Chop: a tempo grid at the file's BPM (chip by the magnet, optional snap), clips named `<source>_<NN>`, Ctrl / Shift+click rows to drag several out at once, Export All Regions on the rail's menu, and an overview strip under the waveform while zoomed in.

## 2026-12-06

- Pin: WAVdesk main 87b718ea. Latch Chop: Shift+Left / Shift+Right no longer crash the window (a key loop between the window and the waveform), the fade keys fade the selected region, region rows show the grab hand, its dialogs open over the chop window and take Enter.
- Pin: WAVdesk main 83f4fcf6 (the Outputs round below merged; also a cancelled download's hidden `.latch-` staging folder removed on stop and at window open, VX scroll thumbs flush against their arrows; vacant-labs pinned to 48b960cb with it).
- **Outputs: a downloading row's loader turns** (the owner, 2026-12-05: it drew but never moved; the row drew the loader as a plain icon, so no frames were asked for).
- **Outputs: Play shows Stop while its file sounds, and plays again after it played out** (the owner, 2026-12-05: Play did nothing, in WAVdesk's Latch window: its toggle took the engine's last file, still named after the play ended, as sounding). The app tells the window what plays (`playingPath`).
- **Outputs: rename a finished row's file in place**: F2, a double-click on its name, or the row's right-click menu (Rename, Reveal, Remove); Enter or a click away renames, Escape keeps the name. Never over a file already there (Windows `MoveFileExW` without replace, macOS `renamex_np` `RENAME_EXCL`); a taken or invalid name is said in a dialog. A sounding file's audition stops first so the rename is not refused.
- Checks: `native/tests/outputs/check_outputs.py` (the loader, Play / Stop, every rename path, on a scratch root and folder: headless, Save to's picker takes `WDN_SAVE_DIR`); the stand-in yt-dlp takes `ms=` (how long a download takes) and writes near silence.

## 2026-12-05

- Version 0.1.20: built on WAVdesk main 632481e4 (0.3.16 code: chop's Space and the suite's keys, MIDI by window, chop regions and loop button, row buttons over the hidden X, VX status glyphs) and vacant-labs main 839a95b0 (Etch's Pitch Shift round, edge flip, trimmed menus); same-titled links download as separate files.
- Pin: WAVdesk 632481e4 (the Patcher / Ableton rack round, the Eraser's sampler formats, the MIDI window's curve handles: nothing Latch shows changes).
- Pin: WAVdesk 3a353084 (a finished row's Reveal / Chop / Play sit flush right while its X is hidden and slide over as it opens; in VX the status bar's cookie and core icons are green glyphs, no green square).
- Downloads: two links with the same title land as two files (`Title (1)`), in WAVdesk and standalone. Video went through yt-dlp straight into the folder, which took the earlier file as "already downloaded" and reported it as the new link's; audio checked for a free name, so two at once picked the same one. Names are now claimed by creating the file, and video downloads into a hidden staging folder beside it (`tests/extract_names`).
- Pin: WAVdesk 175754a0 (a file another app adds to a folder open in the tree shows at once; a renamed file outside the index no longer shows twice).
- Pin: WAVdesk cd5f83f9 (leaving mini mode shows the folder opened in its tree).
- Pins: WAVdesk c8b81c6e, vacant-labs 839a95b0 (Etch's Pitch Shift round; nothing changes in Latch: its chop's Etch has no tuning engines).
- **Search suggestions take a click; Etch's Pitch Shift window stays open** (WAVdesk a559a8af, vacant-labs a04550a6).
- **The tree's Collapse all scrolls to the top** (WAVdesk a30b459d): the toolbar's Collapse tree button and Escape put the list back at its first row.
- **Chop: the owner's 2026-12-04 note, MIDI by window, stem lanes as regions** (WAVdesk 3c7e9fb4, vacant-labs 8421231f): a short tagged MP3 analyzes; a click in a region's top half cues inside it; an edge dragged past the other flips the region; the Loop button sits by Play / Stop; MIDI notes go to the focused window only; stem-lane regions draw and handle like chop's; region bodies show the grab hand.

## 2026-12-04

- **Chop: Space plays what is current, and the keys are the suite's** (WAVdesk 7b5bb889, vacant-labs a52779b3): a click on another region no longer plays the last one, Space with the cue outside every region plays the file, and the toggle beside Stop now picks restart or resume. F / Shift+F fade (fullscreen picture: Alt+Enter), Shift+L loops, Shift+I inverts, Escape only deselects, Ctrl+W closes; Etch's letters (N, V, D, G ...) and Ctrl+E split, Z / Ctrl+= / Ctrl+- zoom work in chop.

## 2026-12-02

- Version 0.1.19: the chop cue (a click while playing moves the play, a stop keeps the cue), the scissors hover, and WAVdesk 0.3.15's menus (ticks at the right end, setting rows stay open, type-ahead). Pins WAVdesk 71d8bd45 and vacant-labs 1b5679db.

## 2026-12-01

- The chop window: a click on the waveform while it plays moves the play (and the video) to the click at once, and a stop leaves the cue where it was placed; the play used to carry on from where it was and the stop put the cue where the sound had got to. K stays the plain pause in place; a region's audition or the Loop button's IN..OUT the click is outside of goes off and the file plays on from the click.
- The chop scissors in the queue and the outputs (and a search result's keep-this-one check) light under the pointer as the row's other buttons do. Both from the WAVdesk pin (8805d35b, an unpushed WAVdesk branch: push it before a release fetches it).

## 2026-11-24

- The chop window links Etch without its pitch / time-stretch engines (vacant-labs `ETCH_TUNING=OFF`: no M3, S9, Clean Stretch, pitch op or retime in the binary, which the chop never offered); takes effect once the vacant-labs pin moves past the option.

## 2026-11-22

- Version 0.1.18: built on WAVdesk main 7633b6e7 (the 0.3.13 code: the status bar at every width, prompts keep their spaces, Etch's S9 names in the chop) and vacant-labs main fd172512 (Etch's warp fixes, XTC look, middle-drag zoom; vpf's TextField Space). No Latch changes of its own beyond the retired Windows installer.
- Pinned to WAVdesk main 7633b6e7 and vacant-labs main fd172512: the shared windows pick up typing Space in text fields (TextField handled it nowhere, so popup name fields dropped spaces) and the latest WAVdesk shell fixes.

## 2026-11-20

- Windows releases are Vacant Systems Manager zips only: native/installer/latch.nsi and its standalone / embedded installers are retired (the manager installs Latch, alone or as WAVdesk's companion; `latch-gui --setup` does the rest under the installer's keys, so its installs update in place).

## 2026-11-17

- Version 0.1.17: built on WAVdesk main 6353fde5 (0.3.10), so Latch's copy of WAVdesk's shared code carries the settings listener crash fix and the disk-truth relisting.
- Version 0.1.16: built on vacant-labs main a8d08ff8 (Etch 0.1.7) and WAVdesk main 1b9e877e (0.3.9), so Latch's copy of WAVdesk's shared windows, menus and skins matches 0.3.9.

## 2026-11-16

- The Mac icon (gui/src-tauri/icons/icon.icns) sits on Apple's icon grid: an 824 px rounded tile in the 1024 px canvas, as the manager's and Etch's, so the suite's icons are one size in the Dock (it filled the whole canvas and looked larger than theirs). Windows' icon is unchanged.

## 2026-11-13

- Version 0.1.15: built on vacant-labs main ee9f79a8 (Etch 0.1.6) and WAVdesk main f438f5ef (0.3.8), so Latch's chop window carries the palette x chop rounds 1 to 8 (PRE / POST fades and clip gain, Speed before the live plugins, the render host, the picture following a Stretch / Pitch / Reverse).

## 2026-11-11

- Version 0.1.14: built on vacant-labs main d759f125 and WAVdesk main 15ec9ca7 (0.3.7), so Latch's copy of WAVdesk's shared windows and chop library matches 0.3.7.

## 2026-11-10

- Version 0.1.13: the chop round below. Pins vacant-labs main 04631240 (Etch 0.1.5) and WAVdesk main c9d5b709 (0.3.6).
- Chop (via the WAVdesk pin):
  - Loop gestures as Tauri's: an edge past the playhead restarts the loop mid-drag, the playhead hides while a region's wall moves during playback, and a click outside the looping region while it plays drops the loop and plays the file from there.
  - The looped region follows its edits while playing (resize, move, nudge; an edge past the playhead restarts it at the start), picking another region while playing swaps the loop, and Play / Space after a Stop loops the region again instead of the whole file.
  - Drags at a changed speed and video drags start instantly: each region's clip is pre-rendered in the background, as Tauri's were.
  - The grip strip's audio half drags at the session's speed.
  - The transports are on the panes as in Tauri: play / stop / resume over the waveform, VideoView's bar (scrub, frame step, time, IN / OUT, loop, speed, level, fullscreen) on the picture.
- MIDI input: a keyboard plays the chop window's regions and pads (Etch's keymap and Pitch / Regions modes), as WAVdesk's chop does; Settings > MIDI picks the device (Auto takes the first plugged in, or Off). Before, standalone Latch opened no MIDI device at all, so its MIDI UI never heard a note.
- Chop (via the WAVdesk / vacant-labs pins): drag a region's video out from the right half of its grip strip, the left half its audio, and the strip drawn as the Tauri chop's was; the queue row's scissors sit evenly between the source icon and the X.

## 2026-11-10

- Version 0.1.12: the 2026-11-09 fixes below; built on vacant-labs main 03edbae5 and WAVdesk main f9c3f1cb (0.3.5).

## 2026-11-09

- macOS title strip: close and minimize stay at the left; from the right end now the Latch mark, LATCH, the link chip, Settings, About, then the yt-dlp update button.
- Chop window (via the WAVdesk / vacant-labs pins): drag out works on the Mac (grips and region rows), and the video keeps playing with the region after you switch regions.

## 2026-11-06
- Version 0.1.11: the Latch chop audit fixes below; built on vacant-labs main b6c228b2 and WAVdesk main 1bb3f191 (0.3.3).
- Pins vacant-labs main 2c943a6c and WAVdesk main f076ea57: the Latch chop audit's fixes (no zero-length regions, a quit that asks about unexported regions, the bottom bar fitting its width, keys that work whatever has focus, VX icons, the pixel font's dot and dash).

- Native Latch: quitting with a link's chop regions staged but not exported asks first (WAVdesk's LatchChopWindow::confirmQuit), after the downloads prompt; the quit used to close the chop window and drop them silently. Needs the WAVdesk pin that adds confirmQuit.
- Native Latch: Settings and About open centred on the main window as it is now (they were placed from its first size, at the top, over the title strip), and Settings opens tall enough for its whole body (the Clip export folder row was cut off).
- A scratch data root (LATCH_DATA_ROOT, or --data-dir) now reaches the child latch core, whose yt-dlp cache and temp follow LATCH_DATA_ROOT, so a test run no longer writes into the real Latch folder. A dev run with no core built in the checkout logs that the registry's (installed) core runs instead. LATCH_DATA_ROOT / LATCH_CHOP are read wide on Windows (a non-ASCII path was mangled by the ANSI code page).

## 2026-11-05

- Version 0.1.10: the fixes below; built on vacant-labs main af95bf99 and WAVdesk main b63fbc73 (its Latch chop fixes and button widths).
- Native Latch: the first launch's copy of the bundled yt-dlp / ffmpeg / ffprobe runs off the UI thread (the window opens at once) and lands by temp name + rename, never over a tool already there, so a quit mid-copy can't leave a half binary that reads as installed. Mac Audition: ffmpeg's pipe is close-on-exec and the read loop also ends on the process's exit, so a sibling child holding the write end can't hang it.
- Core audit fixes. A Windows profile with a non-ASCII name (C:\Users\José) works: LOCALAPPDATA, ProgramData and LATCH_YTDLP / LATCH_FFMPEG / LATCH_FFPROBE are read wide (std::getenv gave the ANSI code page, and every temp / cache / tool path missed). A title with "Error" in it no longer fails and deletes its download (the ffmpeg pass judged by output text, which names the files; now `-loglevel error`, exit code and the file). Audio mode honors Embed metadata, Embed / Save / Crop thumbnail (cover art into mp3 / m4a / flac, the PNG beside the file) and Audio quality (it was video mode only: audio is converted locally). With no format chosen, PCM stays lossless (WAV; AIFF's big-endian PCM as AIFF) instead of MP3. Two bootstraps or two extracts at once no longer share staging / scratch names (pid + counter), a truncated tool download fails instead of being installed, and long NDJSON lines are never cut into invalid JSON.
- Pin WAVdesk 113d5077: buttons sized as their labels are drawn (1-Bit's bold capitals clipped the dialogs' buttons; the chop's Pitch / Discard / Chapters / Bring it back).
- About and Settings are icon buttons (an (i) and a gear); in VX Minimize sits beside Close instead of 11 px off it. Focused (and Zen Dark) zoom the window to WAVdesk's default text size (110 %): their 8 and 9 px words were too small to read.
- latch.log now records every `latch` run, the yt-dlp command line it runs, the cookie source at launch with the age of Firefox's cookie store, and a failure's reason. The owner's bot wall: the cookies did reach yt-dlp (`--cookies-from-browser firefox`, now in the log), but every Google / YouTube sign-in cookie in Firefox's store had expired (February to March; the store was last written in April, Chrome being the default browser). The chop download now also passes a cookies.txt, and its error says to sign in again in Firefox.
- WAVdesk's fixes for the chop window and the shared windows (its CHANGELOG, 2026-11-05) and vpf's partial popup paint: scrolling the chop waveform takes ~60 % of the paint time it did.
## 2026-11-04

- **Version 0.1.9.** The Mac's buttons at the strip's left, 600 x 340, the look in Settings, the 1-Bit mark, the scrolled divider fixed (WAVdesk 9463b9e9).
- **Native Latch: built on WAVdesk 9463b9e9** (ExtWindow::macButtons for the Mac's buttons; the rules in a scrolling column cut to it, which drew over the title strip when scrolled).

## 2026-11-03

- **Native Latch on macOS: close and minimize at the strip's left in the Mac's order** (WAVdesk's ExtWindow::macButtons), greyed while the window is in the background, the title after them; they were at the right, as on Windows.
- **Native Latch: opens at 600 x 340, WAVdesk's Latch window's size**, which is also its smallest (the owner's call: Latch and Lathe the same size).
- **Native Latch: the look is chosen in Settings** (a Look row at the top), no longer a button on the title strip.
- **Native Latch: the 1-Bit title strip shows Latch's own mark in the strip's ink** (app_icon.cpp, a copy of Lathe's), where the download glyph was; the other looks keep the glyph.
- **Native Latch: built on vacant-labs main 7895084e and WAVdesk cf91e516**: the shared windows get the Etch bug sweep (Unicode paths, UTF-8 text) and long VX menus scroll to the row the keys land on; the first catalog release ships on it.
- **Native Latch: `--setup` / `--uninstall` run from main, not a static initializer**: in WAVdesk the same pattern ran setup before its string key globals were built, so it wrote onto the HKLM root and tried to delete HKLM itself; Latch was safe only by luck. The registry helpers now refuse an empty or root key, and the one-copy hand-off stands aside for these runs. `native/tests/setup/check_setup.py` proves a `--test-root` run changes nothing outside the test root.

## 2026-11-02

- **Native Latch's release also writes the manager's package**: `native/build-release/manager/Latch-<version>-win-x64.zip`, the embedded build under one Latch folder (ffmpeg downloads on first run), which Vacant Systems Manager installs; it passes the manager's check_app.py.
- **Native Latch sets itself up for Vacant Systems Manager**: `latch-gui --setup` does the installer's work (shortcuts, the uninstall entry, Shared's CLI registration) and `--uninstall` undoes it, so the manager can install Latch from a zip; `--test-root` keeps checks off the real system. The NSIS installers stay.
- **Native Latch on WAVdesk 9904b249**: in the VX look a menu's hovered row is Afterglow's green.
- **Native Latch on vacant-labs 030d8d34 + WAVdesk 700a742f**: Etch's own look label reads "1-Bit" too, matching the rest of the suite.
- **Native Latch on WAVdesk feat/native-shell a863ee80**: the cream-pixel look is now called "1-Bit" (was "Dev look") in the title strip and the look picker; its id stays "dev", so a saved choice carries over. Latch now pins feat/native-shell, where the hooks branch was merged.
- **Native Latch: one file per drop (WAVdesk a36a2832)**: a drop opens its first media file in Chop and says "Latch opens one file at a time" instead of queueing the rest; the owner's call, departing from Tauri, since a queue of dropped local files had no clear purpose.
- **Native Latch parity round 2 (WAVdesk ae44fc0b)**: chop drag-outs go to the clips folder (Video and Speed honored) and join Outputs, Tauri's resume-from-stop rules, IN / OUT loop with a time readout, the vertical volume fader, opus / webm / mkv lengths, the Drop to chop cover, chapter ticks, and the Close / Close audition tips.
- **Native Latch: Minimize has its tooltip** (Tauri's "Minimize"), the one title-strip button Latch draws itself.
- **Native Latch on WAVdesk 813b9a8a**: Tauri's tooltips on the main window, chop and its video preview (about 88 parts), shown after a short rest, including over the picture and the waveform.
- **Native Latch on WAVdesk 336717f7**: the main and chop windows run their own tooltips (a 0.7 s rest), as the Lathe app does; the windows' tip texts are still to come.
- **Native Latch parity, chop video (WAVdesk a1b7d262)**: a region row drags out as an audio file, Shift+arrows wrap through regions, and the video preview gains volume / mute, fullscreen (F), frame step, IN / OUT / loop, HDR, palette and histogram, pop-out and zoom / pan, which Tauri's preview had.
- **Native Latch parity, chop (WAVdesk 5d6efa39)**: Settings' clip folder now takes a link's chop exports (it was shown but ignored), a local file's go to `<its folder>/Latch Chops` as in Tauri, plus a resume-from-stop toggle and a channel split button; the Tauri import also carries the chop window's own settings.
- **Native Latch parity, main window (WAVdesk dbd5bf9a)**: drop files from Explorer (one media file opens Chop, several queue), Backspace on an empty prompt removes the last row, local rows show their length, and Chop's exports join Outputs as they did in Tauri.

## 2026-11-01

- **Native Latch on WAVdesk c381b77**: a child process inherits only its own std handles, so a tool's answer no longer waits seconds for an unrelated child started at the same moment (ffprobe beside an ffmpeg decode took ~4 s).
- **Native Latch: Mac thumbnails, start-delay logging**: the Mac build fetches card thumbnails with the system's curl (Windows keeps URLMon). The log now names the audio driver and block size and how long Audition took to sound (about 90 ms here); the ~1 s chop delay seen earlier came from the headless test runner, not the app.
- **Native Latch on WAVdesk 4e84795**: a 4 px gap between a row's icon buttons (Play, Chop, Reveal, X), which touched in the VX, Focused and Zen Dark looks.
- **Native Latch card thumbnails and the audition waveform** (`native/app/thumbs.*`, `latch_app.cpp`): a link's card shows its image (downloaded once, cropped square by the suite's ffmpeg, which reads YouTube's WebP as well as JPEG / PNG, cached under the data folder); the row that is playing folds out its waveform with the played part and the playhead, and a click there seeks.
- **Native Latch chops** (`native/app/audio_out.*`, main.cpp): a row's Chop button opens WAVdesk's own Latch chop window (its `wdn_latch_chop` library over Etch, from the pinned commit, no stems or palette): regions on the waveform, the picture for a video, play, Speed, Export of audio and video clips. It plays through Latch's one audio output, which Audition now shares: one stream at a time (opening chop stops Audition), the device closed after 10 s with nothing playing. A headless run's chop sidecars follow `--data-dir` instead of landing in the real Latch folder.
- **Native Latch host stubs for the chop library** (`native/app/host_stubs.cpp`): `hostedKeyText` (key words as written) and `writeDataFile` (the grade store, written temp-then-rename beside settings.json, never in a headless run), the two calls WAVdesk's chop library makes beyond the window's.
- **Native Latch on WAVdesk b493153** (the hooks branch): launch arguments and a second launch's handoff are queued through the window's own `enqueue` instead of typing into its prompt, so nothing the user typed is disturbed; the window also fetches yt-dlp before its first lookup on a fresh install (the first paste no longer fails).
- **The native installer build no longer replaces what WAVdesk ships**: `build-release-native.ps1` copies its installers into the Tauri bundle folders only with `-Publish`. WAVdesk's release takes the newest file in `bundle/nsis-embedded`, so every native build had silently become WAVdesk's companion Latch before it was tested; the Tauri embedded installer is back there.
- **Titles keep CJK and other non-Latin text; killed yt-dlp runs stop leaking ~40 MB temp folders** (`src/`): every yt-dlp run gets `--encoding utf-8`, because piped it wrote the Windows ANSI code page and dropped what that cannot hold ("Ünïcödé 試聴 tone" arrived as "Ünïcödé  tone"; PYTHONIOENCODING does not reach the bundled exe). Each core command now also sweeps `%TEMP%\_MEI<digits>` folders that a cancelled (hard-killed) yt-dlp.exe left behind: only ones holding yt-dlp's own `yt_dlp_ejs`, older than 5 minutes, and only after a rename aside succeeds, which Windows refuses while a running yt-dlp has them open. Helps WAVdesk's Latch window too (same core).
- **Native Latch Settings window, and the Tauri app's settings carried over** (`native/app/settings_window.*`, `tauri_import.cpp`): SETTINGS in the title bar has what the Tauri one had (yt-dlp / ffmpeg / lathe path overrides with the path in use under each, the download and clip folders), saved to the same settings.json keys so either app reads the other's; the overrides reach every core it starts as LATCH_YTDLP / LATCH_FFMPEG. On first launch the Tauri window's own choices (save folder, format, mode, thumbnails) are read from its WebView2 localStorage (a LevelDB log, parsed directly) into the native window, then the old webview profile is removed by the app instead of by the installer, which used to delete it before anything could read it.
- **Native Latch plays Audition itself** (`native/app/player.*`): the row's play button plays the file in the app (a strip over the status bar: stop, the name, a seek track, the time; the button again stops it) instead of opening the system player. The suite's ffmpeg decodes it (opus / m4a included, as the audio rule requires) into vpf's own audio on the default output, which is opened only while something plays; no ffmpeg is left running after a stop, the end, or closing Latch.
- **Native Latch installers** (`tools/build-release-native.ps1` + `native/installer/latch.nsi`): both Tauri variants again, the standalone one bundling yt-dlp and ffmpeg (works offline, seeds Shared\bin) and the embedded one without ffmpeg that WAVdesk ships, with the Tauri identity (Program Files\Vacant Systems\Latch, uninstall key "Latch", latch-gui.exe) so either installs over the Tauri app in place.
- **Native Latch GUI (vpf), Windows first** (`native/`, branch feat/native-vpf): the downloader as a standalone vpf app replacing the Tauri GUI, built from WAVdesk native's own Latch window (compiled from a pinned WAVdesk commit, not forked, as native Lathe does) plus the app's frame, Minimize, About with Open Log File, a look chooser (Dev look, VX, Focused, Zen Dark), one copy at a time (a second launch's URLs and files land in the open window), the Shared registry self-registration WAVdesk finds the CLI by, the always-on `latch.log`, and the first-launch copy of an installer's bundled yt-dlp / ffmpeg. Audition opens the system player for now and Chop is not wired yet. Settings start fresh: the Tauri webview's localStorage is not migrated.
- **The Mac build runs on macOS 12 and later**: the `latch` core was built for the build Mac's own OS (minos 26.0), so dyld refused it on macOS 12-25 and Latch (and WAVdesk's bundled copy) could not download or chop. CMake now defaults the deployment target to 12.0, the GUI declares `LSMinimumSystemVersion` 12.0, and the release script aborts on any Mach-O above that floor.

## 2026-10-07

- **Version 0.1.8.** Ships the native arm64 ffmpeg + ffprobe bootstrap on Apple Silicon (no more Intel-only download that needed Rosetta) and the mac mouse-wheel zoom fix.
- **Apple Silicon downloads a native ffmpeg + ffprobe**: when the shared bin lacks them, `latch` now fetches pinned, checksum-verified arm64 builds (martin-riedl.de 1783011502_8.1.2) instead of evermeet.cx's Intel-only ones, which needed Rosetta (or failed without it). Intel Macs keep evermeet. Normally WAVdesk provisions the suite's arm64 pair first, so this is the standalone fallback.

## 2026-10-05

- **A mouse wheel zooms the waveform and image/video views on Mac**: the app now asks macOS whether each scroll came from a notched wheel or a trackpad (WebKit reports a slow wheel notch exactly like a small trackpad swipe, so the old guess panned instead of zooming). Trackpad pan and pinch are unchanged; a receipt line in latch.log records each classification. Port of WAVdesk's fix.

## 2026-09-26

- **Version 0.1.7.** Ships this repo's fixes from the WAVdesk 0.1.8 stabilization round (see the 2026-09-25 entries below).

## 2026-09-25

- **Mac drag-outs report what the drop actually did** (vendored drag crate, synced with WAVdesk): a DAW or Finder drop used to come back as an "unknown" result because only Cancel and Trash were mapped. Copy, Generic, Link and Move are now read correctly; in WAVdesk the old mapping let the chop reaper delete a file a DAW was still using, Latch's clips were not at risk but share the crate.

## 2026-09-04

- **A freshly drawn chop region no longer auto-plays** (shared overlay synced from WAVdesk): drawing selects the region and leaves it silent until you trigger it. The drop path that assumed a just-drawn region was already armed now cages playback only on a region that actually is, so dropping a fresh region no longer loops it.

## 2026-08-30

- **Mac builds are Developer ID signed and notarized**: the mac release script only ad-hoc signed
  (`codesign --deep -s -`), so every DMG it produced was refusable by Gatekeeper on any machine but
  the one that built it, and `--deep` is the flag the notary service rejects outright. It now signs
  inside-out per nested binary with a hardened runtime and secure timestamp, seals the bundle last,
  signs the DMG container, then notarizes and staples. Stapling is what lets an offline tester open
  it without a live round trip to Apple. `--skip-notarize` keeps the fast local path.
- **The prompt opens paths dragged in from Terminal**: a file dragged into Terminal arrives shell
  escaped (`/Users/me/My\ File.wav`), and the path parser, written against Explorer's quoted form,
  kept the backslashes and then could not find the file. Bare POSIX paths are unescaped now, and
  single-quoted paths strip like double-quoted ones. Windows paths and `file://` URIs are untouched,
  since a backslash there is a separator, not an escape. Kept in lockstep with WAVdesk's copy.

## 2026-08-28

- **Depth-preserving audition path** (`3ad4ae6`): both engine lanes were 16-bit sample paths, so
  24-bit WAVs, float WAVs and 24-bit FLACs auditioned with silent depth loss. A new streaming f32
  WAV reader and a symphonia-direct FLAC path carry full depth, and the ffmpeg lane decodes f32 at
  the source sample rate. Chop derive also gained real percent, a working Cancel and a Retry.
- **Full-quality audio in every audible lane** (`baa02a0`): the 22.05 kHz preview companion could be
  heard in local-file sessions. It is now visuals-only (peaks, zero-cross, drag chips); playback
  always gets full quality, deriving one full-rate companion for formats rodio cannot stream.
- **Open local files for chopping from the main window** (`2556db0`): scissors on landed Output
  rows, drag-drop anywhere on the window, local paths in the terminal prompt, and a file picker.
  Local video seeds open paused at the handoff position; clips always cut from the source, never
  the display WAV.

## 2026-08-27

- **Extract honors the input-queue selection** (`44be3db`): with one link selected out of ten,
  Extract downloaded all ten. A selection now narrows the run; no selection keeps the old
  extract-everything default. Applied in lockstep with the WAVdesk-embedded copy.

## 2026-08-26

- **Region looping works on compressed sources** (`d4dbad5`): ffmpeg-decoded sinks (Opus/AAC/WebM,
  i.e. raw YouTube bestaudio) report position relative to where the decode started while rodio
  sinks are absolute, and the collision-physics loop compared the two domains. Also: mouse-wheel
  zoom back to house gain after the mac trackpad tuning multiplied it ~10x, a resume-from-stop
  toggle, and a dead video deck re-takes on the next play instead of staying mute forever.

## 2026-08-20

- **Version stamps unified at 0.1.6** (`807add2`): CMake said 0.4.0 and the GUI 0.1.3. The C++
  banner now derives from `project(VERSION)`, and the mac bundle stops shipping the core twice.
- **Smooth scroll-zoom on macOS** (`3a5d1ee`): momentum scrolling delivers spiky deltas, so raw
  exponential gain made the zoom target jitter. Deltas are EMA-smoothed and reseeded after 120 ms
  idle so a new flick never inherits the previous flick velocity. Lockstep with WAVdesk.

## 2026-08-18

- **Float WAV sources stay float through a clip** (`e510833`): `latch clip` re-encoded all WAV
  output to 24-bit, truncating WAVdesk float32 palette bakes on cuts that are not re-overwritten.
  A dependency-free header sniff emits float32 for float inputs and 24-bit otherwise.

## 2026-07-16

- **Drag crate live-image slot** (`791113e`): keeps the vendored mac drag crate byte-aligned with
  the WAVdesk verb chip. No Latch-side callers yet; Latch chips have no live verb.
- **The first drag on a fresh macOS install no longer crashes** (`eb27a6b`): the pointer poll called
  into `device_query`, whose accessibility assert aborts before the app is in the TCC list. Reading
  NSEvent state directly needs no permission and shows no prompt. The main window also accepts the
  first click while inactive.
- **Dragging a chop clip to the Dock Trash disposes the temp** (`7aea562`): the drag source now
  offers Delete alongside Copy/Move and removes the dragged temp on that verdict, the one drop
  result trustworthy enough to act on without racing an async paste.
- **The first-launch rights notice lands on top** (`65cdbb6`): macOS brought the main window forward
  after the dialog had already shown and focused, burying it. The spawn defers one beat past
  activation and every mac dialog re-raises after show.
- **Transparent satellite windows on macOS** (`7a0b5bf`): About/dialog/settings get mac transparent
  corners; the release script finds Homebrew rustup and names the dmg by actual arch instead of a
  hardcoded x64.
- **Video drag-outs start instantly** (`55f55bb`): a second pre-render slot warms the video variant
  after defaults settle, since the drag strip right half is always a video drag. Also rounded
  corners under the native video layer and rail-button centering for mac font metrics.
- **Instant drag-out via pre-render reuse, real video chips** (`0592f92`): the drag reuses the
  settle-time pre-render when it is still current and on disk, so the OS drag starts inside the
  gesture instead of after ~1s of bare crosshair on mac (there is no follow-chip there). Chip frames
  come from the mac pixel tap rather than a canvas that is never painted, and frame-shaped chips
  cover-crop centered instead of squashing into the strip.

<!-- Seeded 2026-08-29 from the last 15 commits. -->
