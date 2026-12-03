#!/usr/bin/env bash
# mayhem/build.sh — build albert's fuzz harnesses and its QTest suite.
#  1) libalbert (shared) with $SANITIZER_FLAGS + SanCov in build-fuzz/ (gitignored by upstream's /build*)
#  2) each harness in mayhem/harnesses/ linked against it: libFuzzer binary + -standalone reproducer
#  3) the upstream QTest suite (albert_test) with NORMAL flags in build-tests/
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

# 1) Sanitized + coverage-instrumented library. No -DCMAKE_*_COMPILER (CMake takes $CC/$CXX).
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
# Plugins: only the applications plugin (the fuzz_application target links its objects).
[ -f plugins/applications/CMakeLists.txt ] || { echo "build.sh: plugins/applications submodule missing" >&2; exit 1; }
PLUGIN_OPTS=()
for d in plugins/*/; do
  n="$(basename "$d")"; u="$(echo "$n" | tr '[:lower:]' '[:upper:]')"
  [ "$n" = applications ] && PLUGIN_OPTS+=("-DBUILD_PLUGIN_$u=ON") || PLUGIN_OPTS+=("-DBUILD_PLUGIN_$u=OFF")
done
cmake -S . -B build-fuzz -G Ninja -DBUILD_PLUGINS=ON "${PLUGIN_OPTS[@]}" -DBUILD_TESTS=OFF \
      -DCMAKE_BUILD_TYPE= -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" -DCMAKE_C_FLAGS="$FUZZ_FLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target libalbert applications

# 2) Harnesses (exported libalbert API only).
QT_CFLAGS="$(pkg-config --cflags Qt6Widgets Qt6Gui Qt6Concurrent Qt6Network Qt6Core)"
QT_LIBS="$(pkg-config --libs Qt6Widgets Qt6Gui Qt6Concurrent Qt6Network Qt6Core)"
HFLAGS="-std=c++23 -fPIC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -I$SRC/build-fuzz/include -I$SRC/include -I$SRC/include/albert -I$SRC/mayhem/harnesses $QT_CFLAGS"
LFLAGS="-L$SRC/build-fuzz/lib -lalbert -Wl,-rpath,$SRC/build-fuzz/lib $QT_LIBS"
mkdir -p "$SRC/build-fuzz/obj"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$SRC/build-fuzz/obj/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$SRC/build-fuzz/obj/standalone_main.o"
for h in fuzz_desktopentry fuzz_matcher fuzz_inputhistory fuzz_iconurl; do
  $CXX $HFLAGS $LIB_FUZZING_ENGINE "$SRC/mayhem/harnesses/$h.cpp" "$SRC/build-fuzz/obj/lsan_off.o" \
       $LFLAGS -o "$SRC/$h"
  $CXX $HFLAGS "$SRC/mayhem/harnesses/$h.cpp" "$SRC/build-fuzz/obj/standalone_main.o" \
       "$SRC/build-fuzz/obj/lsan_off.o" $LFLAGS -o "$SRC/$h-standalone"
done

# 2b) applications plugin target: link the plugin's own (sanitized) objects from the CMake build
#     above, including its moc/uic/rcc output, into the harness executable.
APPOBJ=()
while IFS= read -r o; do APPOBJ+=("$o"); done < <(find "$SRC/build-fuzz/plugins/applications/CMakeFiles/applications.dir" -name '*.o' | sort)
APPS="$SRC/plugins/applications"
AFLAGS="$HFLAGS -DQT_NO_CAST_FROM_ASCII -I$APPS/include -I$APPS/include/albert/plugin -I$APPS/src -I$APPS/src/xdg -I$SRC/build-fuzz/plugins/applications"
$CXX $AFLAGS $LIB_FUZZING_ENGINE "$SRC/mayhem/harnesses/fuzz_application.cpp" "${APPOBJ[@]}" \
     "$SRC/build-fuzz/obj/lsan_off.o" $LFLAGS -o "$SRC/fuzz_application"
$CXX $AFLAGS "$SRC/mayhem/harnesses/fuzz_application.cpp" "${APPOBJ[@]}" "$SRC/build-fuzz/obj/standalone_main.o" \
     "$SRC/build-fuzz/obj/lsan_off.o" $LFLAGS -o "$SRC/fuzz_application-standalone"

# 3) Upstream QTest suite with normal flags.
cmake -S . -B build-tests -G Ninja -DBUILD_PLUGINS=OFF -DBUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS" --target albert_test
