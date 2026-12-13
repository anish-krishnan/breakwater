#!/bin/bash
# Request a single local iPhone run on the next launch of the Breakwater editor.
set -euo pipefail
cd "$(dirname "$0")/.."
id=$(ioreg -r -c IOUSBHostDevice -l -w0 | awk '/\+-o /{p=($0 ~ /iPhone@/)} p && /"USB Serial Number" =/ {gsub(/"/,"",$NF); print $NF}')
if ! [[ "$id" =~ ^[A-Fa-f0-9]{24}$ ]]; then
  echo 'Connect exactly one iPhone by USB to select a target.' >&2
  exit 1
fi
mkdir -p Saved
umask 077
printf '%s-%s\n' "${id:0:8}" "${id:8}" > Saved/LaunchIOSOnce
echo 'Ready. Open Breakwater in the Unreal editor to start the iPhone build.'
