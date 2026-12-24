#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
exec powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File Tools/Play.ps1 "$@"
