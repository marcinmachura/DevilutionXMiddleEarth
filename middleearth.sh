#!/usr/bin/env bash
# Build and run the Middle-earth mod port.
#
#   ./middleearth.sh build    configure (first time) and build the game
#   ./middleearth.sh run      start the game with the mod enabled
#                             (extra arguments are passed to the game)
#   ./middleearth.sh release  optimized build packed into middleearth.tar.gz:
#                             unpack on another Linux PC and run ./play.sh
#
# This script lives in the repository root. Builds go next to the repository
# (../build-middleearth/, release: ../build-middleearth-release/), never inside
# it, so the git checkout stays clean. Saves and settings go to ../me-testrun/,
# not to your normal DevilutionX folders. The game data (diabdat.mpq) is
# expected in the repository root; git ignores it.
set -euo pipefail

SRC="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(dirname "$SRC")"
BUILD="$TOP/build-middleearth"
RUNDIR="$TOP/me-testrun"
RELEASE_BUILD="$TOP/build-middleearth-release"
RELEASE_TARBALL="$TOP/middleearth.tar.gz"
JOBS="${JOBS:-4}"

die() { echo "error: $*" >&2; exit 1; }

check_source_clean() {
	if [[ -e "$SRC/CMakeCache.txt" || -d "$SRC/CMakeFiles" ]]; then
		die "$SRC contains build files (someone ran cmake inside it).
Clean it with:
  cd '$SRC' && git clean -fdx -e diabdat.mpq -e devilutionx.mpq && git restore ."
	fi
}

git_state() { git -C "$SRC" status --porcelain 2>/dev/null; }

# A CMake build folder belongs to one source folder. If $1 was made from another
# checkout (e.g. the old devilutionx/ one), it only holds build output: start over.
reset_foreign_build_dir() {
	local dir="$1" home
	[[ -f "$dir/CMakeCache.txt" ]] || return 0
	home="$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$dir/CMakeCache.txt")"
	if [[ "$home" != "$SRC" ]]; then
		echo "==> $dir was built from $home; recreating it for $SRC"
		rm -rf "$dir"
	fi
}

cmd_build() {
	check_source_clean
	local before
	before="$(git_state)"

	reset_foreign_build_dir "$BUILD"
	# Only one build at a time in the same folder.
	mkdir -p "$BUILD"
	exec 9>"$BUILD/.middleearth-build.lock"
	flock -n 9 || die "another build is already running in $BUILD"

	if [[ ! -f "$BUILD/CMakeCache.txt" ]]; then
		echo "==> Configuring (first time, downloads dependencies)"
		cmake -S "$SRC" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug
	elif command -v smpq >/dev/null && grep -q '^SMPQ:FILEPATH=SMPQ-NOTFOUND' "$BUILD/CMakeCache.txt"; then
		echo "==> smpq is now installed: reconfiguring to pack the mod"
		cmake -S "$SRC" -B "$BUILD" -U SMPQ -U BUILD_MOD_MPQS -U BUILD_ASSETS_MPQ
	fi
	# The tests and the game look for the game data next to the binary.
	if [[ -f "$SRC/diabdat.mpq" && ! -e "$BUILD/diabdat.mpq" ]]; then
		ln -s "$SRC/diabdat.mpq" "$BUILD/diabdat.mpq"
	fi

	echo "==> Building"
	cmake --build "$BUILD" --target devilutionx -j "$JOBS"

	if [[ "$(git_state)" != "$before" ]]; then
		echo "warning: the build changed files in $SRC (git status differs):" >&2
		git -C "$SRC" status --short >&2
	fi
	echo "==> Done. Start the game with: $0 run"
}

cmd_run() {
	[[ -x "$BUILD/devilutionx" ]] || die "game not built yet, run: $0 build"

	# The game lists the mods it finds in the save folder's mods/. Link the packed
	# mod when the build made one (needed for multiplayer outside debug builds),
	# otherwise the loose folder; never both, as the folder would override the MPQ.
	mkdir -p "$RUNDIR/save/mods" "$RUNDIR/config"
	rm -f "$RUNDIR/save/mods/middleearth" "$RUNDIR/save/mods/middleearth.mpq"
	if [[ -f "$BUILD/mods/middleearth.mpq" ]]; then
		ln -s "$BUILD/mods/middleearth.mpq" "$RUNDIR/save/mods/middleearth.mpq"
		echo "==> Using the packed mod (mods/middleearth.mpq)"
	elif [[ -d "$BUILD/mods/middleearth" ]]; then
		ln -s "$BUILD/mods/middleearth" "$RUNDIR/save/mods/middleearth"
		echo "==> Using the loose mod folder (install smpq and rebuild to pack it)"
	else
		die "mod files missing in $BUILD/mods, run: $0 build"
	fi
	local ini="$RUNDIR/config/diablo.ini"
	if [[ ! -f "$ini" ]]; then
		printf '[Mods]\nmiddleearth=1\n' >"$ini"
	elif ! grep -q '^middleearth=1' "$ini"; then
		echo "warning: the mod is not enabled in $ini (expected 'middleearth=1' under [Mods])" >&2
	fi

	cd "$BUILD"
	# Debug builds use AddressSanitizer; leak reports on exit are just noise here.
	ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" exec ./devilutionx --diablo \
		--save-dir "$RUNDIR/save" --config-dir "$RUNDIR/config" "$@"
}

# Libraries every Linux desktop provides itself (C library, graphics, sound,
# display, basic compression); bundling these would clash with the other PC's
# drivers and system libraries.
SYSTEM_LIBS='^(ld-linux|libc|libm|libdl|libpthread|librt|libresolv|libutil|libGL|libEGL|libGLX|libGLdispatch|libOpenGL|libvulkan|libdrm|libgbm|libX|libxcb|libwayland|libxkbcommon|libdecor|libasound|libpulse|libpipewire|libjack|libudev|libdbus|libsystemd|libgcc_s|libstdc\+\+|libz\.|libbz2|liblzma|libzstd|libexpat|libffi)'

# Prints the shared libraries to bundle with $1: its direct dependencies and
# theirs, without descending into system libraries (whose own dependencies
# come with the system).
bundled_libs() {
	local -A paths=() seen=()
	local name path
	while read -r name path; do paths[$name]=$path; done < <(ldd "$1" | awk '/=> \// { print $1, $3 }')
	local queue=("$1")
	while ((${#queue[@]})); do
		local file="${queue[0]}"
		queue=("${queue[@]:1}")
		for name in $(readelf -d "$file" | awk '/NEEDED/ { gsub(/[][]/, "", $5); print $5 }'); do
			[[ -n "${seen[$name]:-}" || "$name" =~ $SYSTEM_LIBS ]] && continue
			seen[$name]=1
			path="${paths[$name]:-}"
			[[ -n "$path" ]] || die "cannot find library $name needed by $file"
			echo "$path"
			queue+=("$path")
		done
	done
}

cmd_release() {
	check_source_clean
	command -v smpq >/dev/null || die "smpq is needed to pack the mod (sudo apt install smpq)"
	[[ -f "$SRC/diabdat.mpq" ]] || die "diabdat.mpq not found in $SRC"
	local before
	before="$(git_state)"

	reset_foreign_build_dir "$RELEASE_BUILD"
	mkdir -p "$RELEASE_BUILD"
	exec 8>"$RELEASE_BUILD/.middleearth-build.lock"
	flock -n 8 || die "another build is already running in $RELEASE_BUILD"

	if [[ ! -f "$RELEASE_BUILD/CMakeCache.txt" ]]; then
		echo "==> Configuring the release build (first time, downloads dependencies)"
		cmake -S "$SRC" -B "$RELEASE_BUILD" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
	fi
	echo "==> Building (release)"
	cmake --build "$RELEASE_BUILD" --target devilutionx -j "$JOBS"
	[[ -f "$RELEASE_BUILD/mods/middleearth.mpq" ]] || die "the build did not pack mods/middleearth.mpq"

	echo "==> Collecting files"
	local stage="$RELEASE_BUILD/package/middleearth"
	rm -rf "$RELEASE_BUILD/package"
	mkdir -p "$stage/lib" "$stage/save/mods" "$stage/config"
	cp "$RELEASE_BUILD/devilutionx" "$RELEASE_BUILD/devilutionx.mpq" "$stage/"
	cp -L "$SRC/diabdat.mpq" "$stage/diabdat.mpq"
	# The game lists and loads mods from the save folder's mods/.
	cp "$RELEASE_BUILD/mods/middleearth.mpq" "$stage/save/mods/"
	printf '[Mods]\nmiddleearth=1\n' >"$stage/config/diablo.ini"

	# Bundle the shared libraries that are not part of every Linux desktop.
	local lib
	while read -r lib; do
		cp -L "$lib" "$stage/lib/$(basename "$lib")"
	done < <(bundled_libs "$RELEASE_BUILD/devilutionx")

	cat >"$stage/play.sh" <<'PLAY'
#!/bin/sh
# Start DevilutionX with the Middle-earth mod. Saves and settings stay in this
# folder (save/, config/), so it can be moved or copied as a whole.
DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR" || exit 1
LD_LIBRARY_PATH="$DIR/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec ./devilutionx \
	--save-dir "$DIR/save" --config-dir "$DIR/config" "$@"
PLAY
	chmod +x "$stage/play.sh"

	cat >"$stage/README.txt" <<README
DevilutionX with the Middle-earth mod (internal test build)
Built $(date +%Y-%m-%d) from $(git -C "$SRC" rev-parse --short HEAD) (branch $(git -C "$SRC" rev-parse --abbrev-ref HEAD)).

Start:   ./play.sh
Needs:   64-bit Linux with a desktop (X11 or Wayland) and sound.

Middle-earth is multiplayer only: choose Multi Player, then Loopback to play
alone, or TCP/ZeroTier to play together. Everyone must use this same build.

Saves are in save/ and settings in config/. To update to a newer build, copy
your save/ folder (except save/mods/) into the new one.

Contains diabdat.mpq from a purchased copy of Diablo: for private testing
only, do not share this package publicly.
README

	echo "==> Packing $RELEASE_TARBALL"
	tar -czf "$RELEASE_TARBALL" -C "$RELEASE_BUILD/package" middleearth

	if [[ "$(git_state)" != "$before" ]]; then
		echo "warning: the build changed files in $SRC (git status differs):" >&2
		git -C "$SRC" status --short >&2
	fi
	echo "==> Done: $RELEASE_TARBALL ($(du -h "$RELEASE_TARBALL" | cut -f1))"
	echo "    On the other PC: tar -xzf middleearth.tar.gz && ./middleearth/play.sh"
}

case "${1:-}" in
build) shift; cmd_build "$@" ;;
run) shift; cmd_run "$@" ;;
release) shift; cmd_release "$@" ;;
*)
	sed -n '2,14p' "$0" | sed 's/^# \{0,1\}//'
	exit 1
	;;
esac
