# Uso de LLM no Lab 5

**Ferramenta:** Claude (Claude Code)

Esse documento descreve como usei o LLM durante o Lab 5 e o que saiu de mais útil dessas conversas.

## Contexto

No começo eu não tinha certeza se dava pra compilar e rodar o kernel Linux no Mac ou no Windows. O Lab 4 acabou sendo feito por outro integrante do grupo, que usa Linux. A dúvida era se tinha como montar um ambiente seguro num Mac (Apple Silicon, arm64) pra fazer o Lab 5.

## O que o LLM ajudou

Primeiro ele esclareceu a questão do Mac. O kernel não compila direto no macOS, mas roda numa VM ou container Linux sem problema. A compilação em si é só o gcc, e o kernel customizado roda dentro do QEMU como convidado, sem mexer no boot, firmware ou disco do Mac.

Depois ajudou a montar o ambiente. Configuramos uma VM Linux com o Lima (driver vz, que usa a virtualização nativa da Apple): Ubuntu 24.04 arm64, 8 CPUs e 8 GB de RAM. Dentro dela instalei o toolchain pra buildar o kernel.

A parte mais importante foi perceber a diferença entre x86 e arm64. O tutorial do LKCamp é escrito pro x86_64. Olhando a árvore do kernel 6.12, vimos que no arm64 os números de syscall saem da tabela unificada scripts/syscall.tbl (puxada pelo arch/arm64/kernel/Makefile.syscalls), e que o unistd_64.h e a sys_call_table são gerados automaticamente. Ou seja, não precisa editar o arch/x86/.../syscall_64.tbl nem o __NR_syscalls na mão.

Por fim, os slides. Eu defini o que queria em cada slide e o estilo, e o LLM gerou a apresentação em HTML (apresentacao.html), com navegação, botões de copiar comando e cards de arquivo.

## O que eu fiz e entendi

Implementei o código. Entendi a ideia de syscall como a transição entre o espaço de usuário e o kernel, e o papel do copy_to_user. Também entendi por que no arm64 atual a edição certa é no scripts/syscall.tbl, e o fluxo todo: editar o código fonte, configurar, compilar, bootar no QEMU e testar com syscall().

As conversas foram todas em português, e fui fazendo aos poucos.