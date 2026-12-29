---
name: write-nap-python-component
description: |
  Write or fix a python script for a nap::PythonClassComponent or nap::PythonScriptComponent (nappython module) and wire it into the app structure. Triggers on "write a python component", "fix this python script", "PythonClassComponent", "python component script", "access a service from python", "Core.getService".
---

# Write nap python component

Python (CPython 3.11, embedded with pybind11 in the `nappython` module) is nap's scripting language. This skill covers the contract the host imposes on a component script and how it is wired into the app structure. For GUI scripts see write-nap-python-widget; for the legacy chai equivalents see write-chaiscript.

## When to use

- Writing a new `.py` script for a `nap::PythonClassComponent` or `nap::PythonScriptComponent`.
- Fixing a python script that fails to load or throws at runtime.
- Wiring python scripts into `app.json` and the data json.

## When NOT to use

- Scripts backing a `nap::gui::PythonScriptGui` or `nap::gui::PythonScriptWidget` → use write-nap-python-widget.
- Editing the C++ that binds classes into python (the `PY_*` macros in `nappython/src/PythonRegister.h` and the `*Defines.cpp` files). Only consult those files to learn which names are callable from a script.

## Script environment

- `import nap` at the top of every script. `PythonService` registers all `PY_*` bindings into the shared `nap` module.
- Each `nap::PythonScript` resource evaluates its file into a namespace of its own: scripts are isolated from each other, and from `PythonService::exec()`, which runs in the interpreter's main namespace.
- There is no `napDeltaTime` global: `update()` receives the delta time as its argument.
- `print()` goes to the app log.

## PythonClassComponent contract

JSON fields: `"Script"` (link to a `nap::PythonScript` resource), `"ClassName"`, `"Resources"` (list of resource links), `"Components"` (list of component links).

- The class must define both `init(self)` and `update(self, deltaTime)`. Missing either fails app init.
- The instance is created by C++ evaluating `"<ClassName>()"` in the script's namespace, into a global named after the component's `mID` with its namespace stripped. On a hot reload, when the old instance still holds the name, a numeric postfix is added (`_1`, `_2`, ...); the old instance releases its name in onDestroy, so names recycle.
- Linked Resources and Components are injected as attributes named by their stripped `mID` (`self.CounterParameter`), AFTER the constructor has run. Connect signals in `init()`, never in `__init__`.
- The `nap::Core` is injected as `self.Core`, alongside the resources (before `init()`): reach services through `self.Core.getService(...)` (see Core and services below).
- `init()` is called once after injection; `update(deltaTime)` every frame.
- Errors: an `init()` failure fails app init. An exception in `update()` is logged once (`Error on <name>.update(): ...`) and the component stops updating (error flag).

Minimal working component (from `modules/nappython/demo/pythontest`):

```python
import nap


# Class instantiated by a PythonClassComponent. Linked resources arrive as attributes on the
# instance: CounterParameter is injected by the component before init() is called.
class Counter:

    def init(self):
        self.count = 0.0
        self.nextPrint = 0.0
        print("Counter init")

    def update(self, deltaTime):
        self.count += deltaTime
        if self.count >= self.nextPrint:
            self.nextPrint += 0.5
            print("Counter update:", round(self.count, 2), "param:", self.CounterParameter.value)
```

## PythonScriptComponent contract

JSON fields: `"ScriptPath"` (path to the .py file), `"Resources"`, `"Components"`.

- The script defines module-level `init()` and `update(deltaTime)` functions; missing either fails app init.
- Linked resources/components are injected as plain globals in the script's namespace (no `self.`).
- The `nap::Core` is injected as the global `Core` in the script's namespace (see Core and services below).
- Same error behaviour as the class component.

## What is available from `nap`

### Core types and math

- `nap.Vec2(x, y)`, `nap.Vec3(x, y, z)` with `.x`, `.y`, `.z`; `nap.Pi`
- `nap.FloatFCurve` with `.evaluate(t)`

### Parameters

- `ParameterBool`, `ParameterFloat`, `ParameterInt`: `.value` is a plain read/write attribute; `setValue(v)` sets the value AND emits `valueChanged`; `valueChanged` is a read-only signal.
- `ParameterDropDown`: `mSelectedIndex`, `mItems`, `setSelectedIndex(i)`, `indexChanged` signal.
- Writing `.value` directly does NOT emit the signal. UI-driven writes that others listen to must call `setValue()`.

### Slots and signals

- `FloatSlot`/`FloatSignal`, `BoolSlot`/`BoolSignal`, `IntSlot`/`IntSignal`. A signal's `connect()` accepts a python callable directly, or a slot when errors inside the callable must be logged instead of escaping the dispatch.

### Core and services

- Both component types inject the `nap::Core`: as `self.Core` (class component) or as the `Core` global (script component). The reference is non-owning: the core outlives every component.
- `Core.getService(name)` looks a service up by its RTTI type name — `"nap::HostInfoService"` — not by an instance `mID`, with an exact type match. It returns `None` when the service is not registered with the core (services are registered by their module, e.g. via `NAP_SERVICE_MODULE` in `vst/src/napvst.cpp`).
- pybind11 casts the returned pointer to the most-derived type that is bound with the `PY_*` macros, so every bound method and property of the service is callable. A service whose concrete type is not bound exposes nothing to the script.
- Bind a service type in the module that owns it. nappython's core bindings (`PythonCoreDefines.cpp`) register the `nap::Service` base and `nap::Core::getService` at priority 0; modules run at the default priority 1000, after them, as pybind11 requires:

```cpp
PY_BEGIN_CLASS("HostInfoService", nap::HostInfoService, nap::Service)
	PY_MEMBER("getTransportInfo", nap::HostInfoService::getTransportInfo)
PY_END_CLASS
```

(`vst/src/hostinfoservice.cpp` is a worked example, bindings and service in one file.)

Python usage — look the service up once in `init()`, never per frame:

```python
class TransportReader:

    def init(self):
        self.hostInfo = self.Core.getService("nap::HostInfoService")

    def update(self, deltaTime):
        if self.hostInfo is not None:
            transport = self.hostInfo.getTransportInfo()
            if transport.playing:
                print("tempo:", transport.tempo)
```

In a `PythonScriptComponent` script the same call uses the injected global: `Core.getService("nap::HostInfoService")`.

### Exposing new C++

- The `PY_BEGIN_CLASS` / `PY_BEGIN_BASE_CLASS` / `PY_PROPERTY` / `PY_READONLY_PROPERTY` / `PY_MEMBER` / `PY_OVERLOAD` / `PY_CONSTRUCTOR` / `PY_SLOT` / `PY_SIGNAL` / `PY_BEGIN_ENUM` / `PY_CONST` macro family in `PythonRegister.h`, collected by `PythonService` at startup. `PY_REGISTRATION_PRIORITY` orders registrations: base classes must be registered before the types deriving from them (nappython's core bindings use priority 0, modules the default 1000).

## Signals pattern

```python
import nap


class MyComponent:

    def __init__(self):
        # Build the slot here: it must outlive the connect call below
        self.valueSlot = nap.FloatSlot(self.valueChanged)

    def init(self):
        # Connect here: the parameter attribute only exists after injection
        self.SpeedParameter.valueChanged.connect(self.valueSlot)

    def valueChanged(self, value):
        print("value:", value)

    def update(self, deltaTime):
        pass
```

Errors raised inside a slot callable are caught and logged (`Error in python slot: ...`); they never propagate into the emitting signal.

## App structure wiring

`app.json` requires the nappython module:

```json
{
    "Type": "nap::ProjectInfo",
    "mID": "ProjectInfo",
    "Title": "MyApp",
    "Version": "1.0.0",
    "RequiredModules": ["napapp", "nappython"],
    "Data": "data/objects.json",
    "PathMapping": "cache/path_mapping.json",
    "ServiceConfig": ""
}
```

The data json holds a `nap::PythonScript` resource per script file, entities with the component, and a scene referencing the entities (from the pythontest demo):

```json
{
    "Objects": [
        {
            "Type": "nap::PythonScript",
            "mID": "MyScript",
            "Path": "myscript.py"
        },
        {
            "Type": "nap::Entity",
            "mID": "MyEntity",
            "Components": [
                {
                    "Type": "nap::PythonClassComponent",
                    "mID": "MyComponent",
                    "Script": "MyScript",
                    "ClassName": "MyComponent",
                    "Resources": ["MyParameter"],
                    "Components": []
                }
            ],
            "Children": []
        },
        {
            "Type": "nap::Scene",
            "mID": "Scene",
            "Entities": [
                { "Entity": "MyEntity", "InstanceProperties": [] }
            ]
        }
    ]
}
```

A `PythonScriptComponent` entry looks the same but carries `"ScriptPath": "myscript.py"` instead of `"Script"`/`"ClassName"`. The pythontest demo (`modules/nappython/demo/pythontest`) shows both side by side.

## Pitfalls

1. **Connecting in `__init__`.** The constructor runs at instance creation, before resources are injected, so `self.<ResourceID>` does not exist yet. Build slots in `__init__` (they must outlive `connect`), connect in `init()`.

2. **Writing `.value` to trigger listeners.** `.value` is a plain attribute; assigning it does not emit `valueChanged`. Call `setValue()` when the change must be signalled (dropdown: `setSelectedIndex()`).

3. **Missing `init()` or `update()` fails app init** with `Missing init() on python script class ...`. Both are required, even when empty.

4. **A per-frame exception stops the component silently.** After `Error on <name>.update(): ...` is logged once, the component never updates again. Watch the log after edits; a clean log over several seconds is the acceptance test.

5. **Script isolation.** Each PythonScript resource has its own namespace: module-level names in one script are invisible to another. Share state through resources, components or signals, not through imports.

6. **Hot reload name recycling.** After a failed init the instance global is released; a new instance may live under `<name>_1`. Do not depend on the exact global name in scripts.

7. **`getService` takes the RTTI type name, not an `mID`.** `Core.getService("nap::HostInfoService")` — an instance `mID` or a bare type name like `"HostInfoService"` finds nothing, and so does a service that is not registered with the core: the call returns `None`. A registered service whose type is not bound with the `PY_*` macros comes back as a bare `nap.Service` object without members (pybind11 falls back to the static base type), so its methods raise `AttributeError`. Guard against `None` and cache the lookup in `init()`.

## Style

- Follow PEP 8; the nap python scripts use 4-space indentation and two blank lines between top-level definitions.
- Keep `update()` cheap: look up nothing per frame that can be cached in `init()` (the C++ side already caches the bound `update` method).
