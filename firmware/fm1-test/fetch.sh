#!/bin/sh
# Fetch fm1-base (and felucca-bsp, its submodule) at the commits this firmware was built against, into
# firmware/fm1-base/ (not committed: .gitignore). Run again after changing the pins below.
#   sh firmware/fm1-test/fetch.sh
set -eu
FM1BASE_URL=https://github.com/charlesvestal/fm1-base
FM1BASE_REV=7bc43d485ee4bc3e2735f05beab88d5e897e4940   # 2026-12-28; bsp at e2b245b (felucca-bsp, its own pin)
cd "$(dirname "$0")/.."
DEST=fm1-base
if [ ! -d "$DEST/.git" ]; then
    git clone -q "$FM1BASE_URL" "$DEST"
fi
git -C "$DEST" fetch -q origin
git -C "$DEST" -c advice.detachedHead=false checkout -q "$FM1BASE_REV"
git -C "$DEST" submodule update -q --init --recursive
echo "fm1-base at $(git -C "$DEST" rev-parse --short HEAD), bsp at $(git -C "$DEST/bsp" rev-parse --short HEAD)"
