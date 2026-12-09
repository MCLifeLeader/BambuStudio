# Copy build plate objects between Studio windows

Design and implementation plan for Windows, macOS and Linux, based on upstream master at `2273faba1`.

Upstream feature request: [bambulab/BambuStudio#13568](https://github.com/bambulab/BambuStudio/issues/13568). Drag and drop, whole-plate transfer, plate settings and paste into a new plate are possible follow-ups.

## User workflow and scope

With **Keep only one Bambu Studio instance** disabled, open two Studio processes. In Prepare, select one or more whole objects or complete instances and press **Ctrl+C** (**Command+C** on macOS). In the other process, activate a plate and press **Ctrl+V** (**Command+V** on macOS). The objects should arrive selected and editable in the open project. One Undo removes the entire paste. A subsequent edit in the source process must not affect the copy. Clipboard persistence after source exit is covered under platform acceptance. Both processes must implement the same clipboard format.

The first release targets Windows, macOS and Linux and covers explicit Copy and Paste of complete selections from the canvas and object tree. A whole multipart object includes its parts, modifiers, and painted facets. Individual volume copies, settings, layer selections, Cut, and assembly-view transfers keep their existing scope. Text controls retain native text editing.

## Design

**Transfer a snapshot.** Capture a detached model containing only the selected objects, volumes and instances. Preserve names, mesh and volume types, object and volume overrides, instance transforms, layer ranges and profiles, supported painted facets, and relative instance positions. Use existing local Copy as the fidelity baseline and check each field across capture, serialization and insertion. Capture color and material identifiers for used source slots alongside the selection. Match equivalent destination slots before insertion, including when slot numbers differ. If a match is missing or ambiguous, let the user choose a destination mapping or cancel before insertion. Apply the mapping to part and painted-facet assignments. The destination owns its printer, filament presets, plate settings and project identity.

**Encode with Studio's 3MF implementation.** Add a small codec that accepts a detached model and produces bytes, and decodes bytes into a new detached model. Use the existing path-based APIs with a unique temporary file per operation and scoped cleanup on success and failure. Validate a minimal object-only save/load configuration before committing to this codec. Exclude G-code, thumbnails, full source paths, project presets and unrelated objects. Avoid invoking the project Open/Save workflow. If an editable field cannot survive the round trip, document the field and fix its representation before shipping.

**Publish to the system clipboard.** Serialize the selection before acquiring the clipboard. Windows transfers an owned memory allocation, macOS writes data to the general pasteboard, and GTK serves a custom MIME type on the CLIPBOARD selection. Each adapter carries the same versioned archive. On Linux, request persistence when the desktop supports it.

**Codec details for the first implementation.** Start with a non-null, empty scratch config. The exporter dereferences the config when writing slice information. Evaluate `Zip64 | Silence | SkipAuxiliary` with empty plate and preset collections, and read with `LoadModel` and local output containers. Clean up the writer's sibling `.tmp` file as well as the archive. Confirm that editable text and emboss resources survive. The Bambu exporter currently omits SLA support points and drain holes. For v1, keep objects carrying either field on the local copy path and tell the user why cross-window copy is unavailable for that selection.

**Choose the paste source once.** Route Edit menu, shortcuts, toolbar and object tree through the same decision for Prepare. An available Studio format from a newer copy wins over stale local objects, settings or layers. For explicitly local operations such as copying a volume or layer, record the platform clipboard change counter at that operation and allow local paste while that sequence remains current. Internal clone/duplicate operations must never acquire paste priority or publish data. After another application replaces clipboard contents, an object Paste must not resurrect an older selection. Use the same resolver for command enablement and execution, and recheck on execution. Opening a menu should only probe format availability, never unpack an archive.

**Insert in one operation.** Decode and validate before taking an undo snapshot or changing the destination. Require supported version, usable geometry, valid volume and instance references, and compatible target mode/printer. Bound compressed and expanded sizes, entry counts and geometry allocations before expensive work. Use scoped local storage and reject unsafe archive paths. Present a short actionable error on a busy clipboard, unsupported data, invalid archive, or size limit. A failed paste leaves the project and undo stack intact. Use the existing successful paste insertion and UI update path, with fresh object/volume/instance identities and assembly part GUIDs for each paste.

**Integration boundary.** Edit commands and the canvas and object-tree shortcuts converge on the plater. Implement source selection there. Keep a local-only user copy distinct from the working buffer used by Clone, which currently overwrites the selection clipboard. Evaluate SLA and destination compatibility against the chosen payload. A newly opened target window must be able to enable Paste using the registered format alone, with content-dependent checks deferred to execution.

**Grouping and placement.** Carry relationships among selected members using payload-local identifiers and rebuild them with fresh destination identities. During capture, convert source coordinates to plate-local coordinates. During insertion, try the original layout on the active plate, checking the entire group against the printable area, exclusions and existing objects. If occupied, find a valid common XY translation. If no placement fits, report that the group cannot fit and leave the plate intact.

## Implementation sequence

| Step | Change | Completion check |
| --- | --- | --- |
| 1. Establish the baseline | Trace Copy, Paste, Cut and Clone through `MainFrame`, `Plater`, `ObjectList` and `Selection`. Record local Copy/Paste results for a painted multipart object with a modifier, settings override and two transformed instances. | The fixtures identify what capture preserves, what paste changes, and which commands bypass the plater. |
| 2. Prove object-only 3MF fidelity | Exercise `store_bbs_3mf(StoreParams&)` and `load_bbs_3mf` on those detached fixtures with isolated config and scratch storage. Inspect the archive entries and compare the decoded model field by field. Include grouping and the used filament descriptors in the round trip. Choose flags and document codec limits from the results. | Decoded objects are editable, the archive is self-contained, and unrelated source project data is absent. |
| 3. Separate capture and insertion | Refactor the instance-mode portion of `Selection::copy_to_clipboard` into a reusable selection capture. Let object insertion consume a supplied detached model. Rebuild group relationships, resolve filament mappings and preflight the group placement before insertion. Preserve local volume handling. In `paste_objects_from_clipboard`, apply a shared XY translation to original instance offsets. Today the loop assigns every instance of an object the same displacement. | Multiple instances keep their relative spacing, Z, scale and rotation. Repeat paste yields independent objects and valid IDs. |
| 4. Implement the native transports | Add named-format probe, publish and read operations, version/size handling and scoped resource cleanup. Include new sources in the GUI build. Build each adapter on its target platform. | A second process receives identical bytes; verify retention on owner exit per platform. A locked clipboard produces a recoverable error. |
| 5. Wire explicit Copy and Paste | Publish only for qualifying Copy. Implement paste priority, empty-plate enablement, destination checks and localized errors in command dispatch. Read/decode once, then insert under one undo snapshot. Make preflight or rollback cover the whole selection. | Keyboard, menu and toolbar agree. Failed paste leaves no partial objects or empty undo step. Clone leaves the system clipboard untouched. |
| 6. Verify end to end | Exercise the matrix below with two actual processes on each available platform. Record build revision, fixture and outcome. | All required cases pass or a specific scope change is agreed with the architect. |

## Acceptance matrix

| Exercise | Expected outcome |
| --- | --- |
| Copy in A, close A, paste in B onto an empty plate and then an occupied plate | Both pastes succeed. The active destination plate receives editable objects, preserving existing content. |
| Copy multiple objects, selected instances of one object, and a painted multipart object with a modifier | Only the selection transfers. Part types, transforms, annotations and overrides match the verified fixture. XY placement may change as a group. |
| Copy a group between differently numbered plates with an obstruction at the original location, then retry on a full plate | The group moves together to a valid location. A full plate rejects the paste without changing the project. |
| Reorder matching material/color slots in B, then repeat with a missing material | Parts and painted regions retain their assignments across reordered slots. A missing match prompts for a mapping and Cancel leaves the plate intact. |
| Paste twice, edit one copy, undo and redo | Copies have independent identities. Each paste creates one undo step and redo restores it. |
| Use a different printer or fewer filament slots in B | Existing compatibility rules apply. Filament references are valid and destination presets stay intact. |
| Alternate object copies in A and B, local settings/volume copies, Duplicate, and text copy in another app | The latest applicable explicit copy wins. Text fields paste text. Duplicate never overwrites the system clipboard. |
| Supply truncated, oversized or unsupported data, or lock the clipboard | The operation gives a recoverable result. Paste failure leaves destination objects, selection and undo history intact. |
| Regression check existing local commands on each desktop platform | Local Copy, Cut, Paste, settings, layer operations and Clone continue to work in their supported contexts. |

## Effort

Allow **3–5 engineering days** for an initial Windows implementation and verification if the existing codec passes step 2. Re-estimate after the fidelity check if paint, modifier metadata or transforms need 3MF changes. Measure copy time, paste time and peak memory on a representative large plate before selecting the release payload limits.

## Platform acceptance

Use two Studio processes per platform. On macOS use Command+C and Command+V and the general pasteboard. On Windows use the registered clipboard format. On Linux use the GTK system CLIPBOARD selection under both X11 and Wayland. A running source process can serve the data directly. After source exit, Linux persistence depends on the session keeping custom MIME data. Verify both cases and record the compositor or clipboard manager used. Cover text-field focus, menu enablement after another app copies, and the same model-fidelity checks on each platform.

The estimate above was for Windows only. Native macOS and Linux validation are additional work.

## Source entry points

- [Plater command dispatch and paste eligibility](../../src/slic3r/GUI/Plater.cpp)
- [Selection capture, duplicate and object insertion](../../src/slic3r/GUI/Selection.cpp)
- [Object tree settings and layer clipboard](../../src/slic3r/GUI/GUI_ObjectList.cpp)
- [Menu command bindings](../../src/slic3r/GUI/MainFrame.cpp)
- [3MF store and load interface](../../src/libslic3r/Format/bbs_3mf.hpp)
