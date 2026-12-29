# NAP project instructions

NAP is a data-driven, real-time control & visualization framework in C++.
This fork uses a cmake-only buildsystem and supports macOS, Windows and Linux.

## Rules

- Only make changes when the user asks specifically, never when being asked a question or told to assess.
- Don't perform superfluous (double) checks. For example, in `init()` methods don't check if required properties or `ComponentInstancePtr`s are not `nullptr`, or if numeric parameters are within their Min and Max range; the framework already validates these.

## Repository layout

- `core/` — engine source (plus `core/test`)
- `rtti/`, `utility/` — supporting libraries
- `system_modules/` — modules shipped with the framework (naprender, napaudio, napsequence, ...)
- `modules/` — user modules (napgui, napwidget, nappython, napedit, ...)
- `apps/` — user applications; each app has an `app.json` and a `module/` directory
- `demos/` — demo apps, one directory per demo (helloworld, sequencer, ...)
- `tools/buildsystem/` — build scripts, templates (`template_app`), and environment checks
- `styleguide/styleguide.md` — C++ styleguide; follow it for all C++ changes
- `tools/agentskills/` — task workflows for this repo, registered as OpenCode skills

Newly cloned or created apps/modules under `apps/`, `modules/`, and `demos/` are auto-detected
by the cmake scripts and added as targets.

## Building

Always build in Debug mode. Use a dedicated debug build directory (e.g. `cmake-build-debug`):

```sh
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug   # configure (or ./generate_solution.sh: Xcode on macOS, make on Linux, VS 2022 on Windows)
cmake --build cmake-build-debug --target <target>
```

- Targets are named after the app/demo/module directory (e.g. `helloworld`, `napgui`).
- The `build-cmake-target` skill describes the canonical build procedure.
- After manual changes to CMake files or app/module JSON, re-run the configure step.

## Apps and modules

- Create an app: `./create_app.sh <name>` (into `apps/`, or a second argument for another directory).
- Create a user module: `./create_module.sh <name>` (into `modules/`).
- Include a module in an app via the `RequiredModules` property in its `app.json` / `module.json`.
- A user module can be added by cloning it into `modules/`, e.g.:
  `git clone https://github.com/stijnvanbeek/napaudioadvanced modules`

## Data-driven design

NAP applications are defined by JSON resource files (apps, entities, components), which are
validated on initialization and hot-loaded into a running application. Prefer adding or editing JSON resources and components over hardcoding behavior. The `create-nap-*` and
`add-nap-resource` skills cover the resource/component workflows.
Data directories are always loaded directly from source; the copies in the build output are not used, so data changes need no rebuild.

## Verification

- Test changes to files a running app loads with the `test-nap-change` skill (run the app,
  watch its log, iterate until clean).
- Package an app bundle with the `test-nap-package` skill (`./package_app.sh <target>`;
  `-t` also runs tests).
- Do not declare a change done without building it; run the app when the change affects runtime behavior. Watch the log for errors.
