---
name: write-nap-python-widget
description: |
  Write or fix a python script for a nap::gui::PythonScriptWidget or nap::gui::PythonScriptGui (nappython module) and wire it into the app structure. Triggers on "write a python widget", "PythonScriptWidget", "python widget script", "implement draw() in the python widget".
---

# Write nap python widget

Python (CPython 3.11, embedded with pybind11 in the `nappython` module) also drives nap's GUI: a `nap::gui::PythonScriptWidget` or `nap::gui::PythonScriptGui` instantiates a class from a `nap::PythonScript` resource and calls its `draw()` every frame. This skill covers the script contract and how the widget is wired into the app structure. For component scripts see write-nap-python-component.

## When to use

- Writing a new `.py` script for a `nap::gui::PythonScriptWidget` or `nap::gui::PythonScriptGui`.
- Fixing a widget script that fails to load or throws at runtime.
- Placing a python widget in a GuiWindow / Panel / layout in the data json.

## When NOT to use

- Component scripts on entities → use write-nap-python-component.
- Editing the C++ bindings (`nappython/src/PythonRegister.h`, `PythonImGuiDefines.cpp`). Only consult them to learn which names are callable from a script.

## The two GUI script types

- `nap::gui::PythonScriptGui`: derives from `gui::Gui` and fills the whole gui window. JSON fields: `"Script"`, `"ClassName"`, `"Resources"`.
- `nap::gui::PythonScriptWidget`: derives from `gui::Widget` (napwidget), which adds the `Position` and `Size` properties (glm::vec2). JSON fields: `"Script"`, `"ClassName"`, `"Resources"`, `"Parameter"` (a `SkewedParameter` link).

Both instantiate a class from the linked PythonScript and call `draw()` every frame; only the injected attributes and the instance naming differ.

## Script contract

- The class must define both `init(self)` and `draw(self)`. Missing either fails app init.
- The instance is created by C++ evaluating `"<ClassName>()"` in the script's namespace:
  - `PythonScriptGui`: into a global named after the Gui resource's `mID` with its namespace stripped.
  - `PythonScriptWidget`: into a global named `<stripped mID>_instance`. On a hot reload a numeric postfix avoids a name clash (`_1`, `_2`, ...); names recycle when the old instance releases its.
- Attributes are injected before `init()` is called:
  - linked Resources as attributes named by their stripped `mID` (`self.SpeedParameter`);
  - Widget only: `Position` and `Size` as Vec2 copies, refreshed by C++ every frame before `draw()`; `Parameter` as the `SkewedParameter` link; and the linked resources again as an ordered list under `Resources` (the by-name injection loses link order);
  - `scale`: a float global with the UI scale, set before `init()` and updated whenever it changes.
- A linked resource whose stripped name matches `Position`, `Size`, `Parameter` or `Resources` is rejected in `init()` on the widget.
- Errors: an `init()` failure fails app init. An exception in `draw()` is logged once (`Error on <name>.draw(): ...`) and the widget stops drawing.

## Drawing

- `nap.imgui` submodule: functions without the ImGui_ prefix (`Button`, `SliderFloat`, `Begin`, `End`, `GetWindowDrawList`, ...); constants keep the full ImGui_ name (`ImGuiWindowFlags_NoResize`, `ImGuiCol_...`); classes `ImVec2`, `ImVec4`, `ImDrawList`; helpers `IconButton`, `Icon` and `SimpleSlider(label, value, v_min, v_max, format="%.3f", power=1.0)`, which returns a `(changed, value)` tuple like `SliderFloat`.
- A widget draws inside its own region: use `Position`/`Size` with `SetNextWindowPos`/`SetNextWindowSize` and `Begin`/`End` for a window, or `GetWindowDrawList` for custom shapes.
- Multiply drawn sizes by `scale` so the widget follows the UI scale.
- When drawing directly in the parent window with `SetCursorPos` (to sit next to or under the native widgets), add `ImGui.GetWindowPadding()` to `Position`: the native napwidget widgets (Knob, Slider, ComboBox, NumberBox, ...) place themselves at `Position * scale + WindowPadding`, so a script that omits the padding is drawn offset by one padding unit relative to them. The binding exposes `GetWindowPadding()`.

Minimal working widget:

```python
import nap


# Class instantiated by a PythonScriptWidget. Position, Size, Parameter and the linked
# resources are injected as attributes before init() is called.
class MyWidget:

    def init(self):
        self.value = 0.5

    def draw(self):
        nap.imgui.SetNextWindowPos(nap.imgui.ImVec2(self.Position.x, self.Position.y))
        nap.imgui.SetNextWindowSize(nap.imgui.ImVec2(self.Size.x, self.Size.y))
        nap.imgui.Begin("MyWidget", None, nap.imgui.ImGuiWindowFlags_NoResize)
        changed, self.value = nap.imgui.SimpleSlider("value", self.value, 0.0, 1.0)
        if changed and hasattr(self, "Parameter"):
            self.Parameter.setValue(self.value)
        nap.imgui.End()
```

`hasattr(self, "Parameter")` guards the case where the widget's `Parameter` property is not linked: the attribute is only injected when it is.

## App structure wiring

`app.json` requires the gui modules:

```json
{
    "Type": "nap::ProjectInfo",
    "mID": "ProjectInfo",
    "Title": "MyApp",
    "Version": "1.0.0",
    "RequiredModules": ["napapp", "napgui", "napwidget", "nappython"],
    "Data": "data/objects.json",
    "PathMapping": "cache/path_mapping.json",
    "ServiceConfig": ""
}
```

The data json holds the PythonScript resource and the widget inside a GuiWindow. Gui resources nest through their `Content` property: a GuiWindow contains a Panel, a Panel contains a layout, a layout's `Content` is a list of Gui resources, embedded or referenced through a `nap::gui::GuiLink` whose `'Link'` property points at a non-embedded top-level widget resource:

```json
{
    "Objects": [
        {
            "Type": "nap::PythonScript",
            "mID": "MyWidgetScript",
            "Path": "mywidget.py"
        },
        {
            "Type": "nap::ParameterFloat",
            "mID": "SpeedParameter"
        },
        {
            "Type": "nap::gui::GuiWindow",
            "mID": "MainWindow",
            "Title": "MyApp",
            "Size": { "x": -1, "y": -1 },
            "Content": {
                "Type": "nap::gui::Panel",
                "mID": "MainPanel",
                "Content": {
                    "Type": "nap::gui::HorizontalLayout",
                    "mID": "MainLayout",
                    "Content": [
                        {
                            "Type": "nap::gui::PythonScriptWidget",
                            "mID": "MyWidget",
                            "Script": "MyWidgetScript",
                            "ClassName": "MyWidget",
                            "Resources": ["SpeedParameter"],
                            "Parameter": "SpeedParameter"
                        }
                    ]
                }
            }
        }
    ]
}
```

A `nap::gui::PythonScriptGui` is placed the same way but has no `Parameter` property and fills the whole window instead of using `Position`/`Size`.

## Pitfalls

1. **Position and Size are read-only copies.** C++ refreshes them from the Widget's properties every frame before `draw()`; assigning to them in the script has no effect. The widget's placement is changed in the json (or by the layout), not in the script.

2. **Do not name a linked resource `Position`, `Size`, `Parameter` or `Resources`.** Those names are reserved for the injected attributes; the widget's `init()` rejects the clash and app init fails.

3. **Writing `.value` does not emit the signal.** Call `setValue()` on the parameter (dropdown: `setSelectedIndex()`); the plain `.value` attribute write is silent.

4. **Missing `init()` or `draw()` fails app init** with `Missing init() on python script class ...`. Both are required, even when empty.

5. **A per-frame exception stops the widget silently.** After `Error on <name>.draw(): ...` is logged once, the widget never draws again. Watch the log after edits; a clean log over several seconds is the acceptance test.

6. **Connect slots in `init()`, not `__init__`.** The constructor runs before the resources are injected; build the slot in `__init__` (it must outlive `connect`), connect in `init()`.

## Style

- Follow PEP 8; the nap python scripts use 4-space indentation and two blank lines between top-level definitions.
- Keep `draw()` cheap: cache lookups in `init()` (the C++ side already caches the bound `draw` method) and multiply sizes by `scale`.
