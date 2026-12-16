/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_LINUX_G7_SYSCALLS_H
#define _UAPI_LINUX_G7_SYSCALLS_H

#include <linux/types.h>

struct g7_procinfo {
	__s32 pid;
	__s32 tgid;
	__s32 ppid;
	__u32 uid;
	__u32 gid;
	__u64 state;
	__s64 nice;
	__u64 utime;
	__u64 stime;
	__u64 start_time;
	char comm[16];
};

struct g7_groupinfo {
	__u32 group_number;
	__u32 sched_rr_timeslice_ms;
	__u32 mem_threshold_mb;
	__u32 dev_buffer_kb;
	__u64 uptime_ms;
	char os_name[32];
	char dev_name[32];
	char members[128];
};

#endif /* _UAPI_LINUX_G7_SYSCALLS_H */
