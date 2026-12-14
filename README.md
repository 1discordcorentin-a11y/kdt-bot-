# Screenshot to Native UI

A portable agent skill and a separate **C++ Dear ImGui / Win32 / DirectX 11 demo** reconstructed from the fourteen supplied screenshots. The demo contains local UI state only. Buttons labelled Execute, Dump, Heal, or similar never perform those operations. Text boxes, toggles, sliders, popups, color pickers, navigation and mode switching are interactive.

## Try the executable

Open `dist/ScreenshotUI.exe`. It needs Windows 10/11 and DirectX 11, with software-rendering fallback. No installer, injected module, game, network service, or external VC runtime is required. Arial Bold is read from Windows. Font Awesome Free 5.15.4 icons are embedded in the executable; no separate font files are needed to run it.

Use the sidebar and Basic/Advanced buttons to explore the references. The panel itself is the borderless native window. Drag the logo area or the thin top margin; resize with the edges/corners. Double-click the logo area to maximize/restore. Use the small minimize/close buttons at the upper right, or Alt+F4. There is no separate Windows title bar. The panel fills the native client surface and keeps its rounded outline.

Screens represented: Player, Weapons, Vehicle, Aimbot, Visuals Local/Players/Peds/Vehicles, Community Menus, Basic settings, Executor, Dumper, Triggers, Event Logger, Event Blocker, and Advanced settings. MH Settings and Premium Menus use the available settings/list presentation because their actual page contents were not supplied. Some tab contents are inferred from the shared visible components.

## Motion and interaction

Navigation highlights glide between pages, toggle knobs and colors ease smoothly, controls show hover/press feedback, pages slide into place, and dropdowns fade in. Captures disable motion to show a settled reference state.

Click a key badge to capture a new local binding; Escape cancels. Sliders support dragging, mouse wheel and keyboard arrows. The Event Blocker preview supports adding, filtering, selecting and removing local names; it performs no external actions. Editor tools reset, clear, or insert sample text. Action buttons show brief UI feedback.

## Build and validate

Install Visual Studio with **Desktop development with C++** and a Windows SDK. Dear ImGui v1.91.9b source and license are vendored; building does not download dependencies.

```powershell
powershell -ExecutionPolicy Bypass -File demo/build.ps1
./dist/ScreenshotUI.exe --capture-dir demo/captures/rendered
./dist/ScreenshotUI.exe --self-test
python -m pip install -r screenshot-to-native-ui/requirements.txt
python screenshot-to-native-ui/scripts/test_helpers.py
```

The application capture flag writes 16 BMP framebuffer captures and exits. `--self-test` exercises 31 checks through real ImGui mouse/text input events and writes `interaction-test.json` in the working directory. It exits with code 2 on a failed check. Animation progress is checked, and three rendered toggle states are saved in `interaction-captures`. `python demo/test_native_window.py` verifies the borderless native frame, dragging/resizing hit regions, move/resize, rounded region, minimize/restore/maximize and close against its own process. Captures are actual GPU-rendered output, not screenshot backgrounds.

Implementation: `demo/src/ui.cpp` contains UI drawing and local state; `demo/src/main.cpp` owns the Win32/DX11 host; `demo/src/capture.h` reads the rendered framebuffer. The default design is 1136 by 740; wide Visuals captures use 1600 by 740 and keep the sidebar width consistent. `demo/layout.json` records representative measured components and uncertainty. The examples omit the purple video backdrop, oversized video headings, game map and mouse pointer from the supplied images.

## Install the skill

Copy the complete skill folder, including assets and scripts, to your agent's skill directory. Run these commands from this repository:

Codex:

```powershell
Copy-Item -Recurse screenshot-to-native-ui "$env:USERPROFILE/.codex/skills/screenshot-to-native-ui"
```

Claude Code, as a project skill:

```powershell
New-Item -ItemType Directory -Force .claude/skills | Out-Null
Copy-Item -Recurse screenshot-to-native-ui .claude/skills/screenshot-to-native-ui
```

Cursor, as a project skill:

```powershell
New-Item -ItemType Directory -Force .cursor/skills | Out-Null
Copy-Item -Recurse screenshot-to-native-ui .cursor/skills/screenshot-to-native-ui
```

Honor a custom `CODEX_HOME` by using its `skills` directory instead. If a destination exists, review it before replacing it. Reopen the agent session after installation. The portable `SKILL.md` carries the workflow; `agents/openai.yaml` supplies optional Codex interface metadata.

Example prompt: “Use $screenshot-to-native-ui to recreate these screenshots in C++ Dear ImGui using Win32 + DirectX 11. Produce a separate UI-only executable, capture it and compare the application crops.”

## What the skill actually automates

The skill also requires faithful fonts/icons/minor details, subtle animations, usable local interaction, and a single native panel for screenshot-style desktop demos. Its bundled DX11 starter includes the borderless host and reusable motion helper; the generated UI supplies matching caption controls and uses `IsReferenceCapture()` to freeze motion for comparison.

The coding agent interprets the screenshot, writes the UI and corrects visual differences. Deterministic helpers measure image size/colors/edge candidates, initialize a complete DX11 project around an agent-authored UI, capture Windows client areas, compare images and track iteration stopping conditions. There is no embedded OCR or autonomous computer-vision-to-source model.

The shipped generator supports **Dear ImGui + Win32 + DX11**. Other languages/frameworks are handled through agent-authored adapters using official documentation. They are not claimed as built-in tested generators.

Comparison reports include RGB error, mean 8x8 grayscale SSIM, edge error and dHash similarity. `--crop left top right bottom` crops the reference. `--resize-rendered` explicitly normalizes the render to the crop dimensions. The report records normalization; it must not be treated as pixel-perfect registration. Inspect typography and component geometry visually as well as reading scores. The default target is 0.98 SSIM, not a promised achieved accuracy. Termination settings are CLI arguments to `iteration_status.py`; it stops at target, 15 iterations by default, or a three-result plateau. The agent does source correction between comparisons.

```powershell
python screenshot-to-native-ui/scripts/analyze_image.py reference.png --out analysis.json
python screenshot-to-native-ui/scripts/compare_images.py reference.png render.png --out comparison
python screenshot-to-native-ui/scripts/iteration_status.py comparison/report.json --target 0.98 --maximum 15
```

## Limitations and troubleshooting

The supplied images are blurred/compressed and have inconsistent application proportions. Exact original fonts and icon assets were unavailable; the revised demo uses Arial Bold, Font Awesome glyphs, and measured vector reconstructions of the brand marks. These selections are evidence-based approximations, not confirmed original assets. The preview is a reconstruction, with no 98% fidelity claim. See `demo/verification.json` and `demo/comparison/report.json` for executed checks and the measured comparison. `demo/fidelity/final-comparison/summary.json` covers all fourteen supplied reference windows and five local detail regions. `demo/fidelity/fidelity-record.json` records font/icon provenance and remaining discrepancies. Run `python demo/verify_visuals.py` to regenerate those comparisons from the saved captures.

For a compiler-not-found error, install C++ Desktop tools; the build locates Visual Studio through vswhere. If no window renders, check DirectX support or graphics drivers. The framebuffer capture mode uses the DX11 backbuffer and works without a desktop screen grab. `capture_window.py` instead captures visible desktop pixels, so occluded windows are not valid references. A failed build returns an error; no executable is fabricated.

## Licensing

Original project code is MIT licensed. Dear ImGui remains under its included MIT license. The embedded Font Awesome Free 5.15.4 font is under SIL OFL 1.1; its license is included in `demo/assets/Font-Awesome-LICENSE.txt`. Supplied screenshots are user-provided reference material; no ownership or redistribution rights are asserted. Windows fonts are not bundled.
