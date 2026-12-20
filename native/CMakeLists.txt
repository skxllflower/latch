# Latch's native GUI (vpf): the extract window, standalone, replacing the Tauri GUI in gui/. Its own build, outside
# the core's (the latch CLI at the repo root stays the worker the window drives: expand, probe, extract, update).
#
#   cmake -S native -B native/build -A x64 [-DFETCHCONTENT_SOURCE_DIR_VACANTLABS=<vacant-labs checkout>]
#                                           [-DFETCHCONTENT_SOURCE_DIR_WAVDESK=<wavdesk checkout>]
#   cmake --build native/build --config Release     -> native/build/bin/Release/latch-gui.exe
#   macOS: cmake -S native -B native/build -DCMAKE_BUILD_TYPE=Release && cmake --build native/build
#                                                    -> native/build/bin/Latch.app (build/latch, the core, copied in)
#   a release: tools/build-release-native.ps1 (Windows), tools/build-release-native-mac.sh (macOS)
#
# The window itself is WAVdesk's native Latch window (native/shell/latch_window.*, on the shared ExtWindow, the skins, the
# dialogs and the tool runner), compiled from a pinned WAVdesk commit rather than forked: the two apps show one window.
# app/ is what the standalone adds around it (its own window frame, title buttons, skin switch, About, the launch
# arguments, the self-registration, the file log and the bundled tools' first-launch copy) and app/host_stubs.cpp the few WAVdesk-library calls those shared files make.
# vpf and WAVdesk are both pinned to commits (never a branch); for work on either alongside this, point
# FETCHCONTENT_SOURCE_DIR_<NAME> at a local checkout.
cmake_minimum_required(VERSION 3.20)
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS (the core's floor)" FORCE)
endif()
project(latch_native C CXX)
if(APPLE)
    enable_language(OBJCXX)   # (the chop library's and the shell's macOS sides: *_mac.mm)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# the version: tauri.conf.json's, the one the release script and the installer also read (until gui/ retires)
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/../gui/src-tauri/tauri.conf.json LATCH_CONF)
string(REGEX MATCH "\"version\": *\"([0-9.]+)\"" _ "${LATCH_CONF}")
set(LATCH_VERSION ${CMAKE_MATCH_1})
string(REPLACE "." "," LATCH_VERSION_COMMAS "${LATCH_VERSION},0")

include(FetchContent)
FetchContent_Declare(vacantlabs
    GIT_REPOSITORY https://github.com/skxllflower/vacant-labs.git
    GIT_TAG        1a110af46fe1e275dcd71117374bdf00e5f99219   # vacant-labs main 1a110af4 (Etch 0.2.1), WAVdesk 38fa8901's own pin; vacant-labs main f8427faf (Etch 0.2.0); vacant-labs main 93ab8303 (Etch: a stopped play fades out; vpf: Open preset folder); vacant-labs main, WAVdesk da466100's own pin (Etch: warp markers and Quantize, channels, one-click Trim Silence, region moves, Detect Tempo phase; VX sliders); vacant-labs main, WAVdesk 3ed26cd8's own pin (Etch: the Spectral options strip, the channel switch, strokes past the file's end); vacant-labs main, WAVdesk 553abf6d's own pin (Etch menus as wide as their rows, the spectral round); vacant-labs main (vpf: Editor::onPress; --steps Alt keys); vacant-labs main (vpf: Editor::setTip, a click-through tip window that may leave the editor); vacant-labs main (Etch: VX menus as WAVdesk's, no Gain > row, bass one-shots pitched cleanly; vpf: context menus close after the pointer leaves); vacant-labs main (vpf menu middle ids, TextField scroll back; Etch host-decoded formats, short-note press, playhead clock); vacant-labs main (vpf: popup close crash); vacant-labs main (Etch: Pitch Shift window dropdowns, Ctrl+D, Ctrl+A); vacant-labs main (Etch setPlayEnd: live region play); vacant-labs main (Etch: chop tempo grid ink + origin, host-named drag-outs, the overview strip, bar numbers clear a host's controls); vacant-labs main (vpf: ListView::thumbLane, VX scroll thumbs flush); vacant-labs main (Etch: Pitch Shift round); vacant-labs main (Etch: the Pitch Shift window stays open over the whole file); vacant-labs main (Etch: an edge dragged past the other flips the region); vacant-labs main (the suite's keys, Etch's menus trimmed, the Pitch strip); vacant-labs main (vpf menus round, Etch 0.1.12); vacant-labs main (ETCH_TUNING=OFF; Etch 0.1.11); vacant-labs main (Etch: XTC look, S9, middle-drag zoom, warp peak guard; vpf: TextField types Space, the text probe); vacant-labs main (Etch 0.1.7, the manager 0.3.5); vacant-labs main (Etch 0.1.6, Afterglow 0.1.4); vacant-labs main (the Mac size grip); vacant-labs main (Etch 0.1.5, the manager 0.3.4; Etch: Ui::hidePlayhead; Etch: the grip strip as the Tauri overlay's, its video half); vacant-labs main (macOS: a popup's drag out starts from its press); vacant-labs main (Etch 0.1.3, the manager 0.3.3: the 2026-11-06 round); vacant-labs main (the Latch chop audit: Etch's 10 ms region floor, VX Native's middle dot and en dash); vacant-labs main (Etch 0.1.2, the manager 0.3.2: the 2026-11-05 round); vacant-labs fix/latch-owner-batch (window popups paint only their dirty rects; Etch WaveView::cornerToggles); vacant-labs main (the 0.1.1 release: the drag-out race, the plugin host helper); vacant-labs main (the Etch bug sweep, the vpf menu fix, the manager's Mac port); vacant-labs main, WAVdesk native's own pin (Etch: the Dev Look is called 1-Bit)
    GIT_SUBMODULES vpf/third_party/clap vpf/third_party/vst3/pluginterfaces
)
FetchContent_Declare(wavdesk
    GIT_REPOSITORY https://github.com/skxllflower/wavdesk.git
    GIT_TAG        38fa89010a1f20470091bbfcd987ecbad897caa2   # wavdesk main 38fa8901 (the Etch pin above; Interleave holds its options while it runs; tool backups on the pool); wavdesk main b4da1973 (WAVdesk 0.5.0); wavdesk main 8f51786f (the Etch pin above; Find Similar index safe at exit); wavdesk main (the Etch pin above, chop without warp, region moves, tempo grid, Find Similar popup, folders in collections, tree place memory); wavdesk main (tools run beside a long Uncompress; the VX search caret inside its box); wavdesk main (the Etch pin above; Duplicates toggles, Trim Silence rows, Settings frames); wavdesk main (every popup and the Latch / Lathe windows wear the VX title bar; MP3-in-WAV plays); wavdesk main (dupes, palette renders + batch Redo and Compress run several files at once; no shared window file changed); wavdesk main (Compress names its archive, Compress makes 7z; shared: MenuBuilder::edit prefill, DialogSpec hint/refuse/options + reviseDialog); wavdesk main (the InfoPanel holds its last picture through a pick: no flash between files); wavdesk main (file ops go first, Auto-tag's X + confirm, Pause all holds library jobs only; Settings: greyed buttons look greyed, copy cut, Move database); wavdesk main (menu section titles: a stronger band); wavdesk main (the keyboard reaches the files without a click, visualizer work keeps its keys, Tab always searches, Alt+arrows, Shift+F10); wavdesk main (tooltips leave the window in their own click-through window; a cut-short name tips its full name, deep tree rows too); wavdesk main (Tools run at once on one file from the menu, folders' Include subfolders, the batch confirm everywhere; mini Find Similar bars; cloud badges for new files); wavdesk main (right-click menus close after the pointer leaves, About X centred, tree drops onto what a drag carries refused, tree folders open on release); wavdesk main (chop playhead latency, m4a chop, rename first key, mini middle-click, hang recorder); wavdesk main (its vacant-labs pin c3c879c8: popup close crash); wavdesk main (its vacant-labs pin 274a7ac0: Etch Pitch Shift dropdowns, Ctrl+D, Ctrl+A); wavdesk main (chop: a region resized while it plays, the play follows; File In Use prompt); wavdesk main (Latch chop: tempo grid, <source>_<NN> clips, batch drag-out + Export All Regions, overview strip; .doc reading); wavdesk main (Latch chop: Shift+arrow crash fixed, cue no longer stuck in a region, fade keys on the selected region, region rows grab, dialogs over the chop window + Enter, stem lane halves; temp-files audit 2); wavdesk main (the Outputs loader turns, Play / Stop, inline rename; the temp-files audit incl. Latch staging sweeps; VX scroll thumbs flush, vacant-labs 48b960cb); wavdesk main (the Patcher / rack round, Eraser sampler formats, MIDI curve handles); wavdesk main (Latch rows: buttons slide over the hidden X, VX status glyphs lit green); wavdesk main (tree arrivals listed, a renamed disk row not shown twice); wavdesk main (leaving mini mode shows the folder opened in it); wavdesk main (pins vacant-labs 839a95b0); wavdesk main (a click on a search suggestion applies it); wavdesk main (Collapse all scrolls the tree to its top); wavdesk main (owner bug note, MIDI follows the focused window, stem lanes as chop regions, grab hand on region bodies); wavdesk main (Latch chop: Space plays what is current, the restart / resume toggle, the suite's keys); wavdesk main (0.3.15: menus round, chop cue + scissors hover); wavdesk fix/latch-chop-cue-hover (the chop cue: a click while it plays seeks, a stop keeps the placed cue; the scissors hover); wavdesk main (0.3.14 + ETCH_TUNING=OFF); wavdesk main (0.3.12+: the Files review round, inline New collection, the status bar round); wavdesk main (0.3.10: the settings listener crash fix, the folder kept to the disk); wavdesk main (0.3.9); wavdesk main (0.3.8 + the macOS to_string build fix); wavdesk main (0.3.8: the palette x chop rounds 1 to 8, the resize UI fixes); wavdesk main (0.3.7: the tab row, the zoom direction); wavdesk main (0.3.6 + the macOS Rect build fix); wavdesk main (WAVdesk 0.3.6); (chop loop gestures as Tauri: re-seat mid-drag, playhead hidden in a wall drag, click outside the loop plays the file); (chop loop follows its region, Play after Stop loops the region); (chop drag-outs pre-rendered, transports on the panes as Tauri's); (chop video drag-out from the strip, the queue scissors centred); wavdesk main (0.3.5: the chop video follows a region switch, ExtWindow::titleAtRight, its vacant-labs pin 03edbae5); wavdesk main (0.3.3: the Latch chop audit fixes, its vacant-labs pin b6c228b2); wavdesk main (the Latch chop audit: confirmQuit, the bar fitting its width, keys whatever has focus, temp folders off the UI thread; its vacant-labs pin 2c943a6c); wavdesk main (0.3.2: the Latch chop audit fixes, the tree paste, its vacant-labs pin af95bf99); wavdesk fix/latch-owner-batch (the Latch round: chop cookies + tool log, one-pass chop wave, VX / Focused chop UI; buttons measured as drawn); wavdesk main (0.3.1, its vacant-labs pin a2990c99); wavdesk main (ExtWindow::macButtons, the scrolled rules cut to their column); wavdesk main (its vacant-labs pin 7895084e); wavdesk main (the Mac shell merged in) (macOS: the own bundle's coredist core, never the GUI itself; Command+Enter), on feat/native-shell (--setup's verbs under HKCU, not the HKLM root; the Manager --setup / --uninstall; the Latch hooks merged in: enqueue, thumbnail / fold-out hooks, the chop library, the row icons' gap, std-handle-only inheritance, drop / addOutput / Backspace / local lengths, chop folders / resume / channel split, region drag-out, video controls, ExtWindow tooltips + Tauri's tip texts, parity round 2, one-file drop; the "1-Bit" look label, vacant-labs 030d8d34; VX menus hover green)
    GIT_SUBMODULES ""
)
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(JSON_Install    OFF CACHE INTERNAL "")
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
foreach(dep vacantlabs wavdesk)
    FetchContent_GetProperties(${dep})
    if(NOT ${dep}_POPULATED)
        FetchContent_Populate(${dep})
    endif()
endforeach()
FetchContent_MakeAvailable(nlohmann_json)
set(VPF_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${vacantlabs_SOURCE_DIR}/vpf ${CMAKE_BINARY_DIR}/vpf)
# Etch (the chop window's waveform, regions and sound: etch_ui) and WAVdesk's chop library over it (wdn_latch_chop,
# native/chop/README.md in the pinned commit). ETCH_DR_LIBS=PRIVATE as WAVdesk builds it; EXCLUDE_FROM_ALL: only what
# Latch links is built (not Etch's own plugins and app)
set(ETCH_DR_LIBS PRIVATE CACHE STRING "" FORCE)
# ETCH_TUNING=OFF: Etch without its pitch / time-stretch engines (M3, S9, Clean Stretch, the pitch op, retime, the Pitch
# view; vacant-labs plugins/etch/core/CMakeLists.txt): the chop window only chops, so the binary carries none of them. A pin
# older than the option ignores it
set(ETCH_TUNING OFF CACHE BOOL "" FORCE)
add_subdirectory(${vacantlabs_SOURCE_DIR}/plugins/etch ${CMAKE_BINARY_DIR}/etch EXCLUDE_FROM_ALL)
include(${wavdesk_SOURCE_DIR}/native/chop/latch_chop.cmake)

# WAVdesk's shell files the window is made of (each one unchanged; native/shell in the pinned commit)
set(WD ${wavdesk_SOURCE_DIR}/native/shell)
set(LATCH_SHARED_SOURCES
    ${WD}/latch_window.cpp ${WD}/ext_window.cpp ${WD}/external_tools.cpp
    ${WD}/look.cpp ${WD}/skin.cpp ${WD}/skin_focused.cpp ${WD}/skin_vx.cpp ${WD}/skin_zen.cpp
    ${WD}/dialog_window.cpp ${WD}/popup_motion.cpp ${WD}/window_place.cpp ${WD}/window_fit.cpp
    ${WD}/ui_state.cpp ${WD}/settings_store.cpp ${WD}/core_process.cpp ${WD}/dev_run.cpp
    ${WD}/menus.cpp ${WD}/context_menu.cpp ${WD}/commands.cpp ${WD}/rename_engine.cpp)
set(LATCH_APP_SOURCES app/main.cpp app/latch_app.cpp app/app_icon.cpp app/about_window.cpp app/host_stubs.cpp app/self_register.cpp app/setup_cli.cpp app/app_log.cpp
    app/player.cpp app/tool_paths.cpp app/settings_window.cpp app/tauri_import.cpp app/audio_out.cpp app/thumbs.cpp app/chop_midi.cpp)

if(APPLE)
    set(LATCH_EXE_NAME Latch)        # (Latch.app, as the Tauri bundle was named)
else()
    set(LATCH_EXE_NAME latch-gui)    # (the Tauri exe name: the installer, the uninstall key and WAVdesk look for it)
endif()
vpf_add_standalone_app(latch_gui NAME ${LATCH_EXE_NAME} BUNDLE_ID com.vacantsystems.latch VERSION ${LATCH_VERSION}
    SOURCES ${LATCH_APP_SOURCES} ${LATCH_SHARED_SOURCES}
    PLIST ${CMAKE_CURRENT_SOURCE_DIR}/app/Info.plist.in
    ICON ${CMAKE_CURRENT_SOURCE_DIR}/../gui/src-tauri/icons/icon.icns
    WIN_RC ${CMAKE_CURRENT_BINARY_DIR}/latch_gui.rc)
target_include_directories(latch_gui PRIVATE ${WD} ${CMAKE_CURRENT_SOURCE_DIR}/compat)
target_link_libraries(latch_gui PRIVATE vpf::app nlohmann_json::nlohmann_json wdn_latch_chop)
target_compile_definitions(latch_gui PRIVATE LATCH_VERSION="${LATCH_VERSION}")
# the VX skin's packs, embedded as WAVdesk embeds them (skin_vx.cpp reads kWavdeskVx)
file(GLOB LATCH_VX_FILES CONFIGURE_DEPENDS ${wavdesk_SOURCE_DIR}/native/assets/vx/*.json ${wavdesk_SOURCE_DIR}/native/assets/vx/*.pack)
vpf_embed_assets(latch_gui SYMBOL kWavdeskVx FILES ${LATCH_VX_FILES})
# the app's own icon picture (the 1-Bit title strip, drawn in its ink: app_icon.cpp)
vpf_embed_assets(latch_gui SYMBOL kLatchIcon FILES ${CMAKE_CURRENT_SOURCE_DIR}/../gui/src/assets/app-icon.png)
if(WIN32)
    set(LATCH_ICON ${CMAKE_CURRENT_SOURCE_DIR}/../gui/src-tauri/icons/icon.ico)
    configure_file(app/latch_gui.rc.in ${CMAKE_CURRENT_BINARY_DIR}/latch_gui.rc @ONLY)
    # the UTF-8 active code page: the CRT opens UTF-8 paths as such (the core binary's pair)
    target_sources(latch_gui PRIVATE app/latch_gui.manifest)
    target_compile_definitions(latch_gui PRIVATE UNICODE _UNICODE)
    target_link_libraries(latch_gui PRIVATE shell32 ole32 urlmon winmm)   # (winmm: the chop's MIDI input)
    target_sources(latch_gui PRIVATE ${WD}/midi_input_win.cpp)
elseif(APPLE)
    # the shell's macOS OS calls (context_menu.h's os::openPath and the rest: Finder, the window frames)
    target_sources(latch_gui PRIVATE ${WD}/os_shell_mac.mm)
    set_source_files_properties(${WD}/os_shell_mac.mm PROPERTIES COMPILE_OPTIONS -fobjc-arc)
    target_link_libraries(latch_gui PRIVATE "-framework Foundation" "-framework AppKit" "-framework CoreServices" "-framework IOKit"
                                            "-framework CoreMIDI")   # (the chop's MIDI input)
    target_sources(latch_gui PRIVATE ${WD}/midi_input_mac.cpp)
    # the latch CLI into the bundle after every build (app/bundle_core.cmake: Contents/MacOS/coredist/latch, re-signed);
    # LATCH_CORE_BINARY is the core's own build (the repo's build/, as tools/build-release-native-mac.sh makes it)
    set(LATCH_CORE_BINARY ${CMAKE_CURRENT_SOURCE_DIR}/../build/latch CACHE FILEPATH "The latch CLI Latch.app carries")
    add_custom_target(latch_bundle_core ALL
        COMMAND ${CMAKE_COMMAND} -DCORE=${LATCH_CORE_BINARY} -DAPP=$<TARGET_BUNDLE_DIR:latch_gui>
                -DIDENTITY=${VPF_CODESIGN_IDENTITY} -P ${CMAKE_CURRENT_SOURCE_DIR}/app/bundle_core.cmake
        COMMENT "Latch.app: its latch CLI" VERBATIM)
    add_dependencies(latch_bundle_core latch_gui)
endif()
