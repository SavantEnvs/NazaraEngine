#!/usr/bin/env bash
#
# mayhem/build.sh — build NazaraEngine's Core, Network, Audio, Physics2D and TextRenderer modules and
# upstream's Catch2 UnitTests (sanitized, via upstream's own xmake build), the libFuzzer harnesses in
# mayhem/harnesses/, and the extra known-answer selftest. test.sh runs both test binaries.
#
# xmake and its package cache live under /opt/toolchains/xmake (XMAKE_GLOBALDIR, owned by mayhem).
# The first run (image build, online) downloads and builds the packages upstream requires (fmt, entt,
# frozen, ordered_map, nazarautils, stb, utfcpp, concurrentqueue, libuuid, libcurl, the Audio decoders,
# chipmunk2d, freetype, catch2); the Dockerfile then
# switches xmake to `--network=private`, so every later run (air-gapped PATCH re-run) resolves them
# from that cache. Project configure state lives in XMAKE_CONFIGDIR, outside the tree; objects go to
# the gitignored build/ and libraries to the gitignored bin/.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${NAZARA_UNITTEST_ASSETS:=/opt/toolchains/deps/nazara-assets-unittests-2/unittests}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

export XMAKE_GLOBALDIR=/opt/toolchains/xmake
export XMAKE_CONFIGDIR=/opt/toolchains/xmake/project
export PATH="/opt/toolchains/xmake/bin:$PATH"

cd "$SRC"

# Coverage instrumentation for the libFuzzer harnesses (needs the sanitizer runtime to link the
# standalone reproducers; skipped with the empty SANITIZER_FLAGS off-switch).
SANCOV=""
[ -z "$SANITIZER_FLAGS" ] || SANCOV="-fsanitize=fuzzer-no-link"

XMAKE_OPTS=(-y -m release --toolchain=clang --ccache=n --static=y --unitybuild=y
  --network=y --audio=y --graphics=n --physics2d=y --physics3d=n --platform=n --renderer=n
  --widgets=n --textrenderer=y --tests=n --examples=n --assimp=n --imgui=n
  --scriptable_framegraph=n --opengl=n --vulkan=n)

# 1) Resolve packages with plain flags (package build hashes stay those of the cached install), then
#    configure the engine itself with the sanitizer/debug flags (xmake applies them to the project
#    targets only once the packages are installed). `-include memory` works around upstream's
#    AssimpPlugin.hpp missing <memory> (it is compiled into Core even with --assimp=n).
#    STBI_MAX_DIMENSIONS is stb_image's own image-size limit (default 1<<24 per side): 8192 keeps a
#    header-declared size from turning into a multi-GB allocation that only trips the fuzzer's RSS limit.
#    Release mode adds -DNDEBUG and leaves NAZARA_DEBUG undefined; `-UNDEBUG -DNAZARA_DEBUG` come after
#    the mode's flags on every engine compile line, so the plain assert()s and the NAZARA_DEBUG checks in
#    the fuzzed code stay in (NazaraAssert is on through the mode's NAZARA_ENABLE_ASSERTS).
LIBDIR="$SRC/bin/linux_x86_64_release"
NORMAL_LIBDIR="$SRC/build/normal-libs"
xmake f "${XMAKE_OPTS[@]}"
# 1a) The engine with upstream's own release flags, for upstream's UnitTests (test suite = normal flags,
#     separate build); its libraries are stashed before the sanitized build reuses the output dir.
#     -fno-fast-math undoes the release mode's set_fpmodels("fast"): with clang it folds away the
#     isinf/NaN results upstream's Math tests check, and the tests compare colours exactly, so engine and
#     tests must share one (IEEE) fp model.
xmake f "${XMAKE_OPTS[@]}" --cxflags="-include memory -fno-fast-math"
xmake build -j"$MAYHEM_JOBS"
rm -rf "$NORMAL_LIBDIR" && mkdir -p "$NORMAL_LIBDIR" && cp "$LIBDIR"/libNazara*.a "$NORMAL_LIBDIR/"
# 1b) The sanitized engine for the harnesses.
xmake f "${XMAKE_OPTS[@]}" --cxflags="$SANITIZER_FLAGS $DEBUG_FLAGS $SANCOV -include memory -DSTBI_MAX_DIMENSIONS=8192 -UNDEBUG -DNAZARA_DEBUG"
xmake build -j"$MAYHEM_JOBS"

# Catch2 for upstream's UnitTests (tests/UnitTests/xmake.lua: add_requires("catch2 >=3.x")), installed
# into the same package cache (offline on re-runs: it is already installed there).
xmake l private.xrepo install -y -p linux -a x86_64 -m release --toolchain=clang "catch2 >=3.x"
PKG="$XMAKE_GLOBALDIR/.xmake/packages"
INCS=(-I"$SRC/include" -I"$SRC/src" -isystem "$SRC/thirdparty/include")
for d in "$PKG"/*/*/*/*/include; do INCS+=(-isystem "$d"); done
FMT_LIB=$(ls "$PKG"/f/fmt/*/*/lib/libfmt.a | head -n1)
UUID_LIB=$(ls "$PKG"/l/libuuid/*/*/lib/libuuid.a | head -n1)
LIBS=("$LIBDIR/libNazaraNetwork.a" "$LIBDIR/libNazaraCore.a" "$FMT_LIB" "$UUID_LIB" -ldl -lpthread)
# The Audio module's decoders (dr_wav, dr_mp3, libflac, libvorbis/ogg, libopus, miniaudio) are xmake
# packages too; a link group takes whichever of the cached package libraries it needs.
PKG_LIBS=(); for a in "$PKG"/*/*/*/*/lib/*.a; do case $a in */c/catch2/*) ;; *) PKG_LIBS+=("$a");; esac; done
CATCH2_LIB=$(ls "$PKG"/c/catch2/*/*/lib/libCatch2.a | head -n1)
SYS_LIBS=(-lz -ldl -lpthread -lm)
LIBS_AUDIO=("$LIBDIR/libNazaraAudio.a" "$LIBDIR/libNazaraCore.a" -Wl,--start-group "${PKG_LIBS[@]}" -Wl,--end-group
  "${SYS_LIBS[@]}")
CXXFLAGS_H=(-std=c++20 -DNAZARA_STATIC -DNAZARA_PLUGINS_STATIC -include memory)

# LSan off at build time for every binary (mayhem/lsan_off.cc).
"$CXX" $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$SRC/build/lsan_off.o"
"$CC" $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$SRC/build/standalone_main.o"

# 2) Upstream's Catch2 UnitTests (tests/UnitTests), with the same sources and links as its xmake
#    target, against the normal-flags engine from 1a, with upstream's release defines
#    (NAZARA_ENABLE_ASSERTS) and -O2, IEEE fp like 1a. They are compiled here, not through
#    `xmake f --tests=y`, because that option also loads every other tests/ program, and those need the
#    Graphics/Renderer/Platform modules (SDL, Vulkan, nzsl), which this build leaves off.
#    Upstream's pinned test assets (assets/unittests_version.txt) are baked into the image (Dockerfile)
#    and copied to the gitignored assets/unittests, where the tests find them from build/unittests
#    (../../assets) and write their re-encoded audio files.
rm -rf "$SRC/assets/unittests" && mkdir -p "$SRC/assets" && cp -r "$NAZARA_UNITTEST_ASSETS" "$SRC/assets/unittests"
UT="$SRC/tests/UnitTests" ; UTB="$SRC/build/unittests"
rm -rf "$UTB" && mkdir -p "$UTB/obj"
UT_FLAGS=(-O2 -DNDEBUG -DNAZARA_ENABLE_ASSERTS -g $COVERAGE_FLAGS "${CXXFLAGS_H[@]}" -DNAZARA_ENTT
  -I"$UT" "${INCS[@]}")
LIBS_UT=("$NORMAL_LIBDIR/libNazaraTextRenderer.a" "$NORMAL_LIBDIR/libNazaraPhysics2D.a"
  "$NORMAL_LIBDIR/libNazaraNetwork.a" "$NORMAL_LIBDIR/libNazaraAudio.a" "$NORMAL_LIBDIR/libNazaraCore.a"
  "$CATCH2_LIB" -Wl,--start-group "${PKG_LIBS[@]}" -Wl,--end-group "${SYS_LIBS[@]}")
(cd "$UT" && find . -name '*.cpp' ! -name 'subprocess*.cpp' | sort) > "$UTB/sources.txt"
export UT UTB CXX; export UT_FLAGS_STR="${UT_FLAGS[*]}"
xargs -P "$MAYHEM_JOBS" -I{} sh -c 'o="$UTB/obj/$(echo "{}" | sed "s|^\./||; s|/|_|g").o"; \
  $CXX $UT_FLAGS_STR -c "$UT/{}" -o "$o"' < "$UTB/sources.txt"
"$CXX" $COVERAGE_FLAGS "$UTB"/obj/*.o "${LIBS_UT[@]}" -o "$UTB/UnitTests"
for n in 1 2; do
  "$CXX" "${UT_FLAGS[@]}" "$UT/subprocess$n.cpp" "$NORMAL_LIBDIR/libNazaraCore.a" "$FMT_LIB" "$UUID_LIB" \
    "${SYS_LIBS[@]}" -o "$UTB/UnitTests_sub$n"
done

# 3) Harnesses: a libFuzzer binary and a standalone reproducer each, LSan disabled at build time.
for h in image imagestream mesh animation objmtl stringext ipaddress enet parameterfile soundbuffer soundstream; do
  L=("${LIBS[@]}"); case $h in sound*) L=("${LIBS_AUDIO[@]}");; esac
  "$CXX" $SANITIZER_FLAGS $DEBUG_FLAGS $SANCOV "${CXXFLAGS_H[@]}" "${INCS[@]}" \
    -c "$SRC/mayhem/harnesses/fuzz_$h.cpp" -o "$SRC/build/fuzz_$h.o"
  "$CXX" $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$SRC/build/fuzz_$h.o" "$SRC/build/lsan_off.o" \
    "${L[@]}" -o "$SRC/fuzz_$h"
  "$CXX" $SANITIZER_FLAGS $DEBUG_FLAGS "$SRC/build/standalone_main.o" "$SRC/build/fuzz_$h.o" \
    "$SRC/build/lsan_off.o" "${L[@]}" -o "$SRC/fuzz_$h-standalone"
done

# 4) Our extra known-answer selftest for test.sh, linked against the sanitized engine libraries.
"$CXX" $SANITIZER_FLAGS $DEBUG_FLAGS $COVERAGE_FLAGS "${CXXFLAGS_H[@]}" "${INCS[@]}" \
  "$SRC/mayhem/harnesses/selftest.cpp" "$SRC/build/lsan_off.o" "$LIBDIR/libNazaraNetwork.a" "${LIBS_AUDIO[@]}" -o "$SRC/build/nazara_selftest"
