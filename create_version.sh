#!/usr/bin/env bash
# Bumps the version number in the target's app.json and adds version tags to
# all repositories the target depends on.
#
# The repository dirs are deduced from the target with
# tools/buildsystem/list_target_repos.sh
# (a derivative of list_target_deps.sh); the app whose app.json is bumped is
# resolved from the target with list_target_deps.sh. No hardcoded repo dirs.
#
# Usage:
#   ./create_version.sh <target> <version>
# e.g.:
#   ./create_version.sh 4dsound 1.2.3

# Check if target and version are specified
if [ "$#" -lt "2" ]; then
  echo "usage: $0 <target> <version>"
  exit 1
fi

target="$1"
version="$2"

nap_root="$(cd "$(dirname "$0")" && pwd)"

# Resolve the target's source dir with list_target_deps.sh
. "$nap_root/tools/buildsystem/list_target_deps.sh"
if ! target_dir="$(resolve_target_dir "$target")"; then
  echo "Target $target not found in the repository."
  exit 1
fi
if [ ! -f "$target_dir/app.json" ]; then
  echo "Target $target is not an app (no app.json in $target_dir)."
  exit 1
fi

# Update the version number in app.json
cd "$target_dir"
jq --arg a "${version}" '.Version = $a' app.json > "tmp" && mv "tmp" app.json
git commit app.json -m "${version}" # commit to git
git push origin
cd "$nap_root"

# Create tags in all repositories the target depends on
"$nap_root/git.sh" "$target" tag -a "${version}" -m "${version}"
"$nap_root/git.sh" "$target" push origin "refs/tags/${version}"

echo In order to remove all the created version tags run:
echo "$nap_root/remove_version.sh ${target} ${version}"