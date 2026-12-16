#!/usr/bin/env bash
# Removes version tags from all repositories a NAP target depends on.
#
# The repository dirs are deduced from the target with
# tools/buildsystem/list_target_repos.sh
# (a derivative of list_target_deps.sh). No hardcoded repo dirs.
#
# Usage:
#   ./remove_version.sh <target> <version>
# e.g.:
#   ./remove_version.sh 4dsound 1.2.3

# Check if target and version are specified
if [ "$#" -lt "2" ]; then
  echo "usage: $0 <target> <version>"
  exit 1
fi

target="$1"
version="$2"

nap_root="$(cd "$(dirname "$0")" && pwd)"

"$nap_root/git.sh" "$target" tag -d "${version}"
# Note: the original script had a typo here ("#{version}" instead of the
# version), which made the tag deletion on the remote fail.
"$nap_root/git.sh" "$target" push origin --delete "${version}"