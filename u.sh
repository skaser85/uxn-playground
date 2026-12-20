#!/usr/bin/bash

if (( $# < 2 )) || [[ -z "$1" || -z "$2" ]]; then
  printf 'Usage: %s <name> <actions>\n' "$0" >&2
  exit 1
fi

name=$1
action=$2

run() {
  "$@"
  local status=$?
  if (( status != 0 )); then
    printf 'Error (%d): %s failed\n' "$status" "$1" >&2
    exit "$status"
  fi
}

while [[ -n "$action" ]]; do
  char="${action:0:1}"
  action="${action:1}"
  case $char in
    b) run uxnasm "./src/$name.tal" "./build/$name.rom" ;;
    r) uxn2 -2 "./build/$name.rom" ;;
  esac
done

