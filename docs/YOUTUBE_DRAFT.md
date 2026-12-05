# YouTube draft (NOT uploaded)

**Title:** PumpGuard - fail-safe infusion-pump supervisor on QNX 8.0 (QNX Global Hackathon)

**Description:**
PumpGuard is a simulated infusion-pump safety supervisor for QNX 8.0, built for the QNX Global Hackathon (category: Robotics & Medical).

`pumpd` is a QNX resource manager (`/dev/pump`) with a SCHED_FIFO control thread woken every 1 ms by a timer pulse over a private channel. The portable fail-safe core enforces a rate ceiling, detects occlusion (N consecutive over-pressure ticks) and monitors control deadlines; any fault forces the rate to 0 and latches an alarm.

In this video, on a QNX SDP 8.0.0 image running in QEMU x86_64 (built with qcc 12.2.0): pumpd starts, `pumpctl rate 100` + `start` gives RUNNING with misses=0, injecting 200 kPa pressure latches ALARM/OCCLUSION and rate 0, `pumpctl clear` returns to IDLE, and `jitter_probe` runs idle and under load.

The terminal output is captured from the running QNX guest and rendered to video. QEMU runs on a nested-virtualised VM, so the jitter numbers reflect the emulation environment and are not a measure of bare-metal QNX or a QNX-vs-Linux comparison. Simulation only; not a medical device.

Source (Apache-2.0): https://github.com/2bgg9vj6z2-code/pumpguard
Built with QNX SDP 8.0 (QNX Everywhere).

**Visibility:** Public (required by the rules). **Not made for kids.** No music.
