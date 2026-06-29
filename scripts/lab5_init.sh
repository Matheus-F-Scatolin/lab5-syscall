#!/bin/bash
# Demonstracao automatica do Lab 4 + Lab 5 (basico + extra #1).
# Roda como PID 1 quando o kernel e bootado com init=/lab5_init.sh
mount -t proc proc /proc 2>/dev/null
mount -t sysfs sys /sys 2>/dev/null

echo
echo "================= LAB4 + LAB5 DEMO (auto) ================="
echo "### uname -a (nome customizado - Lab 4):"
uname -a
echo
echo "### dmesg | grep -i lab5:"
dmesg | grep -i lab5
echo
echo "### [Lab 5 basico] set/get via syscall():"
/root/test_syscalls 1234
echo
echo "### [Extra #1] get_info: valor + quem gravou + quando"
echo "--- processo A grava 99:"
/root/test_info set 99
echo "--- (esperando 3s para mostrar o tempo passando) ---"
sleep 3
echo "--- processo B (outro PID) consulta:"
/root/test_info get
echo
echo "(repare: o get mostra o PID/nome do processo A, que ja terminou ->"
echo " o kernel guarda o estado e quem o alterou)"
echo "================= FIM DA DEMO ================="
sync
echo 1 > /proc/sys/kernel/sysrq 2>/dev/null
echo o > /proc/sysrq-trigger 2>/dev/null
poweroff -f 2>/dev/null
while true; do sleep 5; done
