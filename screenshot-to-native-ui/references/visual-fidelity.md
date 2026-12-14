# Fonts, icons, and detail verification

Use this reference for every screenshot reconstruction. The target is correctness of every visible detail at the reference's native resolution. A plausible theme or a high score over mostly empty space is insufficient.

## Establish evidence before drawing

Inspect the sharpest supplied image for each component. Separate source pixels from compression, video blur, cursor overlays, and scaling artifacts. Record the application crop, native dimensions, DPI assumptions, and any normalization. Do not introduce blur, stretching, or downscaling to conceal mismatches.

Search authorized project assets, font files, styles, resource bundles, and dependency manifests for the originals. Use official asset sources when identification requires research. Record the file, family/package version, glyph or asset identifier, and license/provenance. Do not assume the screenshot uses the operating system's default font or a familiar icon library.

For each significant component, maintain a small fidelity record: reference bounds, intended style, asset/font source, confidence, rendered evidence, known discrepancy, and status (`verified`, `approximate`, or `unresolved`). Avoid listing guessed measurements as exact.

## Typography

- Match family, actual font file/face, weight, size, line height, letter spacing, case, and text content. Check punctuation, help markers, ellipses, numbers, and key labels. Use the matching weight face instead of synthetic bold when available.
- Compare representative strings at native resolution: a navigation label, a heading, a number, and dense control text. Check distinguishing glyphs, total text width, cap/x-height, baseline, and left/right edges. Similar width alone does not establish the correct family.
- Validate text metrics with the actual loaded font and renderer. Recalculate centering, right alignment, help-marker placement, truncation, and hit regions after any font change. Prevent overlap, clipping, unintended wrapping, and silent fallback or missing glyphs.
- Match rasterization, hinting, antialiasing, atlas sampling, and DPI behavior where evidence permits. Keep text sharp at the intended DPI. Investigate renderer differences instead of changing the font arbitrarily to compensate.
- When exact identification is impossible, compare a small set of supported candidate faces, choose using rendered evidence, and report the selected approximation. Do not claim the original font was recovered.

## Icons and logos

- Use the original asset or exact icon family, version, style, and glyph where identified. Similar meaning does not establish a visual match. Avoid emoji, ASCII substitutes, and generic triangles/gears in place of the reference's distinct icon.
- Check silhouette, view box, aspect ratio, stroke thickness, filled versus outlined style, corner shape, optical size, baseline, and label gap. Measure visible artwork bounds rather than relying only on the image canvas or font advance.
- Verify normal, hovered, selected, active, and disabled colors/opacity where supplied. For icon fonts, verify the loaded glyph range, merge settings, offset, size, and absence of fallback glyphs. For textures, check alpha, tint, filtering, and transparent padding.
- If no original is available, reconstruct a simple icon with measured vector geometry when appropriate, compare its enlarged crop, and label it as reconstructed. Keep logos faithful to the reference; do not invent a replacement mark. Preserve the application's rendering approach and asset rights.

## Minor details

Check component positions, dimensions, padding, gaps, separators, border widths, corner radii, gradients and their direction/stops, surface opacity, shadows, glows, and layer order. Measure in reference pixels and translate consistently to the implementation's coordinate system.

Check toggle track/knob sizes and offsets, slider track/handle shapes, dropdown arrows, keybind badges, selected-tab gradients, color swatches, scrollbars, graph strokes, focus outlines, empty-state placement, and tiny help indicators. Match shared components consistently across pages. Never omit a visible detail merely because it is small.

## Rendered acceptance checks

1. Build and capture the final implementation at the reference dimensions and intended DPI. After edits, inspect fresh output rather than an earlier capture. Where multiple scales must be supported, also check the requested target scales for clipping and font sharpness.
2. Inspect the complete window and tight component crops side by side. Use native-resolution views plus enlarged nearest-neighbor crops or overlays for baselines, strokes, edges, and icon silhouettes. Include representative text, every distinct icon, repeated controls, and the smallest decorations.
3. Run the comparison helper separately on critical text/icon/control regions. Crop both images to corresponding regions before comparison. Report each metric with its crop and normalization; keep whole-window scores separate. The helper's SSIM, RGB/edge error, and dHash do not prove font identity or semantic correctness.
4. For measurable geometry, aim for no more than one reference pixel of edge, baseline, or spacing error unless the source's blur/scale makes that unresolvable; document the uncertainty. This tolerance is an implementation target, not a claim that the supplied helper measures all geometry automatically. Compare colors in stable interior regions rather than antialiased edges.
5. Fix the largest remaining discrepancy, then inspect small details. Recapture and repeat while improvements remain within the configured iteration limit. Test hover/selected/disabled states that the references show and verify locally inferred states remain coherent.
6. Mark fidelity verified only when both the applicable visual checks and configured measured target pass. A score alone, a successful compile, or working interaction is insufficient. If exact assets are missing, the source is ambiguous, rendering is unavailable, or iteration stops with mismatches, deliver the best result with those items marked approximate or unresolved. Do not describe it as pixel-perfect.

The final fidelity report should identify the actual fonts and icon sources, inspected component crops, capture dimensions/DPI, measured comparisons, and remaining mismatches. Keep the report proportional to the interface; the evidence matters more than a long checklist.
