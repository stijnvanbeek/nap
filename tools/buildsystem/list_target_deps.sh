#!/usr/bin/env bash
#
# list_target_deps.sh — list the transitive module dependencies of a NAP app
# or module target: for each dependency it prints the target name, its source
# directory (relative to the NAP root) and the git repository URL it lives in.
#
# Dependencies follow the RequiredModules entries in app.json / module.json,
# recursively. Core targets (napcore, naputility, naprtti) wire their
# dependencies in CMakeLists.txt instead, so those are extracted from there.
#
# Usage:
#   ./list_target_deps.sh <target>
# e.g.:
#   ./list_target_deps.sh helloworld
#   ./list_target_deps.sh napaudioadvanced

# This script can be sourced by other scripts to reuse its functions
# (resolve_target_dir, required_modules_for_dir); it only runs its tree
# listing when executed directly.
NAP_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

VISITED="" # newline-separated list of targets already printed

# Print the RequiredModules entries of an app.json / module.json file,
# defaulting to napcore like nap_app.cmake / nap_module.cmake do.
read_required_modules() {
    python3 -c '
import json, sys
with open(sys.argv[1]) as f:
    data = json.load(f)
modules = data.get("RequiredModules") or []
if not modules:
    modules = ["napcore"]
print("\n".join(modules))
' "$1"
}

# List the direct dependency target names of a source directory.
required_modules_for_dir() {
    local dir="$1"
    if [ -f "$dir/app.json" ]; then
        read_required_modules "$dir/app.json"
        # Apps also link their embedded module target nap<appname>, if present.
        if [ -f "$dir/module/module.json" ]; then
            local appname
            appname="$(basename "$dir")"
            echo "nap$appname"
        fi
    elif [ -f "$dir/module.json" ]; then
        read_required_modules "$dir/module.json"
    else
        # Core-style target: dependencies are linked in CMakeLists.txt.
        grep -h "target_link_libraries" "$dir/CMakeLists.txt" 2>/dev/null \
            | grep -oE "nap[A-Za-z0-9_]+" | sort -u
    fi
}

# Resolve a target name to its source directory. Prints the absolute path,
# returns 1 when the target is not found in the repository.
resolve_target_dir() {
    local target="$1" parent dir base appname
    for parent in apps demos modules system_modules 4dsound_modules; do
        for dir in "$NAP_ROOT/$parent"/*/ "$NAP_ROOT/$parent"/*/module/; do
            [ -d "$dir" ] || continue
            dir="${dir%/}"
            base="${dir##*/}"
            # App or module directory named after the target.
            if [ "$base" = "$target" ] \
                && { [ -f "$dir/app.json" ] || [ -f "$dir/module.json" ]; }; then
                echo "$dir"
                return 0
            fi
            # Module embedded in an app: <app>/module defines target nap<app>.
            if [ "$base" = "module" ] && [ -f "$dir/module.json" ]; then
                appname="$(basename "$(dirname "$dir")")"
                if [ "nap$appname" = "$target" ]; then
                    echo "$dir"
                    return 0
                fi
            fi
        done
    done
    # Core targets defined directly by their CMakeLists.txt project() call.
    local core
    for core in core utility rtti; do
        if grep -q "project($target)" "$NAP_ROOT/$core/CMakeLists.txt" 2>/dev/null; then
            echo "$NAP_ROOT/$core"
            return 0
        fi
    done
    return 1
}

# Print a target and recurse into its dependencies.
list_deps() {
    local target="$1" indent="$2" dir rel url child
    if printf '%s\n' "$VISITED" | grep -qxF "$target"; then
        echo "${indent}${target} (already listed above)"
        return 0
    fi
    VISITED="${VISITED}${target}"$'\n'

    if ! dir="$(resolve_target_dir "$target")"; then
        echo "${indent}${target} (NOT FOUND in repository)"
        return 0
    fi

    rel="${dir#"$NAP_ROOT"/}"
    url="$(git -C "$dir" remote get-url origin 2>/dev/null || echo "(no git remote)")"
    echo "${indent}${target}  ${rel}  ${url}"

    while IFS= read -r child; do
        [ -n "$child" ] && list_deps "$child" "${indent}  "
    done < <(required_modules_for_dir "$dir" | sort -u)
}

if [ "${BASH_SOURCE[0]}" = "$0" ]; then
    set -euo pipefail
    if [ $# -ne 1 ]; then
        echo "usage: $0 <target>" >&2
        exit 1
    fi
    list_deps "$1" ""
fi