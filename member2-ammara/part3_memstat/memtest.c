#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PROC_PATH "/proc/memstat_g7"
#define STEP_MB   24
#define NUM_STEPS 5
#define PAGE_SZ   4096

static int write_pid_to_proc(pid_t pid)
{
	char buf[32];
	int fd = open(PROC_PATH, O_WRONLY);
	if (fd < 0) {
		perror("open(" PROC_PATH ", O_WRONLY)");
		return -1;
	}
	int n = snprintf(buf, sizeof(buf), "%d\n", (int)pid);
	if (write(fd, buf, (size_t)n) < 0) {
		perror("write(" PROC_PATH ")");
		close(fd);
		return -1;
	}
	close(fd);
	return 0;
}

static void print_proc_memstat(const char *label)
{
	char buf[4096];
	int fd = open(PROC_PATH, O_RDONLY);
	if (fd < 0) {
		perror("open(" PROC_PATH ", O_RDONLY)");
		return;
	}
	printf("\n==================== %s ====================\n", label);
	ssize_t n;
	while ((n = read(fd, buf, sizeof(buf) - 1)) > 0) {
		buf[n] = '\0';
		fputs(buf, stdout);
	}
	close(fd);
}

int main(void)
{
	pid_t my_pid = getpid();
	void *blocks[NUM_STEPS] = {NULL};
	size_t step_bytes = (size_t)STEP_MB * 1024UL * 1024UL;

	printf("memtest (PID %d): Group 7 threshold = 80 MB\n", (int)my_pid);
	if (write_pid_to_proc(my_pid) < 0)
		return 1;

	print_proc_memstat("Step 0: Baseline (0 MB allocated)");

	for (int i = 0; i < NUM_STEPS; i++) {
		char label[128];
		void *p = mmap(NULL, step_bytes, PROT_READ | PROT_WRITE,
			       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (p == MAP_FAILED) {
			perror("mmap");
			break;
		}
		blocks[i] = p;

		/* Touch every page so physical frames are faulted in */
		volatile char *cp = (volatile char *)p;
		for (size_t off = 0; off < step_bytes; off += PAGE_SZ)
			cp[off] = (char)(i + 1);

		snprintf(label, sizeof(label),
			 "Step %d: Allocated & touched +%d MB (Total %d MB)",
			 i + 1, STEP_MB, (i + 1) * STEP_MB);
		print_proc_memstat(label);
	}

	for (int i = 0; i < NUM_STEPS; i++) {
		if (blocks[i])
			munmap(blocks[i], step_bytes);
	}

	printf("\nCheck kernel warning in dmesg with: sudo dmesg | grep memstat_g7\n");
	return 0;
}
