#!/bin/bash
set -e
T=/home/claude/tc; cd /home/claude/port/cia; arm-none-eabi-strip -g -o game_s.elf ../build/game.elf 2>/dev/null || cp ../build/game.elf game_s.elf
$T/Project_CTR/makerom/bin/makerom -f cia -o TortureGame2X.cia -elf game_s.elf -rsf app.rsf -icon icon.smdh -banner banner.bnr -target t -ver 1136
$T/3dstools/3dsxtool ../build/game.elf TortureGame2X.3dsx --smdh=icon.smdh --romfs=/home/claude/port/romfs
ls -la *.cia *.3dsx
