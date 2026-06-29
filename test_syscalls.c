// Teste das syscalls do Lab 5 usando a funcao syscall().
//
// Compile dentro do kernel customizado (na VM QEMU) com:
//     gcc -o test_syscalls test_syscalls.c
// e rode:
//     ./test_syscalls 1234
//
// Os numeros __NR_* devem bater com os atribuidos na tabela de syscalls
// do kernel (arch/arm64/.../syscall.tbl ou unistd.h). Ajuste se necessario.

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>
#include <string.h>

#ifndef __NR_set_value
#define __NR_set_value 463   /* AJUSTAR para o numero real do kernel */
#endif
#ifndef __NR_get_value
#define __NR_get_value 464   /* AJUSTAR para o numero real do kernel */
#endif

int main(int argc, char **argv)
{
	long to_set = (argc > 1) ? atol(argv[1]) : 42;
	long got = -1;
	long ret;

	/* 1) SET: envia um valor para o kernel */
	ret = syscall(__NR_set_value, to_set);
	if (ret < 0) {
		printf("set_value falhou: %s\n", strerror(errno));
		return 1;
	}
	printf("set_value(%ld) -> ok (ret=%ld)\n", to_set, ret);

	/* 2) GET: le de volta o valor guardado no kernel */
	ret = syscall(__NR_get_value, &got);
	if (ret < 0) {
		printf("get_value falhou: %s\n", strerror(errno));
		return 1;
	}
	printf("get_value() -> %ld (ret=%ld)\n", got, ret);

	/* 3) Verificacao */
	if (got == to_set)
		printf("OK: valor lido confere com o valor escrito.\n");
	else
		printf("ERRO: escrevi %ld mas li %ld\n", to_set, got);

	return (got == to_set) ? 0 : 2;
}
