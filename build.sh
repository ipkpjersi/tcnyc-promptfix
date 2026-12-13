#!/bin/sh
# Builds PromptFix.asi (32-bit, like the game) with MinGW-w64. Needs gcc-mingw-w64-i686 (Ubuntu/Debian package).
#
#   ./build.sh                builds it, and installs it too if this folder sits in the game folder
#   ./build.sh /path/to/game  builds it and installs it into that game folder
#
# Installing copies it to the game's scripts/ folder, where the Fusion Fix's ASI loader loads it.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -shared -s -static-libgcc -o PromptFix.asi promptfix.c -lkernel32
sha256sum PromptFix.asi

# The game's exe is "True Crime(R) New York City.exe", with the registered sign
is_game() {
    for exe in "$1"/True\ Crime*New\ York\ City.exe; do
        [ -f "$exe" ] && return 0
    done
    return 1
}

GAME=${1:-}
if [ -z "$GAME" ] && is_game ..; then
    GAME=..
fi
[ -n "$GAME" ] || exit 0
is_game "$GAME" || { echo "error: no True Crime New York City exe in $GAME" >&2; exit 1; }
mkdir -p "$GAME/scripts"
cp PromptFix.asi "$GAME/scripts/PromptFix.asi"
echo "installed in $GAME/scripts"
