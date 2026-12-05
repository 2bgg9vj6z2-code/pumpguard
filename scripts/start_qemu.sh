#!/usr/bin/env bash
# Boot the mkqnximage QNX 8.0 x86_64 image under QEMU with user-mode networking (no bridge/root needed).
# KVM needs a Haswell CPU model (cpu host and cpu max crash/misbehave on this nested-virt box). Override with QEMU_ACCEL.
# ssh to the guest: ssh -p 2222 -i ~/.ssh/qnx_ed25519 root@localhost
cd "${1:-/workspace/contests/qnx/qnximage}"
exec qemu-system-x86_64 -nographic -smp 2 -m 1G ${QEMU_ACCEL:---enable-kvm --cpu Haswell} \
  -drive file=output/disk-qemu.vmdk,if=ide,id=drv0 -kernel output/ifs.bin \
  -netdev user,id=net0,hostfwd=tcp::2222-:22 -device virtio-net-pci,netdev=net0 \
  -object rng-random,filename=/dev/urandom,id=rng0 -device virtio-rng-pci,rng=rng0 \
  -serial mon:stdio
