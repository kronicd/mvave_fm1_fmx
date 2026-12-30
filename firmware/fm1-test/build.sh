#!/bin/sh
# Build the FMX test firmware with fm1-base's tools/build.py (README.md: what it needs).
#   firmware/fm1-test/build.sh            -> firmware/fm1-test/app/build/fmxtest.fwsc (and .bin)
#   firmware/fm1-test/build.sh --host     -> the host simulator (no addon: every test says so)
# JIELI_TOOLCHAIN and AC79_SDK: JieLi's toolchain and the three AC79 SDK files (fm1-base's README). PYTHON: a python3
# with Pillow (default: fm1-base's .venv if there is one, else python3).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
BASE="$HERE/../fm1-base"
[ -f "$BASE/tools/build.py" ] || { echo "build.sh: no fm1-base: run sh firmware/fm1-test/fetch.sh"; exit 1; }
if [ -z "${PYTHON:-}" ]; then
    if [ -x "$BASE/.venv/bin/python" ]; then PYTHON="$BASE/.venv/bin/python"; else PYTHON=python3; fi
fi
case " $* " in
    *" --host "*|*" --web "*) ;;
    *) [ -n "${JIELI_TOOLCHAIN:-}" ] && [ -n "${AC79_SDK:-}" ] || {
           echo "build.sh: set JIELI_TOOLCHAIN and AC79_SDK (fm1-base's README, or its tools/setup_toolchain.sh)"; exit 1; } ;;
esac
[ -d /opt/local/lib ] && export DYLD_FALLBACK_LIBRARY_PATH="/opt/local/lib${DYLD_FALLBACK_LIBRARY_PATH:+:$DYLD_FALLBACK_LIBRARY_PATH}"
exec "$PYTHON" "$BASE/tools/build.py" "$HERE/app" "$@"
