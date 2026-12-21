#!/bin/bash
# Switch whether the PSP boots into Anna's Menu, while its memory stick is plugged into this Mac.
#
#   tools/boot-mode.sh status     what the stick is set to now
#   tools/boot-mode.sh on         boot into Anna's Menu (keeps ARK's own menu as VBOOT_ARKMENU.PBP)
#   tools/boot-mode.sh off        boot into the normal XMB and put ARK's own menu back
#   tools/boot-mode.sh update     copy the latest build (dist/) onto the stick, without changing the boot mode
#
# Options:
#   --wait [SECONDS]   if the stick isn't connected yet, wait for it (default 120 seconds)
#   --eject            eject the stick when done
#   --stick PATH       use this volume (default: /Volumes/NO NAME, else any stick with ARK-4 on it)
# Exit codes: 0 ok, 1 error, 2 bad arguments, 3 stick not connected.
set -eE
REPO="$(cd "$(dirname "$0")/.." && pwd)"
VOLUMES="${VOLUMES_DIR:-/Volumes}"     # overridable for testing
STICK_NAME="${PSP_STICK_NAME:-NO NAME}" # the memory stick's volume name in Finder
DIST_VBOOT="$REPO/dist/VBOOT.PBP"
DIST_LANTERN="$REPO/dist/stick/PSP/LANTERN"

cmd=""; STICK=""; EJECT=0; WAIT=0
while [ $# -gt 0 ]; do
  case "$1" in
    status|on|off|update) cmd="$1" ;;
    --stick) [ -n "$2" ] || { echo "--stick needs a path"; exit 2; }; STICK="$2"; shift ;;
    --eject) EJECT=1 ;;
    --wait)
      WAIT=120
      case "$2" in ''|*[!0-9]*) ;; *) WAIT="$2"; shift ;; esac ;;
    -h|--help) awk 'NR>1 && /^#/ { sub(/^# ?/, ""); print; next } NR>1 { exit }' "$0"; exit 0 ;;
    *) echo "Unknown argument: $1 (try --help)"; exit 2 ;;
  esac
  shift
done
[ -n "$cmd" ] || cmd=status

say()  { printf '%s\n' "$*"; }
fail() { printf 'Error: %s\n' "$*" >&2; exit 1; }

# ---------- find the stick ----------
# Prefers "/Volumes/NO NAME"; otherwise any mounted volume that has ARK-4's folder on it.
FIND_PROBLEM=""
find_stick() {
  FIND_PROBLEM=""
  if [ -d "$VOLUMES/$STICK_NAME/PSP/SAVEDATA/ARK_01234" ]; then STICK="$VOLUMES/$STICK_NAME"; return 0; fi
  found=""; count=0
  for v in "$VOLUMES"/*; do
    if [ -d "$v/PSP/SAVEDATA/ARK_01234" ]; then found="$v"; count=$((count + 1)); fi
  done
  if [ $count -eq 1 ]; then STICK="$found"; return 0; fi
  if [ $count -gt 1 ]; then FIND_PROBLEM=several; return 1; fi
  if [ -d "$VOLUMES/$STICK_NAME" ]; then FIND_PROBLEM=noark; else FIND_PROBLEM=missing; fi
  return 1
}

not_connected_help() {
  printf '%s\n' \
    "The PSP's memory stick isn't connected (looked for \"${1:-$VOLUMES/$STICK_NAME}\")." \
    "  1. Plug the PSP into the Mac with a USB data cable." \
    "  2. On the PSP: Settings > USB Connection (press X). Or put the stick in a card reader." \
    "  3. Wait for \"$STICK_NAME\" to appear in Finder, then run this again." \
    "     (Or add --wait and it will pick the stick up as soon as it appears.)" >&2
}

if [ -n "$STICK" ]; then
  [ -d "$STICK" ] || { not_connected_help "$STICK"; exit 3; }
elif ! find_stick; then
  if [ "$FIND_PROBLEM" = missing ] && [ "$WAIT" -gt 0 ]; then
    say "Waiting up to ${WAIT}s for the PSP's memory stick (\"$STICK_NAME\")..."
    say "  On the PSP: Settings > USB Connection. Press Ctrl-C to give up."
    waited=0
    while [ $waited -lt "$WAIT" ]; do
      sleep 2; waited=$((waited + 2))
      if find_stick; then sleep 2; break; fi   # short pause so macOS finishes mounting
      [ "$FIND_PROBLEM" = missing ] || break
    done
  fi
  if [ -z "$STICK" ]; then
    case "$FIND_PROBLEM" in
      several) fail "More than one PSP stick is mounted. Pick one with --stick \"/Volumes/NAME\"." ;;
      noark)   fail "\"$VOLUMES/$STICK_NAME\" is mounted but has no PSP/SAVEDATA/ARK_01234 folder. Is that the PSP's stick?" ;;
      *)       [ "$WAIT" -gt 0 ] && printf 'Gave up after %ss.\n' "$WAIT" >&2
               not_connected_help; exit 3 ;;
    esac
  fi
fi
ARK="$STICK/PSP/SAVEDATA/ARK_01234"
[ -d "$ARK" ] || fail "$STICK doesn't have PSP/SAVEDATA/ARK_01234, so it isn't an ARK-4 stick."
SETTINGS="$ARK/SETTINGS.TXT"
VBOOT="$ARK/VBOOT.PBP"
BACKUP="$ARK/VBOOT_ARKMENU.PBP"
LANTERN="$STICK/PSP/LANTERN"

# ---------- helpers ----------
is_lantern() {  # is this PBP our launcher? (its PARAM.SFO title, near the start of the file)
  [ -f "$1" ] && head -c 8192 "$1" | LC_ALL=C grep -a -q -e "Anna's Menu" -e "Lantern Market"
}

launcher_setting() {  # prints on / off / missing
  [ -f "$SETTINGS" ] || { echo missing; return; }
  v=$(LC_ALL=C tr -d '\r' < "$SETTINGS" | grep -i -E '^[[:space:]]*always[[:space:]]*,[[:space:]]*launcher[[:space:]]*,' | tail -1 \
      | sed -E 's/.*,[[:space:]]*([A-Za-z]+)[[:space:]]*$/\1/' | tr 'A-Z' 'a-z')
  [ -n "$v" ] && echo "$v" || echo missing
}

set_launcher() {  # rewrite (or add) the "always, launcher, X" line, keeping every other line as it was
  want="$1"; tmp="$SETTINGS.tmp"
  if [ -f "$SETTINGS" ]; then
    awk -v want="$want" '
      { line = $0; cr = ""; if (sub(/\r$/, "", line)) { cr = "\r"; anycr = "\r" } }
      tolower(line) ~ /^[ \t]*always[ \t]*,[ \t]*launcher[ \t]*,/ { if (!done) print "always, launcher, " want cr; done = 1; next }
      { print $0 }
      END { if (!done) print "always, launcher, " want anycr }
    ' "$SETTINGS" > "$tmp"
    mv "$tmp" "$SETTINGS"
  else
    printf 'always, launcher, %s\n' "$want" > "$SETTINGS"
  fi
}

need_build() {
  [ -f "$DIST_VBOOT" ] || fail "No build found at dist/VBOOT.PBP. Run: make && tools/package.sh"
  is_lantern "$DIST_VBOOT" || fail "dist/VBOOT.PBP doesn't look like Anna's Menu. Rebuild with: make && tools/package.sh"
  [ -f "$DIST_LANTERN/font.bin" ] || fail "dist/stick is incomplete. Run: tools/package.sh"
}

copy_support_files() {  # the launcher's font and sounds; never touches config, save, photos or letters
  mkdir -p "$LANTERN/sfx" "$LANTERN/photos" "$LANTERN/letters"
  cp "$DIST_LANTERN/font.bin" "$LANTERN/font.bin"
  cp "$DIST_LANTERN"/sfx/*.wav "$LANTERN/sfx/"
  [ -f "$LANTERN/config.txt" ] || cp "$DIST_LANTERN/config.txt" "$LANTERN/config.txt"
}

finish() {
  command -v dot_clean >/dev/null 2>&1 && dot_clean -m "$STICK" 2>/dev/null || true
  if [ $EJECT -eq 1 ] && command -v diskutil >/dev/null 2>&1; then
    diskutil eject "$STICK" >/dev/null && say "Ejected. You can unplug the stick." || say "Couldn't eject; eject it from Finder."
  else
    say "Eject the stick before unplugging it."
  fi
}

status() {
  s=$(launcher_setting)
  say "Stick:            $STICK"
  if [ "$s" = on ] && is_lantern "$VBOOT"; then say "Boot mode:        LANTERN (the PSP starts into Anna's Menu)"
  elif [ "$s" = on ]; then say "Boot mode:        ARK's own menu (launcher is on, but VBOOT.PBP isn't Anna's Menu)"
  else say "Boot mode:        normal XMB"; fi
  say "SETTINGS.TXT:     always, launcher, $s"
  if [ ! -f "$VBOOT" ]; then say "VBOOT.PBP:        (none)"
  elif is_lantern "$VBOOT"; then
    if [ -f "$DIST_VBOOT" ] && cmp -s "$VBOOT" "$DIST_VBOOT"; then say "VBOOT.PBP:        Anna's Menu (same as your latest build)"
    else say "VBOOT.PBP:        Anna's Menu (differs from dist/VBOOT.PBP: run 'update' to copy the latest)"; fi
  else say "VBOOT.PBP:        ARK's own menu"; fi
  [ -f "$BACKUP" ] && say "Backup:           VBOOT_ARKMENU.PBP (ARK's menu) is kept" || say "Backup:           none"
  if [ -f "$LANTERN/font.bin" ]; then say "PSP/LANTERN:      font ok, $(ls "$LANTERN"/photos 2>/dev/null | grep -v '^\._' | wc -l | tr -d ' ') photos, $(ls "$LANTERN"/letters 2>/dev/null | grep -v '^\._' | wc -l | tr -d ' ') letters"
  else say "PSP/LANTERN:      MISSING font.bin (the menu can't start without it; 'on' and 'update' copy it)"; fi
}

trap 'printf "Error: something failed while writing to the stick (see above).\nIf the PSP left USB mode or the stick was unplugged, reconnect it and run the same command again.\n" >&2' ERR

case "$cmd" in
  status) status ;;

  on)
    need_build
    if [ -f "$VBOOT" ] && ! is_lantern "$VBOOT"; then
      if [ -f "$BACKUP" ]; then
        alt="$ARK/VBOOT_ARKMENU_$(date +%Y%m%d-%H%M%S).PBP"
        mv "$VBOOT" "$alt"; say "Kept the existing VBOOT.PBP as $(basename "$alt") (a backup already existed)."
      else
        mv "$VBOOT" "$BACKUP"; say "Kept ARK's own menu as VBOOT_ARKMENU.PBP."
      fi
    fi
    cp "$DIST_VBOOT" "$VBOOT"
    copy_support_files
    set_launcher on
    say "Done: the PSP will boot into Anna's Menu."
    say "(If anything goes wrong, hold START while switching on to get the normal XMB.)"
    finish ;;

  off)
    set_launcher off
    if is_lantern "$VBOOT" && [ -f "$BACKUP" ]; then
      mv "$BACKUP" "$VBOOT"; say "Put ARK's own menu back as VBOOT.PBP."
    elif is_lantern "$VBOOT"; then
      say "Note: there's no backup of ARK's own menu, so Anna's Menu stays as VBOOT.PBP (it just won't start at boot)."
    fi
    say "Done: the PSP will boot into the normal XMB. Anna's Menu is still available from Game → Memory Stick if installed there."
    finish ;;

  update)
    need_build
    copy_support_files
    if is_lantern "$VBOOT"; then cp "$DIST_VBOOT" "$VBOOT"; say "Updated VBOOT.PBP (boot launcher)."; fi
    if [ -d "$STICK/PSP/GAME/LANTERN" ]; then cp "$DIST_VBOOT" "$STICK/PSP/GAME/LANTERN/EBOOT.PBP"; say "Updated PSP/GAME/LANTERN (the app copy)."; fi
    if ! is_lantern "$VBOOT" && [ ! -d "$STICK/PSP/GAME/LANTERN" ]; then
      say "Note: Anna's Menu isn't on this stick yet (not the boot launcher, no PSP/GAME/LANTERN). Use 'on' (or tools/deploy.sh --on) to install it."
    fi
    say "Updated font and sounds. Her config, save, photos and letters were not touched."
    finish ;;
esac
