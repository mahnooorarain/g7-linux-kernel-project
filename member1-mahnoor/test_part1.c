#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <linux/types.h>

#define SYS_g7_procinfo  463
#define SYS_g7_groupinfo 464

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

int main(void)
{
	struct g7_procinfo pinfo;
	struct g7_groupinfo ginfo;
	long ret;

	memset(&pinfo, 0, sizeof(pinfo));
	memset(&ginfo, 0, sizeof(ginfo));

	printf("=== Testing syscall %d (g7_procinfo) ===\n", SYS_g7_procinfo);
	ret = syscall(SYS_g7_procinfo, &pinfo);
	if (ret < 0) {
		perror("syscall(SYS_g7_procinfo)");
		return 1;
	}
	printf("pid=%d (getpid=%d), tgid=%d, ppid=%d (getppid=%d)\n",
	       pinfo.pid, getpid(), pinfo.tgid, pinfo.ppid, getppid());
	printf("uid=%u, gid=%u, state=%llu, nice=%lld, comm=%s\n",
	       pinfo.uid, pinfo.gid,
	       (unsigned long long)pinfo.state,
	       (long long)pinfo.nice, pinfo.comm);
	printf("utime=%llu, stime=%llu, start_time=%llu\n",
	       (unsigned long long)pinfo.utime,
	       (unsigned long long)pinfo.stime,
	       (unsigned long long)pinfo.start_time);

	printf("\n=== Testing syscall %d (g7_groupinfo) ===\n", SYS_g7_groupinfo);
	ret = syscall(SYS_g7_groupinfo, &ginfo);
	if (ret < 0) {
		perror("syscall(SYS_g7_groupinfo)");
		return 1;
	}
	printf("OS Name       : %s\n", ginfo.os_name);
	printf("Group Number  : %u\n", ginfo.group_number);
	printf("Members       : %s\n", ginfo.members);
	printf("SCHED_RR slice: %u ms\n", ginfo.sched_rr_timeslice_ms);
	printf("Mem threshold : %u MB\n", ginfo.mem_threshold_mb);
	printf("Device / buf  : %s (%u KB)\n", ginfo.dev_name, ginfo.dev_buffer_kb);
	printf("Boot uptime   : %llu ms\n", (unsigned long long)ginfo.uptime_ms);

	printf("\n=== Negative / error-handling checks ===\n");
	errno = 0;
	ret = syscall(SYS_g7_procinfo, NULL);
	printf("g7_procinfo(NULL)  -> ret=%ld errno=%d (%s)\n", ret, errno, strerror(errno));
	errno = 0;
	ret = syscall(SYS_g7_groupinfo, NULL);
	printf("g7_groupinfo(NULL) -> ret=%ld errno=%d (%s)\n", ret, errno, strerror(errno));
	errno = 0;
	ret = syscall(SYS_g7_procinfo, (void *)0xdeadbeefUL);
	printf("g7_procinfo(bad)   -> ret=%ld errno=%d (%s)\n", ret, errno, strerror(errno));

	return 0;
}
