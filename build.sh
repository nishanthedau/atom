#!/bin/sh
set -e

CMAKE=/opt/homebrew/bin/cmake
if [ ! -x "$CMAKE" ]; then
    CMAKE=cmake
fi

"$CMAKE" -S "$(dirname "$0")" -B "$(dirname "$0")/build" -DCMAKE_PREFIX_PATH="$(brew --prefix 2>/dev/null || printf '')"
"$CMAKE" --build "$(dirname "$0")/build" --parallel
