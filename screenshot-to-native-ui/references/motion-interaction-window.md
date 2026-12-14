# Motion, interaction, and a single native UI surface

These requirements apply to the user's standalone screenshot-style desktop demos. Preserve explicit user choices and references that instead require normal OS decorations. Keep styling and settled geometry faithful to the supplied images; motion should improve response without redesigning the interface.

## Motion

- Animate the navigation highlight between positions, ease toggle knob position and track color, add hover/press feedback, and use restrained page slides or fades and popup transitions. Animate slider presentation without adding lag to direct dragging. Use short transitions, typically 100–220 ms, unless reference motion or user preference establishes otherwise.
- Use elapsed seconds, stable component/page IDs, clamped delta times, and interruptible transitions that follow a newly selected target. Exponential easing such as `current += (target-current)*(1-exp(-speed*dt))` remains consistent across frame rates. Avoid restarting an animation every frame, sharing state between unrelated widgets, or growing transient state without bounds.
- Keep visual and input positions consistent during transitions. Do not interpolate mouse state or delay clicks, typing, and value changes. Restore drawing origins and clipping after moving content; caption buttons and sidebar drag regions should stay in place.
- The starter provides `src/motion.h` for reusable time-based values. Respect an explicit reduced-motion preference where provided. Make reference capture freeze or settle motion through a dedicated mode so partial transitions do not contaminate visual comparisons. Test the running animations separately with motion enabled.
- Verify at least two different intermediate rendered states of a representative animation. Checking that a boolean changed is insufficient to establish visible animation. After the final change, use fresh captures from the rebuilt executable.

## Interaction

- Buttons need distinct hover, pressed, selected, and keyboard-focus feedback. For custom ImGui controls enable navigation explicitly where appropriate; a plain `InvisibleButton` otherwise disables keyboard navigation by default. Show focus treatment for keyboard navigation without leaving distracting outlines after every mouse click.
- Toggles change immediately and animate presentation toward the new value. Sliders support dragging, clamping, keyboard arrows and wheel input when hovered; keyboard input must not prevent subsequent pointer hover/wheel use. Keep thumb drawing and hit areas aligned at every scale.
- Dropdowns open, select, close outside, and support keyboard dismissal. Text fields accept editing normally; popups and child scroll regions must not steal unrelated input. Prevent the root canvas from accumulating accidental scroll offsets that hide icons or other fixed elements.
- Key badges can enter local capture mode, show a clear prompt, accept a supported key, and cancel with Escape. Exclude pointer/wheel events from key capture unless explicitly supported. Store bindings per control, rather than globally by a repeated label.
- When the screenshot includes editable lists, implement local add/remove, deduplication, row selection, filtering, empty input handling and scrolling. Editor controls may clear/reset or insert sample text locally. Action buttons may provide a short, non-blocking preview toast. Keep all of this UI-only when requested: do not execute code, modify game state, collect events, dump files, invoke network operations, or connect a backend based on a screenshot label.
- Use sensible local demonstration behavior for unseen states, and report inference rather than presenting it as recovered original behavior. Do not add sample entries to a reference's empty list just to make it look populated.

## Native window: the panel is the window

For a custom Dear ImGui desktop panel, render one undecorated root ImGui canvas filling the native client area. Keep genuine dropdowns and color-picker popups as needed; they are not a second decorated host panel.

For Win32 + DX11:

- Create a borderless top-level host with the needed resize/system-menu/minimize/maximize capabilities. Handle `WM_NCCALCSIZE` for both initial and subsequent calculations so the whole native rectangle is client content. Force `SWP_FRAMECHANGED` after creation/style changes to clear cached frame insets. Do not apply `AdjustWindowRect` decoration padding to an already fully custom client surface.
- Implement `WM_NCHITTEST` for edges/corners and a usable caption drag region such as the logo area or top strip. Keep tabs, text inputs, and minimize/close buttons in `HTCLIENT`; do not turn the entire header into a drag target that swallows control clicks. Preserve native caption dragging and double-click maximize/restore behavior where appropriate.
- Draw functional minimize and close controls inside the UI when OS caption buttons are removed. Preserve Alt+F4 and normal close/shutdown behavior. Do not terminate a process just to implement its own close button.
- Match native rounded clipping to the panel instead of leaving square outer corners or a second black border. If using `SetWindowRgn`, update on resize and remove/adapt the region on maximize; transfer/delete region handles correctly. Respect monitor work areas so maximizing does not cover the taskbar.
- Handle DPI changes, minimum sizes, and resize constraints so the panel fills the host without an internal window floating in letterbox margins. Avoid stretching typography. Adapt wide reference layouts with consistent sidebar/control measurements rather than squeezing them into a fixed narrow canvas.
- Queue DX11 swap-chain changes on resize, release old render targets, handle minimize/occlusion and software fallback, and clean up owned resources. Do not introduce background process logic into the UI recreation.

The shipped Win32/DX11 starter supplies this native host and `RequestHostClose()`, `RequestHostMinimize()`, and `IsReferenceCapture()`. The agent-authored UI must draw its own matching caption controls and fill the client surface; these are not automatically added over the reference.

## Acceptance and delivery

Exercise the real input path for navigation, toggles, slider pointer/keyboard/wheel behavior, dropdown selection/dismissal, color picking, text entry, local list changes and key capture as applicable. Verify intermediate animation values and rendered frames. Test the native frame independently: initial outer/client equality, no unwanted caption, caption/client/resize hit regions, rounded corners, actual move/resize, minimize/restore/maximize and clean close. Target only the application's own process during native automation.

Capture the actual framebuffer for visual evidence. Desktop captures can include occluding applications and must be inspected before use; an occluded image does not verify this app's appearance. Freeze motion for the reference comparison, keep it enabled for the motion test, and report which mode was used.

Deliver a separate executable, source/build instructions, matching assets and licenses, current captures, executed check results, and brief window/control instructions. Verify packaged executable bytes match the final build. Never reuse old screenshots, test results, or fidelity claims for changed behavior without stating their limits.
