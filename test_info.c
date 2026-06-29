// Teste da syscall extra get_info() (#1: quem gravou + quando).
//
// Uso:
//   ./test_info set <valor>   # so grava o valor (registra este processo)
//   ./test_info get           # so consulta (mostra quem gravou)
//   ./test_info               # grava 42 e consulta na sequencia
//
// Demo de estado compartilhado: rode "./test_info set 99" em um processo e
// depois "./test_info get" em OUTRO processo -> o get mostra o PID/nome do
// processo anterior (o kernel lembra quem gravou, mesmo apos ele terminar).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/syscall.h>

#define __NR_set_value 463
#define __NR_get_value 464
#define __NR_get_info  465

/* DEVE ser identica ao struct lab5_info do kernel (kernel/lab5_syscalls.c). */
struct lab5_info {
	long value;
	int  pid;
	char comm[16];
	long secs_since_set;
};

static int do_get(void)
{
	struct lab5_info info;
	if (syscall(__NR_get_info, &info) < 0) {
		printf("get_info falhou: %s\n", strerror(errno));
		return 1;
	}
	printf("valor atual = %ld\n", info.value);
	if (info.secs_since_set < 0)
		printf("  (ainda nao foi gravado por ninguem)\n");
	else
		printf("  gravado pelo pid %d (%s), ha %ld segundo(s)\n",
		       info.pid, info.comm, info.secs_since_set);
	return 0;
}

static int do_set(long v)
{
	if (syscall(__NR_set_value, v) < 0) {
		printf("set_value falhou: %s\n", strerror(errno));
		return 1;
	}
	printf("set_value(%ld) por este processo (pid %d)\n", v, getpid());
	return 0;
}

int main(int argc, char **argv)
{
	const char *mode = (argc > 1) ? argv[1] : "all";

	if (strcmp(mode, "get") == 0)
		return do_get();

	if (strcmp(mode, "set") == 0)
		return do_set((argc > 2) ? atol(argv[2]) : 42);

	/* modo "all": grava e consulta */
	if (do_set((argc > 1) ? atol(argv[1]) : 42))
		return 1;
	return do_get();
}
