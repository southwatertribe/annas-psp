#!/bin/bash
# Build Anna's Menu and put it on the PSP's memory stick in one go.
#
#   tools/deploy.sh             build, package, copy onto "NO NAME", eject
#
# Options:
#   --on           also make Anna's Menu the boot launcher (first install, or after 'boot-mode.sh off')
#   --wait [SEC]   if the stick isn't connected, wait for it (default: wait 120s when run in a terminal)
#   --no-wait      don't wait: stop straight away if the stick isn't connected
#   --no-eject     leave the stick mounted afterwards
#   --clean        rebuild everything from scratch (use after editing a .h file)
#   --no-build     skip compiling; just copy the last build
#   --stick PATH   use this volume instead of "/Volumes/NO NAME"
# Exit codes: 0 ok, 1 build or copy failed, 2 bad arguments, 3 stick not connected.

set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"

MODE=update; EJECT=--eject; BUILD=1; CLEAN=0; STICK_ARGS=()
if [ -t 0 ]; then WAIT=120; else WAIT=0; fi   # scripts/Claude get a fast failure unless they ask to wait
while [ $# -gt 0 ]; do
  case "$1" in
    --on) MODE=on ;;
    --wait) WAIT=120; case "$2" in ''|*[!0-9]*) ;; *) WAIT="$2"; shift ;; esac ;;
    --no-wait) WAIT=0 ;;
    --no-eject) EJECT="" ;;
    --clean) CLEAN=1 ;;
    --no-build) BUILD=0 ;;
    --stick) [ -n "$2" ] || { echo "--stick needs a path"; exit 2; }; STICK_ARGS=(--stick "$2"); shift ;;
    -h|--help) awk 'NR>1 && /^#/ { sub(/^# ?/, ""); print; next } NR>1 { exit }' "$0"; exit 0 ;;
    *) echo "Unknown argument: $1 (try --help)"; exit 2 ;;
  esac
  shift
done

fail() { printf 'Error: %s\n' "$*" >&2; exit 1; }
step() { printf '\n== %s\n' "$*"; }

# ---------- 1. build (no stick needed yet, so plug the PSP in while this runs) ----------
if [ $BUILD -eq 1 ]; then
  if ! command -v psp-config >/dev/null 2>&1; then   # not on PATH (e.g. a fresh shell): look in the usual places
    for d in "$PSPDEV" "$HOME/pspdev" /usr/local/pspdev /opt/pspdev /opt/pspsdk/pspdev; do
      if [ -n "$d" ] && [ -x "$d/bin/psp-config" ]; then export PSPDEV="$d" PATH="$d/bin:$PATH"; break; fi
    done
  fi
  command -v psp-config >/dev/null 2>&1 || fail "PSP toolchain not found. Install pspdev (see DEVELOPING.md) or set PSPDEV."
  # psp-pkg-config needs PSPDEV, or the SDL2 libraries silently drop out of the link
  [ -n "$PSPDEV" ] || export PSPDEV="$(cd "$(dirname "$(command -v psp-config)")/.." && pwd)"
  step "Building"
  [ $CLEAN -eq 1 ] && make clean >/dev/null
  make || fail "The build failed (see the compiler errors above). Nothing was copied to the stick."
fi
[ -f EBOOT.PBP ] || fail "No EBOOT.PBP to deploy. Run without --no-build."

step "Packaging"
tools/package.sh

# ---------- 2. copy to the stick ----------
step "Copying to the PSP"
args=("$MODE" "${STICK_ARGS[@]}")
[ "$WAIT" -gt 0 ] && args+=(--wait "$WAIT")
[ -n "$EJECT" ] && args+=("$EJECT")
set +e
tools/boot-mode.sh "${args[@]}"
rc=$?
set -e
if [ $rc -eq 0 ]; then
  printf '\nDeployed %s (%s KB). On the PSP: leave USB mode, then restart it (or open Anna'\''s Menu from Game > Memory Stick).\n' \
    "$(date '+%H:%M')" "$(( $(wc -c < dist/VBOOT.PBP) / 1024 ))"
elif [ $rc -eq 3 ]; then
  printf '\nThe build is ready in dist/. Connect the stick and run: tools/deploy.sh --no-build\n' >&2
fi
exit $rc
