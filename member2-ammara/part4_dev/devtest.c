#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "group_dev.h"

#define DEV_PATH "/dev/group7"
#define MSGS_PER_PROC 6

static void concurrent_writer(const char *tag, int start_pipe_rd)
{
	char go;
	/* Wait on pipe barrier so both processes start writing simultaneously */
	if (read(start_pipe_rd, &go, 1) < 0)
		exit(1);
	close(start_pipe_rd);

	int fd = open(DEV_PATH, O_WRONLY);
	if (fd < 0) {
		perror("child open");
		exit(1);
	}

	for (int i = 1; i <= MSGS_PER_PROC; i++) {
		char msg[64];
		int len = snprintf(msg, sizeof(msg), "[%s PID=%d] message #%d\n",
				   tag, (int)getpid(), i);
		ssize_t w = write(fd, msg, (size_t)len);
		if (w < 0) {
			perror("child write");
			close(fd);
			exit(1);
		}
		usleep(1000);
	}

	close(fd);
	exit(0);
}

int main(void)
{
	int fd, cnt = -1;
	int pipeA[2], pipeB[2];
	char buf[G7_BUF_SIZE + 1];

	fd = open(DEV_PATH, O_RDWR);
	if (fd < 0) {
		perror("open(" DEV_PATH ")");
		return 1;
	}

	/* 1. Clear buffer before test */
	if (ioctl(fd, G7_IOCTL_CLEAR) < 0) {
		perror("ioctl(G7_IOCTL_CLEAR)");
		close(fd);
		return 1;
	}
	if (ioctl(fd, G7_IOCTL_GET_COUNT, &cnt) < 0) {
		perror("ioctl(G7_IOCTL_GET_COUNT)");
		close(fd);
		return 1;
	}
	printf("=== Step 1: Cleared %s -> byte count = %d (max %d bytes) ===\n",
	       DEV_PATH, cnt, G7_BUF_SIZE);
	fflush(stdout);

	/* 2. Spawn two concurrent writer processes */
	if (pipe(pipeA) < 0 || pipe(pipeB) < 0) {
		perror("pipe");
		close(fd);
		return 1;
	}

	pid_t p1 = fork();
	if (p1 == 0) {
		close(pipeA[1]);
		close(pipeB[0]);
		close(pipeB[1]);
		close(fd);
		concurrent_writer("PROC-A", pipeA[0]);
	}

	pid_t p2 = fork();
	if (p2 == 0) {
		close(pipeB[1]);
		close(pipeA[0]);
		close(pipeA[1]);
		close(fd);
		concurrent_writer("PROC-B", pipeB[0]);
	}

	close(pipeA[0]);
	close(pipeB[0]);
	printf("=== Step 2: Releasing PROC-A (PID %d) & PROC-B (PID %d) concurrently ===\n",
	       (int)p1, (int)p2);
	if (write(pipeA[1], "1", 1) != 1 || write(pipeB[1], "1", 1) != 1) {
		perror("pipe write");
	}
	close(pipeA[1]);
	close(pipeB[1]);

	waitpid(p1, NULL, 0);
	waitpid(p2, NULL, 0);

	/* 3. Check ioctl byte count and read buffer back */
	if (ioctl(fd, G7_IOCTL_GET_COUNT, &cnt) < 0) {
		perror("ioctl(G7_IOCTL_GET_COUNT)");
		close(fd);
		return 1;
	}
	printf("=== Step 3: After concurrent writes, ioctl byte count = %d ===\n", cnt);

	lseek(fd, 0, SEEK_SET);
	ssize_t n = read(fd, buf, G7_BUF_SIZE);
	if (n < 0) {
		perror("read(" DEV_PATH ")");
		close(fd);
		return 1;
	}
	buf[n] = '\0';
	printf("=== Step 4: Read %zd bytes from %s ===\n%s", n, DEV_PATH, buf);

	/* 4. Clear buffer via ioctl and verify count is 0 */
	if (ioctl(fd, G7_IOCTL_CLEAR) < 0) {
		perror("ioctl(G7_IOCTL_CLEAR)");
		close(fd);
		return 1;
	}
	if (ioctl(fd, G7_IOCTL_GET_COUNT, &cnt) < 0) {
		perror("ioctl(G7_IOCTL_GET_COUNT)");
		close(fd);
		return 1;
	}
	printf("=== Step 5: After G7_IOCTL_CLEAR, ioctl byte count = %d ===\n", cnt);

	close(fd);
	return 0;
}
