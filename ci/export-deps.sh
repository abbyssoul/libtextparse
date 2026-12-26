#!/usr/bin/env bash
# Use the pinned libsolace commit by default. Set DEPS_SOURCE=.. to test a sibling working tree.
set -euo pipefail

if [[ -n ${DEPS_SOURCE:-} ]]; then
    conan export "$DEPS_SOURCE/libsolace"
    exit
fi

expected=bc002cd34a39f4e9f9f6714efba8775e03205398
dir=${DEPS_WORK:-build/deps}/libsolace
if [[ ! -d $dir/.git ]]; then
    # Keep history and tags for recipes deriving versions from git describe.
    git clone --quiet https://github.com/abbyssoul/libsolace.git "$dir"
    git -C "$dir" checkout --quiet --detach "${DEPS_REF:-$expected}"
fi
if [[ -n ${DEPS_REF:-} ]]; then
    expected=$(git -C "$dir" rev-parse "$DEPS_REF^{commit}")
fi
if [[ $(git -C "$dir" rev-parse HEAD) != "$expected" || -n $(git -C "$dir" status --porcelain) ]]; then
    echo "Expected clean libsolace at $expected. Set DEPS_SOURCE for local changes or DEPS_WORK for a fresh clone." >&2
    exit 1
fi
conan export "$dir"
