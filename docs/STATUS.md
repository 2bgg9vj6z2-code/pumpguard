# Status (honest build log)

| Piece | Verified how |
|---|---|
| `core/pumpcore.c` safety state machine | Host unit tests pass (`gcc ... tests/test_core.c`) |
| `qnx/jitter_probe.c` | Compiled + run on a Linux host only (smoke test). **Not yet built/run on QNX.** |
| `qnx/pumpctl.c` | Compiled on Linux host only |
| `qnx/pumpd.c` (resource manager + pulse timer) | **Not compiled anywhere.** Written from QNX 8.0 API docs; needs SDP headers |
| `qnx/Makefile.qcc`, `scripts/run_qemu_demo.sh` | **Untested drafts** |
| Anything running on QNX 8.0 / QEMU | **Not done** - needs myQNX account + QNX Everywhere licence + SDP install |

The contest requires proof the project genuinely builds/runs on QNX 8.0. Until the rows
above say "built and run on QNX SDP 8.0.x / QEMU", this is NOT submittable.
