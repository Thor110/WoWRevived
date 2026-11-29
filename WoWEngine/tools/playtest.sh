#!/bin/bash
# Starts a network match between two headless WoWEngines played in turns by agents (docs/PLAYTEST.md).
#   tools/playtest.sh <engine> <game folder> <work folder> <port> [host side: human|martian] [campaign: 0 new, 1 civil war]
# Makes <work>/host and <work>/join: each a copy of the game (its big files hard-linked, the ini and SaveGame its
# own), its turns in <work>/<player>/turns, its log in <work>/<player>/engine.log and its checksums in
# <work>/<player>/checksums.txt. The joining game switches itself to the side the match needs.
set -e
engine=$1; game=$2; work=$3; port=$4; side=${5:-human}; campaign=${6:-0}
[ -x "$engine" ] && [ -d "$game" ] && [ -n "$work" ] && [ -n "$port" ] || { echo "usage: $0 <engine> <game> <work> <port> [human|martian] [0|1]"; exit 1; }
mkdir -p "$work"
for p in host join; do
  d="$work/$p/game"
  rm -rf "$work/$p"; mkdir -p "$work/$p"
  cp -al "$game" "$d"
  for f in WoWRevived.ini WoWEngine.log WoWEngine.previous.log; do if [ -e "$d/$f" ]; then rm -f "$d/$f"; if [ -e "$game/$f" ]; then cp "$game/$f" "$d/$f"; fi; fi; done
  rm -rf "$d/SaveGame"; mkdir -p "$d/SaveGame"
  # the match's settings: the campaign kind (speed and pause stay the game's defaults, agreed), 640 x 480;
  # SPEED_CONTROL / PAUSE_CONTROL in the environment set them (0-3, 0-2) for a pair that shouldn't ask
  printf '\n[Multiplayer]\nCampaign=%s\n' "$campaign" >> "$d/WoWRevived.ini"
  if [ -n "$SPEED_CONTROL" ]; then printf 'Speed control=%s\n' "$SPEED_CONTROL" >> "$d/WoWRevived.ini"; fi
  if [ -n "$PAUSE_CONTROL" ]; then printf 'Pause control=%s\n' "$PAUSE_CONTROL" >> "$d/WoWRevived.ini"; fi
  printf '[Screen]\nSize=640,480\n' >> "$d/WoWRevived.ini"
done
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
( cd "$work/host" && exec "$engine" ./game --$side --host-match "$port" --checksums checksums.txt --agent turns > engine.log 2>&1 ) &
sleep 2
( cd "$work/join" && exec "$engine" ./game --$side --join-match "127.0.0.1:$port" --checksums checksums.txt --agent turns > engine.log 2>&1 ) &
echo "host: $work/host/turns   join: $work/join/turns"
echo "each writes step-0000.png / .txt; answer with keys-0000.txt (netwait first)"
