#!/bin/sh
set -eu

SDL_COMMIT="f87239e71e42da91ca317a12eefb82cfbf3393eb"
SDL_REPOSITORY="https://github.com/libsdl-org/SDL.git"

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
WORK_DIR="$PROJECT_DIR/.work"
SOURCE_DIR="$WORK_DIR/SDL"
BUILD_DIR="$WORK_DIR/sdl-build"
OUTPUT_DIR="$PROJECT_DIR/output"
PATCH_FILE="$PROJECT_DIR/patches/sdl-3.4.12-composite-hid.patch"

fail() {
    printf 'Error: %s\n' "$1" >&2
    exit 1
}

require_command() {
    command -v "$1" >/dev/null 2>&1 || fail "required command not found: $1"
}

[ "$(uname -s)" = "Darwin" ] || fail "this build script requires macOS"
[ "$(uname -m)" = "arm64" ] || fail "this tested build requires an arm64 Mac"
[ -f "$PATCH_FILE" ] || fail "patch file not found: $PATCH_FILE"

require_command git
require_command cmake
require_command xcrun
require_command lipo

xcrun --find clang >/dev/null 2>&1 || fail "clang was not found; install Xcode Command Line Tools"

mkdir -p "$WORK_DIR" "$OUTPUT_DIR"

if [ -e "$SOURCE_DIR" ] && [ ! -d "$SOURCE_DIR/.git" ]; then
    fail "$SOURCE_DIR exists but is not an SDL Git checkout"
fi

if [ ! -d "$SOURCE_DIR/.git" ]; then
    printf 'Cloning SDL into %s\n' "$SOURCE_DIR"
    git clone --filter=blob:none --no-checkout "$SDL_REPOSITORY" "$SOURCE_DIR"
fi

printf 'Preparing SDL commit %s\n' "$SDL_COMMIT"
git -C "$SOURCE_DIR" fetch --quiet origin "$SDL_COMMIT"
git -C "$SOURCE_DIR" checkout --quiet --detach "$SDL_COMMIT"
git -C "$SOURCE_DIR" reset --quiet --hard "$SDL_COMMIT"
git -C "$SOURCE_DIR" clean --quiet -dffx

git -C "$SOURCE_DIR" apply --check "$PATCH_FILE" ||
    fail "patch does not apply cleanly to the tested SDL commit"
git -C "$SOURCE_DIR" apply "$PATCH_FILE"

rm -rf "$BUILD_DIR"

cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DSDL_SHARED=ON \
    -DSDL_STATIC=OFF \
    -DSDL_TESTS=OFF \
    -DSDL_EXAMPLES=OFF

cmake --build "$BUILD_DIR" --config Release --parallel

BUILT_LIBRARY="$BUILD_DIR/libSDL3.0.dylib"
if [ ! -f "$BUILT_LIBRARY" ]; then
    BUILT_LIBRARY="$BUILD_DIR/Release/libSDL3.0.dylib"
fi
[ -f "$BUILT_LIBRARY" ] || fail "build completed but libSDL3.0.dylib was not found"

ARCHS=$(lipo -archs "$BUILT_LIBRARY")
case " $ARCHS " in
    *" arm64 "*) ;;
    *) fail "built library does not contain arm64: $ARCHS" ;;
esac

cp "$BUILT_LIBRARY" "$OUTPUT_DIR/libSDL3.dylib"

printf '\nPatched SDL library:\n%s\n' "$OUTPUT_DIR/libSDL3.dylib"
