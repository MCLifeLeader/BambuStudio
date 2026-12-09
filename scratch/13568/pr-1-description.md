## Why

Bambu Studio could copy an editable object within one running instance. Working across two open projects meant saving or exporting the selection and importing it into the second project. That interrupted iteration and still left users to reconcile filament assignments and plate layout.

This PR lets users copy complete, editable objects between Studio instances. A selection can land on the active destination plate or bring over its selected plates. The destination keeps its own printer and process settings. [Upstream request #13568](https://github.com/bambulab/BambuStudio/issues/13568)

## What changes

| Area | Change | Why it matters |
| --- | --- | --- |
| Copy and paste | Studio exposes editable selections through its native object clipboard format on Windows, macOS, and Linux. Existing local object paste, text editing, and local-only selection types remain available. | Users can transfer objects directly between projects without an export and import. |
| Editable model data | Paste preserves multipart geometry, modifiers, painting, linked instances, placement, and applicable overrides. The object-only payload validates data before insertion. | The destination can continue editing the selection, and invalid data does not leave a partial import. |
| Plates and placement | Plate sets preserve order, names, membership, exact plate-relative placement, and explicitly selected empty plates. A single-plate selection can shift together to make room. Validation accounts for bed limits, rotated objects, assigned nozzle reach, sequential clearance, and the required prime tower. | Objects keep their intended layout and paste respects the destination’s actual printing constraints. |
| Filaments | Paste reuses compatible destination slots or creates needed slots and project presets. It preserves painted assignments, support flags, color ramps, and mixed recipes, and checks for a common installed nozzle diameter for mixed components. | A selection stays usable when the destination has a different palette, slot order, or nozzle configuration. |
| Undo and redo | Paste records its changes as one action, including added objects, plates, and palette changes. | Users can undo the paste without manually restoring each affected part of the project. |
| Linux clipboard | The X11 receive path limits announced and accumulated transfer size and has a transfer deadline. | Oversized or stalled data can be rejected during transfer. |

The PR also integrates the upstream Studio v02.09.02.65 release baseline.

## Changes from the engineering review

| Issue | Fix |
| --- | --- |
| Undo could discard a separately added filament or bring back a separately deleted one. | Paste history tracks slot identity through palette edits. It removes and restores the slots it owns and remaps assignments, purge data, and layer tool changes to the current layout. |
| Adding a filament during paste could replace inherited nozzle assignments on unrelated plates. | Palette growth preserves inherited mappings, including explicitly empty mappings. |
| A plate-set paste could consume a customized empty plate. | The active plate is reused only when its settings match a fresh plate and the incoming layout fits. |
| Clone could replace the originating window’s last explicit Copy. | Clone uses its own temporary selection buffer. The last explicit copy remains available in both windows. |
| A spiral-vase plate could reject an unprintable reference object for settings it would never slice. | Preflight and preview use the same printability rule. Every transferred instance still has to fit physically. |

The sidebar and clipboard now share the slot permutation used when inserting physical filaments before mixed filaments. Placement regression tests call the same planner used by Paste.

## Known limitations

| Area | Status |
| --- | --- |
| Native Wayland | GTK 3 buffers the payload before Studio can enforce its size limit. The receive-side size check during transfer applies to X11. |
| Windows GUI verification | An earlier isolated two-process smoke harness was blocked by private window-station creation. The latest Windows run verifies the Release install, startup, and automated clipboard suite. A live two-window Windows run remains open. |
| macOS GUI verification | A previous adapter-only check passed on Apple silicon and Intel. A full two-window application run remains open. |

## Verification

| Environment | Result |
| --- | --- |
| Windows x64 Release | Built and installed the app. The installed executable passed its startup check. The clipboard suite passed **38 cases and 442 assertions**. |
| Ubuntu WSL 2, X11 | Built and installed the app. The installed executable passed its startup check. The clipboard suite passed **38 cases and 442 assertions**. Five two-window GUI scenarios passed, covering a single object, partial selection after panning, linked objects across plates, empty plates, and undo/redo. |
| Ubuntu WSL 2, Clone regression | Copied one object, cloned a different object, then pasted the original copy in both windows. Saved project contents confirmed that Clone did not replace the explicit copy. |

The clipboard suite includes regressions for independent palette additions and deletions, inherited nozzle mappings, customized empty plates, and disabled spiral-vase references. This run targeted the clipboard suite and the workflows above.
