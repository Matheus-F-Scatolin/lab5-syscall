#!/bin/bash
# Shell interativo no kernel customizado (para gravar o video ao vivo).
# Bootado com init=/lab5_shell.sh
mount -t proc proc /proc 2>/dev/null
mount -t sysfs sys /sys 2>/dev/null
mount -t devtmpfs dev /dev 2>/dev/null
echo
echo "================ Kernel customizado (Lab 5) — shell ================"
echo "Comandos para demonstrar:"
echo "  uname -a                      # nome customizado do kernel (Lab 4)"
echo "  dmesg | grep -i lab5          # printk de boot + logs das syscalls"
echo "  cat /root/test_syscalls.c     # codigo do teste (usa syscall())"
echo "  /root/test_syscalls 1234      # roda o teste das syscalls (Lab 5)"
echo "Para desligar a VM:  echo o > /proc/sysrq-trigger"
echo "==================================================================="
echo
export PS1='lab5# '
exec /bin/bash
