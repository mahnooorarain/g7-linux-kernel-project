// SPDX-License-Identifier: GPL-2.0
/*
 * Group 7 (mazora) Custom System Calls - Part 1
 */

#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/cred.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/ktime.h>
#include <uapi/linux/g7_syscalls.h>

SYSCALL_DEFINE1(g7_procinfo, struct g7_procinfo __user *, uinfo)
{
	struct g7_procinfo info;

	if (!uinfo)
		return -EINVAL;

	memset(&info, 0, sizeof(info));
	info.pid = task_pid_nr(current);
	info.tgid = task_tgid_nr(current);
	info.ppid = task_ppid_nr(current);
	info.uid = from_kuid_munged(current_user_ns(), current_uid());
	info.gid = from_kgid_munged(current_user_ns(), current_gid());
	info.state = READ_ONCE(current->__state);
	info.nice = task_nice(current);
	info.utime = current->utime;
	info.stime = current->stime;
	info.start_time = current->start_time;
	get_task_comm(info.comm, current);

	if (copy_to_user(uinfo, &info, sizeof(info)))
		return -EFAULT;

	pr_info("g7_procinfo: returned info for pid=%d comm=%s\n",
		info.pid, info.comm);
	return 0;
}

SYSCALL_DEFINE1(g7_groupinfo, struct g7_groupinfo __user *, ugroup)
{
	struct g7_groupinfo ginfo;
	const u32 g = 7;

	if (!ugroup)
		return -EINVAL;

	memset(&ginfo, 0, sizeof(ginfo));
	ginfo.group_number = g;
	ginfo.sched_rr_timeslice_ms = ((g % 4) + 1) * 50;
	ginfo.mem_threshold_mb = 64 + 8 * (g % 5);
	ginfo.dev_buffer_kb = (g % 4) + 1;
	ginfo.uptime_ms = div_u64(ktime_get_boottime_ns(), NSEC_PER_MSEC);

	strscpy(ginfo.os_name, "mazora", sizeof(ginfo.os_name));
	strscpy(ginfo.dev_name, "/dev/group7", sizeof(ginfo.dev_name));
	strscpy(ginfo.members,
		"242741 Mahnoor, 242750 Ammara Aslam, 242783 Zainab",
		sizeof(ginfo.members));

	if (copy_to_user(ugroup, &ginfo, sizeof(ginfo)))
		return -EFAULT;

	pr_info("g7_groupinfo: OS=%s Group=%u\n", ginfo.os_name, ginfo.group_number);
	return 0;
}
