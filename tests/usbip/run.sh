#!/bin/bash
# run.sh <directory with the built programs>: tests transfers on Linux, with a USB device that device.py plays.
# Needs the usbip command and sudo. It loads the kernel module vhci_hcd, and stops what it starts.
set -u
here=$(cd "$(dirname "$0")" && pwd)
python3 "$here/device.py" &
device=$!
trap 'sudo usbip detach -p 00 >/dev/null 2>&1; kill $device' EXIT
sleep 1
sudo modprobe vhci_hcd && sudo usbip attach -r 127.0.0.1 -b 1-1 || exit 1
for _ in $(seq 50); do lsusb -d 1209:0001 >/dev/null && break; sleep 0.1; done
failed=0
for program in Transfers TransfersWrapper; do
  echo "== $program"
  sudo timeout 60 "$1/$program" || failed=1
done
exit $failed
