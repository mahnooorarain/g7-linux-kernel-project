#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched/signal.h>
#include <linux/sched.h>
#include <linux/rcupdate.h>

#define PROC_NAME "schedinfo_g7"

/* Bonus: filters, can be changed at runtime from
 * /sys/module/schedinfo_g7/parameters/ */
static int filter_policy = -1;   /* -1 = all, 0=OTHER 1=FIFO 2=RR 3=BATCH 5=IDLE 6=DEADLINE */
static int nice_min = -20;
static int nice_max = 19;

module_param(filter_policy, int, 0644);
MODULE_PARM_DESC(filter_policy, "Show only this policy number (-1 = all)");
module_param(nice_min, int, 0644);
MODULE_PARM_DESC(nice_min, "Lowest nice value to show");
module_param(nice_max, int, 0644);
MODULE_PARM_DESC(nice_max, "Highest nice value to show");

/* Purpose: turn the policy number into a readable name */
static const char *policy_name(unsigned int p)
{
    switch (p) {
    case SCHED_NORMAL:   return "OTHER";
    case SCHED_FIFO:     return "FIFO";
    case SCHED_RR:       return "RR";
    case SCHED_BATCH:    return "BATCH";
    case SCHED_IDLE:     return "IDLE";
    case SCHED_DEADLINE: return "DEADLINE";
    default:             return "UNKNOWN";
    }
}

static int schedinfo_show(struct seq_file *m, void *v)
{
    struct task_struct *task;

    seq_printf(m, "%-7s %-16s %5s %-9s %10s %10s\n",
               "PID", "NAME", "NICE", "POLICY", "VOL_CS", "INVOL_CS");

    /* Logic: the process list can change while we read it,
     * so we hold the RCU read lock during the walk */
    rcu_read_lock();
    for_each_process(task) {
        int nice = task_nice(task);

        if (filter_policy >= 0 &&
            task->policy != (unsigned int)filter_policy)
            continue;
        if (nice < nice_min || nice > nice_max)
            continue;

        seq_printf(m, "%-7d %-16s %5d %-9s %10lu %10lu\n",
                   task_pid_nr(task), task->comm, nice,
                   policy_name(task->policy),
                   task->nvcsw, task->nivcsw);
    }
    rcu_read_unlock();

    return 0;
}

static int schedinfo_open(struct inode *inode, struct file *file)
{
    return single_open(file, schedinfo_show, NULL);
}

static const struct proc_ops schedinfo_ops = {
    .proc_open    = schedinfo_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int __init schedinfo_init(void)
{
    if (!proc_create(PROC_NAME, 0444, NULL, &schedinfo_ops)) {
        pr_err("Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }
    pr_info("Group 7 scheduling module loaded\n");
    return 0;
}

static void __exit schedinfo_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);
    pr_info("Group 7 scheduling module unloaded\n");
}

module_init(schedinfo_init);
module_exit(schedinfo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Group 7");
MODULE_DESCRIPTION("Group 7 Process Scheduling Information");
