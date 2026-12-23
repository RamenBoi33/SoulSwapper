#!/bin/sh
# Builds into $1 (default: build next to this file) and runs the rule tests.
set -e
here="$(cd "$(dirname "$0")" && pwd -W 2>/dev/null || pwd)"; out="${1:-$here/build}"
cm="/c/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
[ -f "$out/CMakeCache.txt" ] || "$cm" -S "$here" -B "$out" -G "Visual Studio 17 2022" -A x64 -T v143,version=14.44 >/dev/null
rm -f "$out/Release/menu_test.exe" "$out/Release/rule_test.exe" "$out/Release/hook_test.exe" "$out/Release/soulswapper.asi"
"$cm" --build "$out" --config Release > "$out/build.log" 2>&1 || { grep -E "error" "$out/build.log" | sort -u | head -30; exit 1; }
grep -E "warning C" "$out/build.log" | sort -u | head -20 || true
cd "$here" && "$out/Release/rule_test.exe" tests/data/donor.txt tests/outfits.txt tests/data/remembered.txt
"$out/Release/hook_test.exe" "$out/Release/soulswapper.asi" tests/data
"$out/Release/menu_test.exe" "$out" tests/data
# a build folder under C:\Users\<you> could put your Windows account name into the file you hand out
u="${USERNAME:-$USER}"; if [ -n "$u" ] && grep -a -q -i -e "$u" "$out/Release/soulswapper.asi"; then echo "WARNING: soulswapper.asi contains your account name ($u) - do not publish this build"; exit 1; fi
