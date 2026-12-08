#!/bin/bash
# (round 592, V034-PLAN.md 7.4) every menu at 640x480 in each of the five languages, its words checked against the
# screen: each menu the engine can open by its number (--open 0x90nn) is shown once a language on a copy of the install
# (its saves, mods, seeds and settings copied, the large folders linked, never written), with WOWENGINE_MENU_CHECK set,
# so a row whose words are wider than it, or text off the screen, is said in the log. 0x9078 (the HD movies, which
# starts the launcher to fetch them) is left out. Prints each finding once; ends 1 if there were any.
# Use: tools/menu-check.sh <a game folder> <the folder WoWEngine was built in>
cd "$(dirname "$0")/.." || exit 2
game="${1:?a game folder}"
engine="${2:?the build folder}/WoWEngine"
[ -x "$engine" ] || { echo "no $engine"; exit 2; }
work="$(mktemp -d)"; trap 'rm -rf "$work"' EXIT
copy="$work/game"
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy WOWENGINE_MENU_CHECK=1
ids="$(grep -rohE '0x90[0-9A-F]{2}' src/frontend/*.cpp | sort -u | grep -v 0x9078)"
: > "$work/found"
for lang in English French German Italian Spanish; do
    rm -rf "$copy"; mkdir -p "$copy"
    for f in "$game"/*; do
        n="$(basename "$f")"
        case "$n" in
            DAT|MAPS|SFX|VOX|FMV|FMV-Human|FMV-Martian|Music-Human|Music-Martian|*.pdf) ln -s "$(realpath "$f")" "$copy/$n" ;;
            *) cp -a "$f" "$copy/$n" ;;
        esac
    done
    # (files the install shares by hard links: copies of their own, so nothing written here reaches the install)
    find "$copy" -type f -links +1 -exec sh -c 'cp "$1" "$1.x" && mv -f "$1.x" "$1"' _ {} \;
    cp "$copy/WoWRevived.ini" "$work/ini" 2>/dev/null || : > "$work/ini"
    for id in $ids; do
        cp "$work/ini" "$copy/WoWRevived.ini"
        printf '\n[Screen]\nSize=640,480\n\n[WoW Engine]\nLanguage=%s\n' "$lang" >> "$copy/WoWRevived.ini"
        rm -f "$copy/WoWEngine.ini"
        timeout 15 "$engine" "$copy" --open "$id" --screenshot "$work/x.bmp" "wait:3" 2>&1 | grep "Menu check" | sed "s/^/$lang $id: /" >> "$work/found"
    done
done
sed -E 's/^([A-Za-z]+) 0x[0-9A-F]+: Menu check: /\1: /' "$work/found" | sed "s|$work/game|<game>|g" | sort -u > "$work/once"
if [ -s "$work/once" ]; then cat "$work/once"; echo "$(wc -l < "$work/once") findings"; exit 1; fi
echo "menus: $(echo "$ids" | wc -l) opened in 5 languages at 640x480, every row fits"
