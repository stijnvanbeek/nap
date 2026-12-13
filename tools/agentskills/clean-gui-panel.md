---
name: clean-gui-panel
description: |
  Clean up the layout of a nap::gui::Panel inside a NAP GUI json (sourcegui.json or similar): make the panel's size fit its window with the same gutters as sibling panels, and re-align/spread the widgets inside it on a neat grid. Triggers on "clean up <panel>", "make <panel> fit the window", "tidy the layout of <panel>".
---

# Clean up a gui::Panel's layout

Tidy one panel in a NAP GUI json (e.g. `sourcegui.json`): fit the panel to its window with the same gutters as its sibling panels, then lay out the widgets inside it on a neat grid.

## Rules that always apply

- **Edit the json directly** (per-widget edits with exact old/new strings). Never regenerate or rewrite the whole file with a script: the person edits this file by hand and a full rewrite clobbers their formatting and concurrent changes. A read-only python script is fine for *inspecting* the layout.
- Leave any sibling `*.tmp` file (e.g. `sourcegui.tmp`) alone: it is written at runtime by the app (preview state), not a source file.
- After editing, copy the json into the built app/plugin bundle (e.g. `cmake-build-debug/VST3/Debug/<app>.vst3/Contents/Resources/data/`) so the change shows up without a rebuild. A data-only change does not trigger the build's POST_BUILD copy.

## Step 1: Find the panel and the conventions

1. Locate the GUI json (search the repo for the panel's mID). The panel is a `nap::gui::Panel` (or `SelectablePanel`) nested inside a `nap::gui::GuiWindow`.
2. Walk the json (read-only script, e.g. a recursive walk over `Objects` collecting dicts with `Panel` in `Type`) and print every panel's mID, Position and Size. From the siblings, derive:
   - the window's size (`GuiWindow` Position/Size),
   - the gutter convention (in the 4dsource sourcegui.json: top/left gutter 2.7, settings panels all sit at the same x/y with height = window height - top gutter - bottom gutter, e.g. 246.2 for a 251-high window),
   - the widget grid used inside clean panels (label column x, box column x positions, box sizes, row pitch).

## Step 2: Plan the new layout

Widget geometry facts (from `modules/napwidget/src/Widgets.cpp`):

- `LabelWidget`: Position is the text's **top-left**; `Centered: true` only centers **horizontally** around Position.x. Text height is the ImGui line height (~13 px unscaled).
- `NumberBoxFloat`/`NumberBoxInt`: Position is top-left, Size is the frame. A label vertically centered on a box row sits at label.y = box.y + 4 (label height 13 vs box 15).
- PythonScriptWidget (e.g. AngleDial): Position top-left, Size the widget size; to center a 22-wide dial on a box column, dial.x = column_center - 11.

Layout plan:

- Panel size: match the sibling convention (same height as the other panels in the same window, same position).
- Keep the existing column grid (label column x, box columns x and their centers) unless it is clearly wrong; alignment fixes beat redesigns.
- Spread the rows evenly: choose a top margin, compute a constant row pitch so the last row's bottom leaves the same margin at the panel bottom. Header (axis) labels go on their own row above the first data row.
- Center header labels (x/y/z etc.) exactly on the column centers, and center unit labels (°, m, ms) just right of their box.

## Step 3: Apply

- One exact-string edit per widget (mID line through its Position/Size block is unique). Only touch Position/Size values that change; never reformat anything else.
- After all edits: validate the json parses (`python3 -c "import json; json.load(open(...))"`) and re-run the read-only layout dump to confirm the result.

## Step 4: Deliver

- Copy the json into the built bundle's data folder.
- Report: panel size change, the row grid (y positions and pitch), and any alignment fixes (dial/label centering).
