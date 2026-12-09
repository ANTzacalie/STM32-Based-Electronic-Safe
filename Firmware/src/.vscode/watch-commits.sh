#!/usr/bin/env bash
# Verifică periodic remote-ul și trimite notificare la commit-uri noi
INTERVAL="${1:-60}"
last=0

while true; do
  git fetch --quiet 2>/dev/null
  behind=$(git rev-list --count HEAD..@{u} 2>/dev/null || echo 0)

  if [ "$behind" -gt "$last" ]; then
    msg=$(git log -1 --format='%an: %s' @{u})
    notify-send "Commit nou în $(basename "$PWD")" "$msg ($behind în urmă)"
  fi

  last=$behind
  sleep "$INTERVAL"
done