#!/usr/bin/env bash
# Deploy PumpGuard to the QNX 8.0 x86_64 QEMU image (booted with scripts/start_qemu.sh) and run the demo.
# Prereqs: SDP 8.0 sourced (`source ~/qnx/qnx800/qnxsdp-env.sh`), image built with
#   mkqnximage --type=qemu --arch=x86_64 --ssh-ident=~/.ssh/qnx_ed25519.pub --noprompt --build
# and running (scripts/start_qemu.sh). Logs land in results/.
set -euo pipefail
cd "$(dirname "$0")/.."
PORT="${QNX_PORT:-2222}"; KEY="${QNX_KEY:-$HOME/.ssh/qnx_ed25519}"; mkdir -p results
O=(-i "$KEY" -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o IdentitiesOnly=yes -o BatchMode=yes -o LogLevel=ERROR)
make -f qnx/Makefile.qcc
scp -P "$PORT" "${O[@]}" build-x86_64/{pumpd,pumpctl,jitter_probe} root@localhost:/tmp/
ssh -p "$PORT" "${O[@]}" root@localhost 'cd /tmp; uname -a; slay pumpd 2>/dev/null; (./pumpd >/tmp/pumpd.log 2>&1 &); sleep 2
  pidin -p pumpd; ls -l /dev/pump
  ./pumpctl rate 100; ./pumpctl start; sleep 2; echo "== running"; ./pumpctl status
  ./pumpctl pressure 200; sleep 1; echo "== after over-pressure (expect ALARM/OCCLUSION, rate 0)"; ./pumpctl status
  ./pumpctl clear; echo "== after clear"; ./pumpctl status; ./pumpctl stop
  slay pumpd; ./jitter_probe -p 1000 -n 10000 > qnx_idle.csv; ./jitter_probe -p 1000 -n 10000 -l 4 > qnx_load4.csv' | tee results/qnx_demo.log
scp -P "$PORT" "${O[@]}" 'root@localhost:/tmp/qnx_*.csv' results/
python3 host/jitter_report.py qnx_idle=results/qnx_idle.csv qnx_load4=results/qnx_load4.csv | tee results/jitter_summary_qnx.txt
