#!/bin/bash
PROJ="/home/kornilov/projects/spellforce1-port"
echo "=== PROGRESS.MD (TAIL) ==="
tail -n 15 "$PROJ/PROGRESS.md" 2>/dev/null || echo "no PROGRESS.md"

echo "=== GIT STATUS & LAST DIFF ==="
git -C "$PROJ" status -s
git -C "$PROJ" diff --stat

echo "=== LAST SESSION TOOL CALLS ==="
LATEST_JSONL=$(find /home/kornilov/.pi/sessions -name "*.jsonl" -printf "%T@ %p\n" 2>/dev/null | sort -n | tail -n 2 | head -n 1 | cut -d' ' -f2-)
if [ -n "$LATEST_JSONL" ]; then
    echo "File: $LATEST_JSONL"
    tail -n 12 "$LATEST_JSONL" | grep -oE '"(name|type|isError|command|path)":[^,}]+' | tail -n 25
fi
