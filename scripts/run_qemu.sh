#!/bin/bash
# Boota o kernel customizado no QEMU (rodar DENTRO da VM Lima, em ~/kernel).
#   ./run_qemu.sh demo    -> demo automatica (uname + dmesg + teste, desliga sozinho)
#   ./run_qemu.sh shell   -> shell interativo (para gravar o video ao vivo)
cd "$(dirname "$0")"
MODE="${1:-demo}"
case "$MODE" in
  shell) INIT=/lab5_shell.sh ;;
  *)     INIT=/lab5_init.sh ;;
esac
echo ">> bootando (init=$INIT). Para sair do QEMU manualmente: Ctrl-A depois X"
qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 2048 -nographic -no-reboot \
  -kernel linux/arch/arm64/boot/Image \
  -drive file=my_disk.raw,format=raw,if=virtio \
  -append "root=/dev/vda rw console=ttyAMA0 panic=1 init=$INIT"
