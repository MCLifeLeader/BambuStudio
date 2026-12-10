# Cross-window object copy and paste

This handoff records the feature at the reviewed PR revision. The five findings were addressed in follow-up commit `46e5f3eea`. See the [replacement PR description](pr-1-description.md) for the updated feature and verification summary.

## Why the change was needed

Bambu Studio could copy an object within a running instance, but a second Studio process could not paste that editable object. When users worked across two open projects, moving a selection meant saving or exporting it, then opening or importing it in the destination project. The destination could also have a different set of filament slots and a different bed layout, so a usable paste had to account for both.

This change lets users copy editable objects between Studio processes. They can paste a selection onto the active plate or transfer a selection spanning several plates. Studio carries the selected objects, their layout, and the material assignments needed to use them in the destination project. Same-window copy and paste continues to use Studio’s existing behavior. [Upstream issue #13568](https://github.com/bambulab/BambuStudio/issues/13568) · [PR #1](https://github.com/MCLifeLeader/BambuStudio/pull/1)

## Implemented changes and why

This inventory covers the implemented feature and its follow-up fixes at `5b4028937`. The latest six review findings are marked **Review fix** in their respective sections. PR #1 targets `master` at `2273faba1` and contains 17 commits across 35 files. The clipboard work accounts for 32 changed files when compared with the integrated Studio v02.09.02.65 release at `7aff212e8`.

### Copy, paste, and plate handling

| Change | Implemented behavior | Why it matters |
| --- | --- | --- |
| Cross-process Copy and Paste | Existing Prepare commands can publish and paste complete editable objects and instances through the system clipboard. The selection can contain a subset of linked instances. | Users can transfer a selection directly between open projects and continue editing it. |
| Local command behavior | Same-window paste retains its original priority for that window’s own copy. A newer Studio object payload can take priority, while text or unrelated clipboard contents leave local object paste available. Parts, settings, layers, Cut, and other local-only selection types keep their existing scope. | The system clipboard feature works alongside established shortcuts and editing behavior. |
| Selection and paste eligibility | External paste is available for the appropriate shown 3D view and selection, including an empty target plate, and uses the main undo history. The wipe tower is excluded from copy. Cut-linked objects and objects with SLA support points or drain holes remain local-only. | Studio publishes selections the transfer format can represent and keeps an external paste undoable. |
| Placement of a single-plate selection | Paste starts from source plate-relative coordinates. It searches for one common XY translation if the original position is occupied and gives the imported objects fresh destination identities. | Parts of the selection keep their spacing, orientation, scale, and Z while remaining independent of the source project. |
| Multi-plate selections | A plate-set payload carries plate order, names, selected membership, and exact plate-local positions, including fractional offsets when the destination plate grid reflows. Linked instances on different plates stay linked to one editable object. | Moving a multi-plate selection preserves its arrangement and shared editability. |
| Explicit empty-plate transfer | Select All includes explicitly selected empty plates, including an entirely empty plate set. A partial selection carries only participating plates. Empty plate-only selections do not enable Cut. | Users can reproduce an intended plate layout and leave unrelated plates behind. |
| Destination plate reuse and limits | Paste can reuse an eligible empty active plate for the first incoming plate when the exact layout fits. Otherwise it appends plates in source order. It checks placement and the plate count before insertion. The reuse rule still misses some plate settings. | The transfer respects the plate limit and generally avoids replacing the user’s prepared destination plates. |
| Loaded and unassigned instances | Copy recovers an uncached plate assignment from the visible instance footprint. If a multi-plate selection still has unassigned instances, Studio explains that the user must place them on a plate. Single-plate copy retains the active-plate fallback. | A stale cache does not block valid copies, and unassigned objects do not silently move to another plate. |
| Transaction and refresh | Paste applies the staged palette, geometry, and plate changes as one undoable operation. Failed insertion rolls back added objects and plates. Undo refreshes all affected plates, and insertion updates the object list and assembly state. | One Undo reverses the user’s action and a failed paste leaves the project usable. |

### Editable data and platform clipboard

| Change | Implemented behavior | Why it matters |
| --- | --- | --- |
| Versioned object and plate payloads | Studio packages an isolated selection in an object-only 3MF archive with clipboard metadata. It handles both single-object-selection and plate-set payload versions. Project presets, sliced output, and unrelated objects stay with the source. | The destination can reconstruct the editable selection while retaining its own printer, process, and project identity. |
| Model fidelity | The payload carries multipart objects, modifiers, painting, applicable overrides, transforms, origin, brim ears and their volume associations, layer settings, and editable text and SVG. It preserves disabled object state separately from instance printability. | The receiving project retains the geometry and settings needed for continued editing and slicing. |
| Precision and portable asset names | The codec preserves fractional placement and CAD origins, handles single-volume offset compensation separately from multipart objects, and drops incompatible filename references such as POSIX basenames containing a colon while retaining geometry. It embeds SVG assets and reserves distinct project archive paths across separate pastes. | Repeated transfers keep their shape and position, and imported assets remain portable and independently editable. |
| Payload and editable-layer validation | Studio validates the archive structure, supported entries, paths, size and complexity limits, geometry, transforms, metadata, plate membership, layer ranges, and variable layer profiles. Invalid input leaves detached outputs unchanged. Temporary workspace files are cleaned up. | Damaged or oversized clipboard data cannot partially replace the selection or introduce invalid editable layer settings. Valid repeated Z steps in layer profiles remain supported. |
| Native clipboard transport | Windows uses a registered Win32 clipboard format. macOS uses a custom `NSPasteboard` type. Linux uses a GTK MIME type. Platform change tracking distinguishes a new copy from the local payload. GTK on X11 can use the selection owner’s timestamp when XFixes is unavailable. | Studio can exchange objects through the OS clipboard without claiming ordinary text or treating a subsequent same-format copy as stale. |
| **Review fix** · bounded X11 reads | GTK/X11 checks announced and accumulated size for direct and incremental transfers and bounds stalled reads. | Oversized data can be rejected before GTK buffers the whole transfer, and a stalled source does not block paste indefinitely. |

### Filament mapping and history

| Change | Implemented behavior | Why it matters |
| --- | --- | --- |
| Automatic destination mapping | Paste carries source material, color, and portable preset settings. It reuses compatible slots or creates the needed slots and project presets offline. It remaps implicit and explicit object, part, layer-range, and painted-facet assignments. | The selection keeps its material intent even when slot order differs or the destination lacks a matching filament. |
| Matching for multi-color and custom materials | Compatibility includes ordered color ramps, portable settings such as temperatures, flow and cooling, printer and nozzle options, and per-extruder and per-flow nozzle variants. Legacy scalar preset metadata is supported. Same-color profiles with different settings can remain distinct. | Color alone cannot distinguish gradients, custom materials, or profiles with different printing behavior. |
| Physical and mixed slot ordering | Paste inserts new physical slots before the mixed-slot tail and adds new mixes at the end. It remaps recipes, existing mix dependencies, and references in project and plate settings. Recipes retain component order, ratios, and gradient settings. Capacity overflow is rejected before palette changes are committed. | Existing and pasted objects continue to reference valid filaments as the palette expands. |
| Installed-nozzle and plate configuration | New slots can initialize from mounted nozzles. Preflight preserves inherited plate mappings and initializes new entries from the staged project palette. The live commit has an open gap for explicitly empty mappings. | New material assignments need the destination’s actual equipment and plate configuration during both preflight and final paste. |
| **Review fix** · support-material presets | Preset reuse requires compatible support settings. A newly created preset preserves the source support flag even when an ordinary preset has the same name. | Support material retains its intended role after paste. |
| **Review fix** · compatible mixed filaments | A mix’s component slots are selected with a common installed nozzle diameter. | A transferred mix does not become unusable because its components were mapped across incompatible nozzle diameters. |
| **Review fix** · reversible palette history | With the expected slot layout, undo and redo apply slot changes while preserving later edits to retained slots and unrelated layer-slider changes. History remaps layer tool changes and all extruder purge-matrix planes, retains editable slot data for redo, and removes or restores paste-owned embedded presets as needed. | A normal paste undo can preserve later edits such as a color change to an existing slot. Independent slot additions and deletions still need attention. |

### Fit and slicing checks

| Change | Implemented behavior | Why it matters |
| --- | --- | --- |
| Actual bed and obstacle checks | Preflight uses the destination bed polygon, height limits, excluded zones, existing geometry, and applicable clearance. Imported poses are inserted without automatic Z alignment or rewriting spiral-vase settings. | A paste that looks valid remains faithful to its source pose and respects the actual destination printer and plate. |
| Destination-aware nozzle reach | Placement uses plate overrides, assigned filament regions, installed nozzle mappings, and emitted wall, fill, support, interface, and raft footprints where needed. | Coarse object bounds can wrongly accept unreachable features or reject features that the assigned nozzle can print. |
| Combined-plate slicing conditions | Preflight evaluates spiral-vase region count and By object height and clearance using the combined plate. It checks the resulting plate’s tool ordering where needed. | The same conditions that affect slicing can change when even one object is added to a populated plate. |
| **Review fix** · rotated obstacles and sequential retries | Collision checks use occupied and rotated footprints. For a single-plate selection, a bounded retry can try another common translation when the first position violates sequential rod or gantry clearance. Plate-set transfers keep their exact layout. | Open space beside a rotated object stays usable, and a valid alternate position can be found without breaking the selection layout. |
| **Review fix** · prime-tower projection | Paste previews the tower required by the resulting plate and staged palette, checks its footprint, brim and clearance, and carries through the selected tower position when needed. | A paste cannot claim space needed by a tower that already exists or one the paste would create. |

### Build and regression tests

| Change | Implemented behavior | Why it matters |
| --- | --- | --- |
| Build wiring | CMake selects the appropriate native adapter and registers a dedicated Catch2/CTest clipboard target. Windows stages runtime DLLs beside that test executable for single- and multi-config generators. | The feature and its regression checks build through the normal entry points. |
| Regression coverage | The suite contains 10 codec and model cases, 11 filament-mapping cases, 8 placement cases, and 3 palette-history cases. | The tests exercise the main transfer risks, including cases where a paste appears successful but loses data or cannot slice. |

### Commit history behind the inventory

| Commit | Change represented in this inventory |
| --- | --- |
| `598a0cd02` | Added cross-process object transfer, the editable payload, platform adapters, initial mapping and placement, and the clipboard tests. |
| `b5970b15a` | Preserved local paste priority and added placement preflight, editable geometry fidelity fixes, and GTK owner tracking improvements. |
| `7ef48f993` | Integrated the Studio v02.09.02.65 release baseline. |
| `b694d10fc` | Staged Windows runtime DLLs for the clipboard test target. |
| `5c863aae6` | Added multi-plate and empty-plate transfer with exact placement, plate reuse checks, and transactional undo. |
| `59ee8a19d`, `0e8d39b39` | Identified unassigned instances and recovered valid plate assignments from loaded object positions. |
| `b11977eca` | Fixed gradient matching, printable flags, portable paths, undo refresh, X11 change tracking, and destination slicing validation. |
| `17e58a4b1` | Automated material mapping and slot creation, including mixed recipes and remapping of existing references. |
| `1a3e72d12` | Refined preset compatibility, placement, SVG archive paths, layer-range validation, and palette history. |
| `5b4028937` | Completed the six latest review fixes and refined nozzle variants, per-plate mapping, and layer-profile validation. |

### Studio release changes carried by the PR

| Change | Why it is present |
| --- | --- |
| `4873c2b34` · Windows startup compatibility | The integrated release avoids a startup failure on older Windows versions where a USER32 entry is unavailable. |
| `ed7cbc687` · Print History bridge and test | The integrated release narrows the bridge policy so a valid Print History model-opening command can proceed. |
| `672879c42` · Filament synchronization | The integrated release sizes the filament flow map for synchronized slots to prevent out-of-range indexing. |
| `1f8dc7044`, `7567273cd`, `7aff212e8` · Release versions | These commits carry Studio’s successive v02.09.02.63, v02.09.02.64, and v02.09.02.65 version updates. |

## Known limitations and open verification

| Status | Area | What remains |
| --- | --- | --- |
| Open review finding | Undo after an independent palette change | If a user adds or deletes a filament slot independently after paste, the history fallback can reinstall the entire saved palette. That can discard the separate change and later edits. |
| Open review finding | Inherited nozzle mapping on other plates | A paste that grows the palette can turn an explicitly empty plate map into a local override during commit, changing the effective nozzle assignment on an unrelated plate. |
| Open review finding | Reuse of a customized empty plate | Plate-set paste can rename and reuse an empty plate that has a custom bed setting because the eligibility check overlooks that setting. |
| Open review finding | Local paste after Clone | Clone uses the local copy buffer as working storage. After copying A and cloning B, the originating window can paste B while another window pastes A. |
| Open review finding | Disabled reference objects on a spiral-vase plate | Preflight can reject settings on disabled references that the slicer preview excludes from printing. |
| Known limitation | Native Wayland clipboard | GTK 3 buffers the payload before Studio can check its size. The X11 receive fix is verified, and native Wayland was outside this rerun. |
| Verification blocked | Windows two-process clipboard | The isolated smoke harness stopped at private window-station creation with Windows error 183. An earlier adapter-only check transferred a multi-plate payload after the writer exited. The latest install, startup check, and clipboard suite passed. Live paste between two Windows Studio processes remains unverified in this rerun. |
| Verification open | macOS and wider project coverage | This rerun covered Windows and Ubuntu WSL. The full macOS GUI workflow and real-project coverage for multi-nozzle profiles, By object slicing, and spiral-vase presets remain open. |
| Known test failures | Full Windows CTest | Six targets passed, four failed, and six were unavailable. The failed targets cover wipe-tower support, periodic modifiers, filament grouping, and nozzle inventory. The corrected rerun supplied the installed runtime DLLs on the test process path. |
| Build and test availability | Full Ubuntu WSL CTest | Four targets passed. Six default test targets failed to link, and six other registered targets were excluded from the default build. |

The independent review records the two executed regressions, three source-traced findings, and engineering recommendations. [Adversarial engineering review](cross-window-copy-paste-adversarial-review.md)

## Verification of the clipboard change

| Environment | Verified result |
| --- | --- |
| Windows x64 Release | The app built, installed, and passed its startup check. The clipboard suite passed **32 cases and 322 assertions**. |
| Ubuntu 22.04 under WSL 2, X11 | The app built, installed, and passed its startup check. The clipboard suite passed **32 cases and 322 assertions**. All five two-process GUI checks passed, covering single-object geometry, partial selection, linked instances across plates, empty plates, and undo/redo. GTK transfer checks passed for payload integrity, rejection of an oversized transfer, and timeout of a stalled transfer. |

The clipboard sources and tests in PR revision `5b4028937` match those in local integration revision `6cdd0b82a`, which supplied the verified builds. The PR source branch is `feature/cross-instance-object-clipboard`. The integration build and this handoff are kept in the local `chore/ignore-deps-builds` checkout.

### Follow-up verification on December 9, 2026

The Windows and WSL Release builds used the same 13 source and test files now committed in `46e5f3eea`. CTest ran one clipboard target on each platform. Each run passed **38 Catch cases and 442 assertions**, covering 10 codec and model cases, 11 filament-mapping cases, six palette-history cases, and 11 placement cases. This targeted follow-up run also passed six isolated WSL X11 GUI scenarios. The matching archived source and test hashes were checked before the WSL build.

| Evidence | Result or local location |
| --- | --- |
| Windows Release CTest | `build/vs2026/review-fixes-ctest.log` records 38 cases, 442 assertions, and no failures. The installed binary matched the built binary and exited successfully in help mode. |
| WSL Release CTest | `~/bambu-clipboard-13568/pr-1-1a3e72d/review-fixes.lWPeK2/clipboard-ctest.log` records the same passing totals. The run directory also contains the source manifest and installed app. |
| WSL two-window GUI | The `ui.Rer8mQ/` logs in the WSL run directory cover five passing scenarios. The `clone-ui/` evidence verifies that when one object was copied and another cloned, both windows pasted the original copied object. |

### Merge-readiness follow-up

The follow-up at `1decf0a2f` keeps filament identity rebinding active after undo history branches, remaps mixed-slot assignments during independent palette growth, preserves inherited nozzle maps in both paste preview and background slicing, and excludes disabled destination references from spiral-vase counts. Clipboard tests initialize the resource path at startup so filtered runs can execute independently.

| Verification | Result |
| --- | --- |
| Windows x64 Release | `build/vs2026/branch-rebind-ctest.log` records **41 passed cases and 483 assertions**. The refreshed install matched the built DLL and executable and passed startup. |
| Ubuntu WSL 2 Release | `~/bambu-clipboard-13568/pr-1-1a3e72d/review-fixes.CCkchJ/clipboard-ctest.log` records **41 passed cases and 483 assertions**. All six isolated X11 scenarios passed, including Clone, and the installed app passed startup. |
| Manual testing | Michael Carey reported passing manual tests on both the Windows and WSL builds. |
| CI dependency recovery | The separate `ci/clipboard-build-recovery` branch at `6bfe3a26a` addresses the six setup failures in the PR #1 run. The Windows x64 dependency configure, patched Boost.Locale configure, workflow and shell checks, and download checksum checks passed locally. Hosted verification was queued at publication. [Original CI run](https://github.com/MCLifeLeader/BambuStudio/actions/runs/48384646108) · [Recovery matrix](https://github.com/MCLifeLeader/BambuStudio/actions/runs/48407008035) |
