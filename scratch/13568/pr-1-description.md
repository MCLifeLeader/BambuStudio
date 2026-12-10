## Why

Bambu Studio could copy an editable object within one running instance. Working across two open projects meant saving or exporting the selection and importing it into the second project. That interrupted iteration and still left users to reconcile filament assignments and plate layout.

This PR lets users copy complete, editable objects between Studio instances. A selection can land on the active destination plate or bring over its selected plates. The destination keeps its own printer and process settings. [Upstream request #13568](https://github.com/bambulab/BambuStudio/issues/13568)

The feature branch starts from upstream `master` and merges Bambu Studio `v02.09.02.65`, the release baseline used for the Windows and WSL validation builds.

## What changes

| Area | Change | Why it matters |
| --- | --- | --- |
| Cross-window Copy and Paste | The native object format carries complete editable objects or selected linked instances on Windows, macOS, and Linux. Cut, part and settings paste, and ordinary text editing keep their existing behavior. | Users can move editable work between projects without an export and import. |
| Editable model data | The object payload preserves multipart geometry, modifiers, painting, editable text and SVG, layer ranges and profiles, per-object overrides, and the selection’s transforms and printability. Paste validates the payload before insertion. | Users can continue editing the result, and rejected data leaves the destination project intact. |
| Plate sets | A selection spanning plates preserves their order, names, membership, and exact plate-relative positions. Select All includes empty plates. A partial selection transfers only the plates it uses. Paste preserves customized empty destination plates and uses the destination’s settings for new plates. | Users can reuse a multi-plate layout while keeping the target project’s printer and process choices. |
| Placement and printability | Single-plate paste can shift the selection together. Paste checks the destination’s bed, rotated footprints, nozzle reach, sequential clearance, spiral-vase rules, and prime tower. The preflight and slicer use the same effective plate configuration and printability rules. | A paste that fits the source plate can be accepted or rejected against the constraints of the destination before it changes the project. |
| Filaments | Paste reuses compatible destination slots or adds the needed slots and project presets. It remaps object, part, layer, paint, and print-role assignments, and preserves support flags, color ramps, and mixed recipes. Mixed components need a common installed nozzle diameter. | The pasted objects keep their intended assignments, and existing destination objects keep theirs when the palette order changes. |
| Undo and redo | Paste records its changes as one action, including added objects, plates, and palette changes. | Users can undo the paste without manually restoring each affected part of the project. |
| Linux clipboard | The X11 receive path limits announced and accumulated transfer size and has a transfer deadline. | Oversized or stalled data can be rejected during transfer. |

## Try the copy and paste workflow

1. In Preferences, clear **Keep only one Bambu Studio instance**. Open two instances of the same test build with different projects.
2. In **Prepare**, select a whole object or a subset of its linked instances. Copy with Ctrl+C or Command+C. Activate the destination plate and paste with Ctrl+V or Command+V. Verify editability, placement, and filament assignments, then try Undo and Redo.
3. Repeat with objects on two source plates and an empty source plate. Use **Select All** before Copy to include empty plates. Verify the plate order and names, the objects’ position on each plate, and that any customized empty destination plate is preserved.

## Copy and paste fixes

| Issue exposed by Copy or Paste | Fix |
| --- | --- |
| Undo could discard a separately added filament, restore a deleted one, or resolve an old slot number after an undo branch was discarded. | Clipboard history retains slot identities. Undo removes and restores the slots owned by the paste and resolves saved assignments, purge data, and layer tool changes against the current palette. |
| Adding a physical filament during paste could shift mixed-slot references or overwrite inherited nozzle assignments. | Paste and the filament sidebar use the same slot ordering. They remap affected wall, infill, and support roles, plate mappings, and print order while preserving inheritance, including explicitly empty maps. |
| Paste could reject an eligible nozzle on a plate with an explicitly empty inherited map. | Paste preflight and background slicing share the plate configuration overlay used to resolve the map. |
| A plate-set paste could consume a customized empty plate. | The active plate is reused only when its settings match a fresh plate and the incoming layout fits. |
| Copy could miss uncached plate membership in a loaded project or silently omit an off-plate instance. | Copy recovers plate membership from placed geometry when needed. It reports an unassigned instance that prevents a plate-set copy. |
| Clone could replace the originating window’s last explicit Copy. | Clone uses its own temporary selection buffer. The last explicit copy remains available in both windows. |
| A disabled reference could count as a second printable object or fail a spiral-vase check for settings it would never slice. | Preflight and preview apply the same rule at both object and instance level. All transferred geometry still has to fit. |

## Known limitations

| Area | Status |
| --- | --- |
| Native Wayland | GTK 3 buffers the payload before Studio can enforce its size limit. The receive-side size check during transfer applies to X11. |
| macOS GUI verification | The native pasteboard smoke passes on Apple silicon and Intel. A full two-window application run remains open. |

## Copy and paste validation

The existing Catch2 framework registers one CTest target for this feature. Its 41 cases cover the clipboard codec and editable model data (10), filament mapping (11), destination placement (12), and paste history after palette edits (8). The placement cases exercise the production planner and its geometry helpers.

| Check | What it verifies | Result |
| --- | --- | --- |
| Catch2 on Windows Release and Ubuntu WSL 2 | Serialization and rejection of invalid payloads, painted and mixed filament assignments, placement constraints, and independent palette changes across Undo and Redo. | 41 cases and 483 assertions passed on each platform. |
| Windows Release, isolated two-process GUI | Actual Copy and Paste in two installed Studio processes on a private window station. The destination starts empty and writes its recovery project after paste. | Passed twice. Each pasted object’s 868 triangles matched the source to 0.0001 mm after translation. |
| Ubuntu WSL 2, X11 two-process GUI | Single-object transfer, partial selections, linked objects across plates, empty plates, Undo and Redo, and Clone preserving the last explicit Copy. | Six scenarios passed. Windows and WSL manual testing also passed. |
| GitHub Actions, Ubuntu 22.04 x64 | The existing build workflow builds the clipboard test target and runs it with CTest. The job fails if CTest finds no matching test. | `e974fac91` passed 41 cases and 483 assertions. [PR build and test job](https://github.com/MCLifeLeader/BambuStudio/actions/runs/48442799519/job/148798868519) |
| GitHub Actions, macOS 15 Apple silicon and Intel | A dedicated smoke test compiles the production AppKit adapter. It checks exact binary transfer after the writer exits and confirms that copying text clears the object format. | Both jobs passed on the integrated `.65` commit `d12b31c8c`. [PR smoke run](https://github.com/MCLifeLeader/BambuStudio/actions/runs/48476599192) |

This PR includes the build repairs from our recovery branch in `d12b31c8c`. They address runner and dependency failures encountered while building the clipboard-enabled app.

- Windows uses the installed Visual Studio toolchains and CMake archive extraction for DeviceWeb’s Node runtime. The ARM64 lane uses a checksum-pinned FFmpeg archive and fixes OpenMeshCraft’s Windows SDK header scope.
- Dependency setup fixes Boost.Locale’s CMake source grouping, skips the OpenCV Python configuration the app does not need, and adds a checksum-verified TIFF mirror.
- macOS uses a pinned CMake release and restores `zstd` with the system `curl` after building dependencies.

The combined workflow runs on the `.65` commit `d12b31c8c`. The `.66` change on the branch updates only the version string and was skipped by CI. Upstream PR #13499 tracks several of the same runner failures. [Integrated `.65` build matrix](https://github.com/MCLifeLeader/BambuStudio/actions/runs/48476599343) · [Upstream CI repair #13499](https://github.com/bambulab/BambuStudio/pull/13499)

To run the regression suite locally, configure with `-DSLIC3R_BUILD_TESTS=ON`, build `object_clipboard_tests`, and run `ctest --test-dir <build-dir> -R '^object_clipboard_tests$' --no-tests=error --output-on-failure`.

### Clipboard review follow-up

Implemented in `18dd77619` with regression corrections in `2af5e743d`.

- **Undo after AMS Direct Override or Merge with.** Surviving physical slots keep their identities during Direct Override. Restored assignments and paint follow a merged slot’s chosen target, while nozzle and volume settings stay attached to the surviving slot.
- **By-layer prime tower.** Paste checks the projected tower footprint against the same machine and clumping exclusions as slicing before accepting the placement.
- **X11 clipboard receipt.** Paste revalidates the project, destination plate, and editor state after clipboard retrieval. Switching plates, rebuilding the destination, or leaving Prepare during a transfer cancels the paste.
- **Findings closed after review.** The normal H2C project-load path normalizes the legacy mapping mode before Paste. Local-only Copy and Cut retain the documented system clipboard behavior.

The first post-push review found two regressions. Undo could restore feature overrides that a filament merge had cleared, and a fixed prime tower could retry placement even though moving objects could not clear its exclusion. The follow-up preserves the cleared overrides and stops futile retries. An independent review of `2af5e743d` confirmed both corrections and found no further regression in the reviewed paths.

On the isolated WSL `.65` build, 45 clipboard cases passed with 550 assertions and all four delayed X11 GUI scenarios passed. The filament-group suite passed both cases. The existing `support_material_on_wipe_tower_tests` suite had **6 passes and 2 failures** on both the pre-fix baseline and the final code. The default-config cube case threw “Objects could not fit on the bed.” The mixed-filament case expected a wipe tower, but `print.has_wipe_tower()` returned `false`. Both disposable WSL builds linked the same existing `test_gui` library to resolve missing symbols. That adjustment stayed out of the PR. Both failures reproduced before the fixes, so they are recorded as existing issues and no changes were made for them.

| Existing wipe-tower suite | Before clipboard fixes | After clipboard fixes (`2af5e743d`) |
| --- | --- | --- |
| Overall | 6 passed, 2 failed | 6 passed, 2 failed |
| One 20 mm cube, default print configuration | Setup threw “Objects could not fit on the bed.” | Same setup exception |
| Wipe tower for a mixed filament | `print.has_wipe_tower()` returned `false`. The test expected `true`. | Same assertion failure |
