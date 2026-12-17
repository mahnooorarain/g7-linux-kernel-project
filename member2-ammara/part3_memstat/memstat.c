// SPDX-License-Identifier: GPL-2.0
/*
 * Group 7 (mazora) - Part 3: Memory Management Module (/proc/memstat_g7)
 * Author: Ammara Aslam (242750)
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/mm.h>
#include <linux/mmzone.h>
#include <linux/sched.h>
#include <linux/sched/mm.h>
#include <linux/sched/task.h>
#include <linux/pid.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define PROC_NAME "memstat_g7"
#define G7_GROUP_NUM 7
#define G7_MEM_THRESHOLD_MB (64 + 8 * (G7_GROUP_NUM % 5)) /* 80 MB */
#define G7_MEM_THRESHOLD_BYTES ((unsigned long)G7_MEM_THRESHOLD_MB * 1024UL * 1024UL)

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ammara Aslam (242750) - Group 7 mazora");
MODULE_DESCRIPTION("Part 3: /proc/memstat_g7 memory statistics & threshold monitor");
MODULE_VERSION("1.0");

static DEFINE_MUTEX(memstat_lock);
static pid_t target_pid = -1;

static int memstat_proc_show(struct seq_file *m, void *v)
{
	struct sysinfo si;
	unsigned long total_ram_kb, free_ram_kb;
	pid_t pid_snap;

	si_meminfo(&si);
	total_ram_kb = (si.totalram * PAGE_SIZE) >> 10;
	free_ram_kb = (si.freeram * PAGE_SIZE) >> 10;

	seq_puts(m, "=== Mazora OS (Group 7) - Memory Statistics (/proc/memstat_g7) ===\n");
	seq_printf(m, "Total RAM        : %lu pages (%lu KB / %lu MB)\n",
		   si.totalram, total_ram_kb, total_ram_kb >> 10);
	seq_printf(m, "Free RAM         : %lu pages (%lu KB / %lu MB)\n",
		   si.freeram, free_ram_kb, free_ram_kb >> 10);
	seq_printf(m, "Memory Threshold : %d MB per process\n", G7_MEM_THRESHOLD_MB);

	mutex_lock(&memstat_lock);
	pid_snap = target_pid;
	mutex_unlock(&memstat_lock);

	if (pid_snap <= 0) {
		seq_puts(m, "\nTarget PID       : (none set — echo <pid> > /proc/memstat_g7)\n");
		return 0;
	}

	{
		struct pid *pid_struct;
		struct task_struct *task = NULL;
		struct mm_struct *mm = NULL;
		unsigned long vm_pages = 0, rss_pages = 0;
		unsigned long vm_kb = 0, rss_kb = 0, rss_bytes = 0;
		unsigned long min_flt = 0, maj_flt = 0;
		char comm[TASK_COMM_LEN];

		pid_struct = find_get_pid(pid_snap);
		if (!pid_struct) {
			seq_printf(m, "\nTarget PID %d    : process not found\n", pid_snap);
			return 0;
		}

		task = get_pid_task(pid_struct, PIDTYPE_PID);
		put_pid(pid_struct);
		if (!task) {
			seq_printf(m, "\nTarget PID %d    : task exited\n", pid_snap);
			return 0;
		}

		get_task_comm(comm, task);
		min_flt = task->min_flt;
		maj_flt = task->maj_flt;

		mm = get_task_mm(task);
		if (mm) {
			mmap_read_lock(mm);
			vm_pages = mm->total_vm;
			rss_pages = get_mm_rss(mm);
			mmap_read_unlock(mm);
			mmput(mm);
		}
		put_task_struct(task);

		vm_kb = (vm_pages * PAGE_SIZE) >> 10;
		rss_kb = (rss_pages * PAGE_SIZE) >> 10;
		rss_bytes = rss_pages * PAGE_SIZE;

		seq_printf(m, "\n--- Process Statistics (PID %d: %s) ---\n", pid_snap, comm);
		seq_printf(m, "Virtual Size     : %lu pages (%lu KB / %lu MB)\n",
			   vm_pages, vm_kb, vm_kb >> 10);
		seq_printf(m, "Resident Pages   : %lu pages (%lu KB / %lu MB)\n",
			   rss_pages, rss_kb, rss_kb >> 10);
		seq_printf(m, "Minor Page Faults: %lu\n", min_flt);
		seq_printf(m, "Major Page Faults: %lu\n", maj_flt);

		if (rss_bytes > G7_MEM_THRESHOLD_BYTES) {
			seq_printf(m, "Threshold Status : EXCEEDED (%lu MB > %d MB)\n",
				   rss_kb >> 10, G7_MEM_THRESHOLD_MB);
			pr_warn("memstat_g7: WARNING! Process %s (PID %d) exceeded Group 7 memory threshold (%lu MB > %d MB)\n",
				comm, pid_snap, rss_kb >> 10, G7_MEM_THRESHOLD_MB);
		} else {
			seq_printf(m, "Threshold Status : OK (%lu MB <= %d MB)\n",
				   rss_kb >> 10, G7_MEM_THRESHOLD_MB);
		}
	}

	return 0;
}

static int memstat_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, memstat_proc_show, NULL);
}

static ssize_t memstat_proc_write(struct file *file, const char __user *ubuf,
				  size_t count, loff_t *ppos)
{
	char kbuf[32];
	size_t len;
	int pid_val;
	struct pid *pid_struct;
	struct task_struct *task;

	if (count == 0)
		return -EINVAL;

	len = min(count, sizeof(kbuf) - 1);
	if (copy_from_user(kbuf, ubuf, len))
		return -EFAULT;
	kbuf[len] = '\0';

	if (kstrtoint(strim(kbuf), 10, &pid_val) || pid_val <= 0)
		return -EINVAL;

	pid_struct = find_get_pid(pid_val);
	if (!pid_struct)
		return -ESRCH;

	task = get_pid_task(pid_struct, PIDTYPE_PID);
	put_pid(pid_struct);
	if (!task)
		return -ESRCH;

	/* Check threshold immediately upon monitoring a PID too */
	{
		struct mm_struct *mm = get_task_mm(task);
		if (mm) {
			unsigned long rss_bytes;
			mmap_read_lock(mm);
			rss_bytes = get_mm_rss(mm) * PAGE_SIZE;
			mmap_read_unlock(mm);
			mmput(mm);
			if (rss_bytes > G7_MEM_THRESHOLD_BYTES) {
				pr_warn("memstat_g7: WARNING! Process %s (PID %d) exceeded Group 7 memory threshold (%lu MB > %d MB)\n",
					task->comm, pid_val,
					rss_bytes >> 20, G7_MEM_THRESHOLD_MB);
			}
		}
	}
	put_task_struct(task);

	mutex_lock(&memstat_lock);
	target_pid = pid_val;
	mutex_unlock(&memstat_lock);

	return count;
}

static const struct proc_ops memstat_proc_ops = {
	.proc_open    = memstat_proc_open,
	.proc_read    = seq_read,
	.proc_write   = memstat_proc_write,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};

static int __init memstat_init(void)
{
	struct proc_dir_entry *entry;

	entry = proc_create(PROC_NAME, 0666, NULL, &memstat_proc_ops);
	if (!entry) {
		pr_err("memstat_g7: failed to create /proc/%s\n", PROC_NAME);
		return -ENOMEM;
	}

	pr_info("memstat_g7: loaded (/proc/%s created, Group 7 threshold = %d MB)\n",
		PROC_NAME, G7_MEM_THRESHOLD_MB);
	return 0;
}

static void __exit memstat_exit(void)
{
	remove_proc_entry(PROC_NAME, NULL);
	pr_info("memstat_g7: unloaded (/proc/%s removed)\n", PROC_NAME);
}

module_init(memstat_init);
module_exit(memstat_exit);
