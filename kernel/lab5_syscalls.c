// SPDX-License-Identifier: GPL-2.0
/*
 * Lab 5 - Chamadas de sistema (syscalls) customizadas.
 *
 * Objetivo (mínimo): get/set de uma variável mantida no kernel.
 * Extra (#1): a syscall get_info() devolve, além do valor, QUEM gravou
 *             (PID e nome do processo) e HÁ QUANTO TEMPO. Isso demonstra
 *             o acesso ao contexto do processo corrente (current) dentro
 *             do kernel e o uso de copy_to_user com um struct.
 *
 *   set_value(long val)              -> grava val e registra quem/quando
 *   get_value(long __user *out)      -> devolve só o valor (básico)
 *   get_info(struct lab5_info __user*)-> devolve valor + autor + tempo
 */

#include <linux/syscalls.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/sched.h>     /* current, TASK_COMM_LEN */
#include <linux/jiffies.h>   /* jiffies, HZ */
#include <linux/string.h>    /* strscpy */

/*
 * Struct devolvida por get_info(). DEVE ser idêntica à definida no
 * programa de teste em espaço de usuário (test_info.c).
 */
struct lab5_info {
	long value;                 /* valor atual */
	int  pid;                   /* PID do último processo que gravou */
	char comm[TASK_COMM_LEN];   /* nome do processo (16 bytes) */
	long secs_since_set;        /* segundos desde o último set (-1 = nunca) */
};

/* Estado global mantido no kernel */
static long          lab5_stored_value;
static int           lab5_writer_pid;
static char          lab5_writer_comm[TASK_COMM_LEN];
static unsigned long lab5_set_jiffies;
static bool          lab5_was_set;

/* SET: grava o valor e registra quem gravou (PID + nome) e quando. */
SYSCALL_DEFINE1(set_value, long, val)
{
	lab5_stored_value = val;
	lab5_writer_pid   = current->pid;
	strscpy(lab5_writer_comm, current->comm, sizeof(lab5_writer_comm));
	lab5_set_jiffies  = jiffies;
	lab5_was_set      = true;

	pr_info("lab5: set_value(%ld) por pid=%d (%s)\n",
		val, lab5_writer_pid, lab5_writer_comm);
	return 0;
}

/* GET: devolve apenas o valor (versão básica). */
SYSCALL_DEFINE1(get_value, long __user *, out)
{
	if (copy_to_user(out, &lab5_stored_value, sizeof(lab5_stored_value)))
		return -EFAULT;

	pr_info("lab5: get_value() -> %ld\n", lab5_stored_value);
	return 0;
}

/* GET_INFO: devolve valor + autor (PID/nome) + há quantos segundos. */
SYSCALL_DEFINE1(get_info, struct lab5_info __user *, info)
{
	struct lab5_info tmp;

	tmp.value = lab5_stored_value;
	tmp.pid   = lab5_writer_pid;
	strscpy(tmp.comm, lab5_writer_comm, sizeof(tmp.comm));
	tmp.secs_since_set = lab5_was_set
		? (long)((jiffies - lab5_set_jiffies) / HZ)
		: -1;

	if (copy_to_user(info, &tmp, sizeof(tmp)))
		return -EFAULT;

	pr_info("lab5: get_info() -> valor=%ld, pid=%d (%s), ha %ld s\n",
		tmp.value, tmp.pid, tmp.comm, tmp.secs_since_set);
	return 0;
}
