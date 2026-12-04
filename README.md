# PumpGuard — a hard-real-time infusion-pump safety supervisor for QNX 8.0

> **Work in progress.** See `docs/STATUS.md` for exactly what has and has not been verified on QNX.

Category: Robotics & Medical (also targeting "Best use of QNX-specific Technologies").

A simulated infusion-pump controller split the QNX way:

* `pumpd` — a **resource manager** (`/dev/pump`) any process can talk to with plain `open/read/write`.
  A SCHED_FIFO control thread is woken every 1 ms by a **timer pulse** over a private **channel**;
  the client-facing resmgr thread runs at lower priority so I/O cannot delay a tick.
* `core/pumpcore.c` — portable fail-safe logic: rate ceiling, occlusion detection (N consecutive
  over-pressure ticks), control-deadline monitor; any fault forces rate to 0 and latches an ALARM.
* `jitter_probe` — same-source wake-up jitter probe for QNX vs Linux comparison under CPU load.
* `host/jitter_report.py` — host tool to tabulate/plot results.

## Build / run (target: QNX SDP 8.0, x86_64 QEMU quickstart image)
1. Install QNX SDP 8.0 on an Ubuntu 22.04/24.04 x86_64 host (QNX Everywhere licence), `source ~/qnx800/qnxsdp-env.sh`.
2. `make -f qnx/Makefile.qcc`
3. Boot the QEMU image (`mkqnximage --run`), then `scripts/run_qemu_demo.sh`.

Host unit tests (no QNX needed): `gcc -std=c11 -o tests/test_core tests/test_core.c core/pumpcore.c && ./tests/test_core`

## License
Apache-2.0 (see LICENSE).
