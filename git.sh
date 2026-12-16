#!/usr/bin/env bash
# Runs a git command on all repositories a NAP target depends on.
#
# The repository dirs are deduced from the target with
# tools/buildsystem/list_target_repos.sh
# (a derivative of list_target_deps.sh): the target's own repository, every
# repository of its transitive module dependencies, and the NAP repository
# itself. Directories are no longer hardcoded.
#
# Usage:
#   ./git.sh <target> <git command...>
# e.g.:
#   ./git.sh 4dsound status
#   ./git.sh 4dsound pull

# Check if target and command are specified
if [ "$#" -lt "2" ]; then
  echo "usage: $0 <target> <git command...>"
  exit 1
fi

target="$1"
shift

nap_root="$(cd "$(dirname "$0")" && pwd)"
failed=0

while IFS=$'\t' read -r dir url; do
  [ -n "$dir" ] || continue
  echo "$(basename "$dir").."
  if ! git -C "$dir" "$@"; then
    echo "git $* failed in $dir" >&2
    failed=1
  fi
done < <("$nap_root/tools/buildsystem/list_target_repos.sh" "$target")

exit "$failed"