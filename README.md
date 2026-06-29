# Lab 5: Chamadas de Sistema (syscalls) no Kernel Linux

Implementação de chamadas de sistema customizadas no kernel Linux que fazem
**get/set de uma variável mantida no kernel**, com programas de teste em espaço
de usuário usando `syscall()`. Além do mínimo (get/set), há um **extra**: uma
syscall que rastreia **quem** gravou o valor e **quando**.

- **Kernel:** Linux **v6.12** (LTS), arquitetura **arm64 (aarch64)**
- **Host:** macOS (Apple Silicon) → VM Linux (Lima/QEMU) → kernel customizado em QEMU
- **Syscalls:** `set_value` (nº **463**), `get_value` (nº **464**), `get_info` (nº **465**, extra)

Integrantes do grupo:
  - Matheus Ferracciú Scatolin RA 252099
  - Adriano Ribeiro Franulovic Campos RA 173253
  - Tiago Perrupato Antunes RA 194058


---

## 1. Objetivo das chamadas

Manter uma **variável inteira global no espaço do kernel** que pode ser lida e
escrita por **qualquer processo de usuário**, funcionando como um "registrador"
compartilhado mantido pelo kernel (visível por todos os processos):

| Syscall | Nº | Assinatura | O que faz |
|---|---|---|---|
| `set_value` | 463 | `long set_value(long val)` | Grava `val` na variável global do kernel |
| `get_value` | 464 | `long get_value(long __user *out)` | Copia o valor atual para `*out` (via `copy_to_user`) |
| `get_info` | 465 | `long get_info(struct lab5_info __user *info)` | Devolve um struct com o valor + **quem** gravou (PID e nome do processo) + **há quantos segundos** |

Isso exercita o conceito central do laboratório: a **transição usuário ↔ kernel**.
O `set` recebe um escalar por registrador; o `get` devolve o dado com
`copy_to_user`, demonstrando o acesso seguro à memória do espaço de usuário.

### Extra: rastreamento de autor e tempo (`get_info`)

Além do mínimo, o `set_value` também registra `current->pid` e `current->comm`
(o PID e o nome do processo que chamou) e o instante (`jiffies`). A syscall
`get_info` devolve tudo em um `struct lab5_info` via `copy_to_user`. Isso
demonstra o **acesso ao contexto do processo corrente dentro do kernel** e prova,
na prática, que o estado é **compartilhado**: um processo grava e outro processo
(PID diferente) lê quem foi o autor, mesmo depois que o autor já terminou.

Implementação: [`kernel/lab5_syscalls.c`](kernel/lab5_syscalls.c) ·
Testes: [`test_syscalls.c`](test_syscalls.c) (básico) e [`test_info.c`](test_info.c) (extra)

---

## 2. Adaptação importante: tutorial x86 → arm64

O tutorial do LKCamp assume **x86_64**, mas o ambiente aqui é **arm64**. A
diferença principal está em **como o número da syscall é registrado**:

| | Tutorial (x86_64) | Este projeto (arm64, v6.12) |
|---|---|---|
| Tabela de syscalls | edita `arch/x86/entry/syscalls/syscall_64.tbl` | edita **`scripts/syscall.tbl`** (tabela unificada) |
| Números `__NR_*` | edita à mão `include/uapi/asm-generic/unistd.h` e `__NR_syscalls` | **gerados automaticamente** a partir de `scripts/syscall.tbl` |
| Imagem do kernel | `arch/x86/boot/bzImage` | `arch/arm64/boot/Image` |
| Emulador | `qemu-system-x86_64` | `qemu-system-aarch64 -M virt` |
| Console serial | `ttyS0` | `ttyAMA0` (UART PL011) |

No arm64 v6.12, `arch/arm64/tools/syscall_64.tbl` é um **symlink** para
`scripts/syscall.tbl`, e `arch/arm64/kernel/Makefile.syscalls` faz a geração dos
headers (`unistd_64.h`) e da `sys_call_table`. Por isso **basta adicionar as
linhas em `scripts/syscall.tbl`**, não é preciso mexer em `__NR_syscalls`.

---

## 3. Arquivos modificados

Diff completo em [`kernel/changes.diff`](kernel/changes.diff). Resumo:

| Arquivo | Mudança |
|---|---|
| `scripts/syscall.tbl` | + números 463 `set_value`, 464 `get_value`, 465 `get_info` |
| `include/linux/syscalls.h` | + protótipos `sys_set_value` / `sys_get_value` / `sys_get_info` |
| `kernel/sys_ni.c` | + `COND_SYSCALL(...)` para as 3 syscalls (stubs) |
| `kernel/Makefile` | + `obj-y += lab5_syscalls.o` |
| `kernel/lab5_syscalls.c` | **(novo)** implementação com `SYSCALL_DEFINE1` |
| `init/main.c` | + `pr_info(...)` no boot: **Lab 4, passo 3.1** |

> O nome customizado do kernel (**Lab 4, passo 3.2**) foi setado via
> `CONFIG_LOCALVERSION="-lab5-matheus"`.

---

## 4. Como reproduzir (do zero, em um host arm64)

Dentro de uma máquina/VM Linux arm64 com as dependências instaladas
(`build-essential flex bison libssl-dev libelf-dev bc dwarves qemu-system-arm debootstrap`):

```bash
# 1) Fonte do kernel
git clone --depth=1 --branch v6.12 https://github.com/torvalds/linux.git
cd linux

# 2) Aplicar as alterações deste repo (ver kernel/changes.diff e kernel/lab5_syscalls.c)
#    - copie kernel/lab5_syscalls.c para kernel/
#    - aplique o diff:  git apply ../changes.diff

# 3) Configurar
make defconfig
./scripts/config --set-str CONFIG_LOCALVERSION "-lab5-matheus"
./scripts/config -d LOCALVERSION_AUTO -e EXT4_FS -e VIRTIO_BLK -e VIRTIO_PCI -e VIRTIO_MMIO
make olddefconfig

# 4) Compilar (somente a Image)
make -j$(nproc) LOCALVERSION= Image   # -> arch/arm64/boot/Image (sem sufixo -dirty)
```

Rootfs (Debian) em um disco `my_disk.raw` (uma vez):

```bash
truncate -s 4G my_disk.raw && mkfs.ext4 -F my_disk.raw
mkdir -p mnt && sudo mount -o loop my_disk.raw mnt
sudo debootstrap --arch=arm64 bookworm mnt http://deb.debian.org/debian/
echo 'root:root' | sudo chroot mnt chpasswd
# compile os testes (estáticos) e copie para o rootfs:
gcc -static -O2 -o test_syscalls test_syscalls.c
gcc -static -O2 -o test_info test_info.c
sudo cp test_syscalls test_info mnt/root/ && sudo cp scripts/lab5_init.sh mnt/ && sudo chmod +x mnt/lab5_init.sh
sudo umount mnt
```

Rodar o kernel customizado no QEMU:

```bash
qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 2048 -nographic -no-reboot \
  -kernel linux/arch/arm64/boot/Image \
  -drive file=my_disk.raw,format=raw,if=virtio \
  -append "root=/dev/vda rw console=ttyAMA0 init=/lab5_init.sh"
```

> `init=/lab5_init.sh` roda a demo automática ([`scripts/lab5_init.sh`](scripts/lab5_init.sh)).
> Para um shell interativo, troque por `init=/bin/bash`.

---

## 5. Resultado (verificado)

Saída completa do boot em [`evidence/boot_demo.log`](evidence/boot_demo.log). Destaques:

```
# Lab 4: nome customizado:
Linux (none) 6.12.0-lab5-matheus #3 SMP PREEMPT ... aarch64 GNU/Linux

# Lab 4: printk no boot:
[    0.476878] lab5: ##### kernel customizado (Matheus) carregado #####

# Lab 5 (básico): set/get via syscall():
[    0.708723] lab5: set_value(1234) por pid=74 (test_syscalls)
set_value(1234) -> ok (ret=0)
[    0.709889] lab5: get_value() -> 1234
get_value() -> 1234 (ret=0)
OK: valor lido confere com o valor escrito.

# Extra #1: get_info (quem gravou + quando), entre processos diferentes:
set_value(99) por este processo (pid 75)
[    3.739981] lab5: get_info() -> valor=99, pid=75 (test_info), ha 3 s
valor atual = 99
  gravado pelo pid 75 (test_info), ha 3 segundo(s)
```

> O nome `-lab5-matheus` (definido via `CONFIG_LOCALVERSION`) comprova o kernel
> customizado. Compilamos com `LOCALVERSION=` para o `uname` não receber o sufixo
> `-dirty`, que o kernel adiciona quando há alterações não commitadas na árvore.

---

## 6. Estrutura do repositório

```
lab5-syscall/
├── README.md
├── test_syscalls.c          # teste básico get/set (usa syscall())
├── test_info.c              # teste do extra get_info (quem gravou + quando)
├── kernel/
│   ├── lab5_syscalls.c      # implementação das 3 syscalls (SYSCALL_DEFINE1)
│   └── changes.diff         # diff dos arquivos existentes modificados
├── scripts/
│   ├── lab5_init.sh         # demo automática rodada no boot do QEMU
│   ├── lab5_shell.sh        # shell interativo no kernel customizado
│   └── run_qemu.sh          # atalho para bootar (demo|shell)
├── evidence/
│   └── boot_demo.log        # saída completa do boot + testes (evidência)
└── docs/
    └── llm_interactions.md  # resumo das interações com LLM (p/ upload)
```
