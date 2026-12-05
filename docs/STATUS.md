# Status (honest build log) — updated 5 Dec 2026

| Piece | Verified how |
|---|---|
| `core/pumpcore.c` safety state machine | Host unit tests pass (`make test`) |
| `qnx/pumpd.c` (resource manager `/dev/pump` + 1 ms timer-pulse SCHED_FIFO control thread) | **Built with qcc (SDP 8.0.0, gcc 12.2.0) for x86_64 and aarch64le with no warnings; run on QNX 8.0.0 x86_64 under QEMU** (`docs/proof/`) |
| `qnx/pumpctl.c` | Same: built for both archs, run on QNX x86_64/QEMU |
| `qnx/jitter_probe.c` | Same: built for both archs, run on QNX x86_64/QEMU |
| `qnx/Makefile.qcc` | Fixed (was `-Vgcc_ntox$(ARCH)`); works for ARCH=x86_64 and ARCH=aarch64le |
| `scripts/start_qemu.sh`, `scripts/run_qemu_demo.sh` | Used end-to-end (boot image, deploy via ssh, run demo) |
| aarch64le (Raspberry Pi 5) | **Cross-compiled only; not run** (no hardware / no aarch64 image tested) |

## What was observed on QNX 8.0.0 (x86_64, QEMU 10.0, KVM Haswell model, 2 vCPU, 1 GB)
Image: `mkqnximage --type=qemu --arch=x86_64 --ssh-ident=~/.ssh/qnx_ed25519.pub --hostname=pumpguard --data-size=200 --noprompt --build`
(`uname -a` in guest: `QNX pumpguard 8.0.0 2026/10/30-09:10:05EDT x86pc x86_64`).
Demo log `docs/proof/qnx_demo_kvm.log`:
* `pumpd` runs as two threads, prio 10r (resmgr) and 10f (SCHED_FIFO control), and `/dev/pump` appears.
* `pumpctl rate 100; start` -> `state=RUNNING`, ticks advance ~1000/s, `misses=0`.
* `pumpctl pressure 200` -> `state=ALARM alarm=OCCLUSION rate_mlh=0` (fail-safe latched), `pumpctl clear` -> `state=IDLE`.
* `jitter_probe -p 1000 -n 10000` (1 ms period) idle: mean 340.7 us, p50 270.4, p99 1834.1, p99.9 5960.7, max 12953.6 us.
  With `-l 4` busy threads: mean 706.0, p50 978.5, p99 2345.8, p99.9 9738.5, max 14721.4 us. (`docs/proof/jitter_summary_qnx.txt`)

## Caveats (do not overstate)
* The guest runs in QEMU on a nested-virtualised cloud VM, so these jitter figures reflect the emulation environment,
  **not** QNX's real-time capability. A first run under pure software emulation (TCG) gave p99 ~2.2 ms / max ~7 ms idle.
  Same-source Linux numbers taken on the same VM (idle p99 ~1.5 ms) were comparable or lower, so **no claim that QNX beats Linux** can be made from this setup.
  A fair comparison needs bare metal or at least non-nested KVM.
* `-cpu host` and `-cpu max` fail under KVM on this host (kernel crash / "System behaves poorly without PCID"); `-cpu Haswell` works.
* Serial console output only; no screenshots (QEMU runs `-nographic`).
* Not yet done: demo video (<3 min, YouTube), public GitHub repo with detectable open-source licence, Devpost submission.
