# Dear ImGui / Windows / DX11 adapter

Use custom `ImDrawList` drawing for reference-specific surfaces. Prefer stock ImGui text fields, popups, and color controls. Use stable IDs and local state for all custom widgets. Scale all coordinates, hit regions, radii, and fonts consistently. For a custom standalone panel read [motion-interaction-window.md](motion-interaction-window.md): the UI must fill one native window, with motion and useful local interaction. Avoid an OS-decorated host containing another decorated panel.

The starter vendors Dear ImGui v1.91.9b, with its MIT license. It builds using Visual Studio C++ Desktop tools and a Windows SDK; no CMake or runtime download is required. `/MT` avoids an external VC runtime dependency. Windows system fonts are loaded from Windows and are not redistributed.

Implement `void SetupUI()` and `void DrawUI()` in a C++ file. Then initialize and build:

```powershell
python scripts/init_project.py --framework dear-imgui --ui my_ui.cpp --out output
powershell -ExecutionPolicy Bypass -File output/build.ps1
./dist/ScreenshotUI.exe
```

The generated build writes `ScreenshotUI.exe` to the `dist` folder beside the project. Its standalone host uses `--capture-dir <folder>` to write an actual rendered `capture.bmp` after four frames and exit. The sample UI in this repository is more elaborate and captures 16 scenes.

The starter has a borderless rounded native host, caption/resize hit regions, monitor-aware maximize, DPI handling, framebuffer capture independent of desktop occlusion, minimize/resize handling, and WARP fallback. Draw matching caption controls in your UI and call `RequestHostClose()` or `RequestHostMinimize()`; `IsReferenceCapture()` lets the UI freeze animation for measurements. `src/motion.h` provides reusable elapsed-time easing. The host's 1136 by 740 design dimensions and hit regions must be adapted to the user's measured reference. Check every DX11 call used in extensions and release owned COM resources. For other platforms/backends preserve the UI renderer and replace the host using the corresponding upstream example.

No automatic screenshot-to-code model runs inside the scripts: the skill directs the coding agent's visual reasoning and editing. The reusable tools provide deterministic analysis, scaffolding, capture, comparison, and termination checks.
