# PumpGuard — a hard-real-time infusion-pump safety supervisor for QNX 8.0

> Built and run on **QNX SDP 8.0.0** (qcc 12.2.0) on a **QEMU x86_64** target. `docs/STATUS.md` lists exactly what was verified, with logs in `docs/proof/`.

Category: Robotics & Medical (also targeting "Best use of QNX-specific Technologies").

A simulated infusion-pump controller split the QNX way:

* `pumpd` — a **resource manager** (`/dev/pump`) any process can talk to with plain `open/read/write`.
  A SCHED_FIFO control thread is woken every 1 ms by a **timer pulse** over a private **channel**;
  the client-facing resmgr thread runs at lower priority so I/O cannot delay a tick.
* `core/pumpcore.c` — portable fail-safe logic: rate ceiling, occlusion detection (N consecutive
  over-pressure ticks), control-deadline monitor; any fault forces rate to 0 and latches an ALARM.
* `jitter_probe` — same-source wake-up jitter probe for QNX vs Linux comparison under CPU load.
* `host/jitter_report.py` — host tool to tabulate/plot results.

## Build / run
**Versions:** QNX SDP **8.0.0** (QNX Everywhere), toolchain **qcc 12.2.0** (`gcc_ntox86_64`; `gcc_ntoaarch64le` also builds), target **QEMU x86_64** running a `mkqnximage` QNX 8.0.0 image (QEMU 10.0 on Linux, KVM with `-cpu Haswell`).

1. Install QNX SDP 8.0 on an x86_64 Linux host (free via https://qnx.software/en/developers/get-started/qnx-everywhere) and `source ~/qnx/qnx800/qnxsdp-env.sh`.
2. Build: `make -f qnx/Makefile.qcc` (x86_64, output in `build-x86_64/`) or `make -f qnx/Makefile.qcc ARCH=aarch64le` (cross-compiled only, not run).
3. Build the QNX image once (needs an ssh key; `ssh-keygen -q -t ed25519 -N '' -f ~/.ssh/qnx_ed25519`):
   `mkdir qnximage && cd qnximage && mkqnximage --type=qemu --arch=x86_64 --ssh-ident=$HOME/.ssh/qnx_ed25519.pub --hostname=pumpguard --data-size=200 --noprompt --build`
4. Start the image: `scripts/start_qemu.sh [path-to-qnximage]` (user-mode networking, guest ssh on `localhost:2222`; set `QEMU_ACCEL="--cpu max"` to run without KVM). Wait for `Startup complete`.
5. Deploy and run the demo (second terminal): `scripts/run_qemu_demo.sh` - copies `pumpd`, `pumpctl`, `jitter_probe` to the guest, starts `pumpd`, runs rate/start/over-pressure/clear and two `jitter_probe` runs. Logs go to `results/`.
   Manual control: `ssh -p 2222 -i ~/.ssh/qnx_ed25519 root@localhost`, then `./pumpd &`, `./pumpctl rate 100`, `./pumpctl start`, `./pumpctl pressure 200` (expect `state=ALARM alarm=OCCLUSION rate_mlh=0`), `./pumpctl clear`.

**Observed on QNX 8.0.0 / QEMU** (see `docs/proof/`): `/dev/pump` appears, state goes IDLE -> RUNNING with `misses=0`, over-pressure latches `ALARM/OCCLUSION` and forces rate 0, `clear` returns to IDLE, `jitter_probe` runs.

**Jitter caveat:** QEMU here runs on a nested-virtualised cloud VM, so the jitter figures describe that emulation environment, not bare-metal QNX. They must not be read as evidence that QNX is better or worse than Linux. A fair comparison needs real hardware. This is a simulated pump for demonstration only, not a medical device.

Host unit tests (no QNX needed): `gcc -std=c11 -o tests/test_core tests/test_core.c core/pumpcore.c && ./tests/test_core`

## License
Apache-2.0 (see LICENSE).
