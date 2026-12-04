#!/usr/bin/env bash
# DRAFT / UNTESTED: deploy to the QNX 8.0 QEMU quickstart image and run the demo.
# Prereqs: SDP 8.0 installed (~/qnx800), quickstart image unpacked, `mkqnximage --run` VM up.
# The QSTI image's ssh user/port are taken from mkqnximage output - set them below.
set -euo pipefail
QNX_HOST="${QNX_HOST:-localhost}"; QNX_PORT="${QNX_PORT:-}"; QNX_USER="${QNX_USER:-root}"
[ -n "$QNX_PORT" ] || { echo "set QNX_PORT/QNX_HOST per the mkqnximage output" >&2; exit 1; }
make -f qnx/Makefile.qcc
SSH="ssh -p $QNX_PORT $QNX_USER@$QNX_HOST"; SCP="scp -P $QNX_PORT"
$SCP build-x86_64/{pumpd,pumpctl,jitter_probe} "$QNX_USER@$QNX_HOST:/tmp/"
$SSH 'cd /tmp && (slay pumpd || true); ./pumpd & sleep 1; ./pumpctl rate 100; ./pumpctl start; sleep 2; ./pumpctl status; \
      ./pumpctl pressure 200; sleep 1; ./pumpctl status; ./pumpctl clear; ./jitter_probe -p 1000 -n 10000 > /tmp/qnx_idle.csv; \
      ./jitter_probe -p 1000 -n 10000 -l 4 > /tmp/qnx_load4.csv'
$SCP "$QNX_USER@$QNX_HOST:/tmp/qnx_*.csv" results/ 2>/dev/null || { mkdir -p results; $SCP "$QNX_USER@$QNX_HOST:/tmp/qnx_*.csv" results/; }
python3 host/jitter_report.py qnx_idle=results/qnx_idle.csv qnx_load4=results/qnx_load4.csv
