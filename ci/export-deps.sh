#!/usr/bin/env bash
# Use the tested libsolace release by default. Set DEPS_SOURCE=.. to test a sibling working tree.
set -euo pipefail

if [[ -n ${DEPS_SOURCE:-} ]]; then
    conan export "$DEPS_SOURCE/libsolace"
    exit
fi

ref=${DEPS_REF:-v0.5.0}
dir=${DEPS_WORK:-build/deps}/libsolace
if [[ ! -d $dir/.git ]]; then
    git clone --quiet --branch "$ref" https://github.com/abbyssoul/libsolace.git "$dir"
fi
# Never export a stale or locally edited clone as the pinned release.
if [[ $ref == v0.5.0 ]]; then
    expected=fc4c721950f45da089aa461d969c724d42cb8bbf
else
    expected=$(git -C "$dir" rev-parse "$ref^{commit}")
fi
if [[ $(git -C "$dir" rev-parse HEAD) != "$expected" || -n $(git -C "$dir" status --porcelain) ]]; then
    echo "Expected clean libsolace at $expected. Set DEPS_SOURCE for local changes or DEPS_WORK for a fresh clone." >&2
    exit 1
fi
conan export "$dir"
