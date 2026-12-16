#!/usr/bin/env bash
#
# list_target_repos.sh — derivative of list_target_deps.sh: lists the unique
# git repositories a NAP target and its transitive module dependencies live in.
#
# For each repository it prints one tab-separated line:
#   <absolute repository toplevel>\t<origin remote url, possibly empty>
#
# The target's own repository is included. Repositories inside the NAP
# checkout (system modules, core, 4dsound_modules, ...) all collapse into the
# single NAP repository; separately cloned dependencies (apps/4dsound,
# modules/napgui, ...) are listed individually.
#
# Usage:
#   ./list_target_repos.sh <target>
# e.g.:
#   ./list_target_repos.sh 4dsound

set -euo pipefail

script_dir="$(cd "$(dirname "$0")" && pwd)"
NAP_ROOT="$(cd "$script_dir/../.." && pwd)"

# Reuse the dependency resolution from list_target_deps.sh.
. "$script_dir/list_target_deps.sh"

SEEN_REPOS=""  # semicolon-separated list of recorded repository toplevels
SEEN_TARGETS="" # semicolon-separated list of walked targets

# Record the repository enclosing a directory, unless already recorded.
record_repo() {
    local dir="$1" toplevel url
    toplevel="$(git -C "$dir" rev-parse --show-toplevel 2>/dev/null)" || return 0
    case "$SEEN_REPOS" in
        *";${toplevel};"*) return 0 ;;
    esac
    SEEN_REPOS="${SEEN_REPOS};${toplevel};"
    url="$(git -C "$toplevel" remote get-url origin 2>/dev/null || true)"
    printf '%s\t%s\n' "$toplevel" "$url"
}

# Recursively walk the dependencies of a target, recording each repository.
walk() {
    local target="$1" dir child
    case "$SEEN_TARGETS" in
        *";${target};"*) return 0 ;;
    esac
    SEEN_TARGETS="${SEEN_TARGETS};${target};"

    if ! dir="$(resolve_target_dir "$target")"; then
        echo "warning: target $target not found in the repository" >&2
        return 0
    fi
    record_repo "$dir"

    while IFS= read -r child; do
        [ -n "$child" ] && walk "$child"
    done < <(required_modules_for_dir "$dir" | sort -u)
}

if [ $# -ne 1 ]; then
    echo "usage: $0 <target>" >&2
    exit 1
fi

walk "$1"