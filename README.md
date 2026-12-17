# Mazora OS — Group 7 Linux Kernel Project

OS Lab Final Semester Project (CLO-2, C3, GA4): **Design, Customization and Recompilation of the Linux Kernel**.

- **OS Name:** `mazora`
- **Group Number:** `7` (`G7`)
- **Base Kernel:** Linux `6.12.121` (`kernel.org`)
- **Target Kernel Release (`uname -r`):** `6.12.121-G7-mazora`

---

## Group Members

| Roll Number | Name | Area / Part |
|---|---|---|
| `242741` | Mahnoor | **Part 1** — Kernel build and system calls |
| `242750` | Ammara Aslam | **Part 3** — Memory management & **Part 4** — Device driver and I/O |
| `242783` | Zainab | **Part 2** — Process scheduler |

---

## Group 7 (`G7`) Parameters

| Customization | Rule / Value |
|---|---|
| Kernel version string (`uname -r`) | `6.12.121-G7-mazora` (ends with `-G7-mazora`) |
| Boot banner (`dmesg`) | Displays OS name `mazora`, Group `7 (G7)`, and roll numbers `242741`, `242750`, `242783` |
| `SCHED_RR` time slice | `((7 mod 4) + 1) × 50 = 200 ms` |
| Memory threshold | `64 + 8 × (7 mod 5) = 80 MB` per process |
| Character device & buffer | `/dev/group7` with `((7 mod 4) + 1) = 4 KB` buffer |

---

## Part 1 — Kernel Build & Custom System Calls (Member 1: `242741` Mahnoor)

### Implemented Changes

1. **Custom Kernel Version String** ([`Makefile`](member1-mahnoor/changed_files/Makefile))
   - Set `EXTRAVERSION = -G7-mazora` so `uname -r` outputs `6.12.121-G7-mazora`.
2. **Group Boot Banner** ([`init/main.c`](member1-mahnoor/changed_files/init/main.c))
   - Added `printk(KERN_INFO ...)` statements in `start_kernel()` right after `linux_banner` to print the OS name (`mazora`), group number (`7`), and all group members' roll numbers and names in `dmesg`.
3. **Two Custom System Calls** ([`kernel/g7_syscalls.c`](member1-mahnoor/changed_files/kernel/g7_syscalls.c), [`include/uapi/linux/g7_syscalls.h`](member1-mahnoor/changed_files/include/uapi/linux/g7_syscalls.h))
   - **`463` — `sys_g7_procinfo(struct g7_procinfo __user *uinfo)`**: Copies calling process metadata (`pid`, `tgid`, `ppid`, `uid`, `gid`, `state`, `nice`, `utime`, `stime`, `start_time`, `comm`) to user space via `copy_to_user()`, validating pointers (`-EINVAL` for `NULL`, `-EFAULT` for invalid user addresses).
   - **`464` — `sys_g7_groupinfo(struct g7_groupinfo __user *ugroup)`**: Copies Group 7 (`mazora`) customization metadata (`group_number`, `os_name`, `members`, `sched_rr_timeslice_ms`, `mem_threshold_mb`, `dev_name`, `dev_buffer_kb`, `uptime_ms`) to user space via `copy_to_user()`.
   - Registered in [`arch/x86/entry/syscalls/syscall_64.tbl`](member1-mahnoor/changed_files/arch/x86/entry/syscalls/syscall_64.tbl), declared in [`include/linux/syscalls.h`](member1-mahnoor/changed_files/include/linux/syscalls.h), and built via [`kernel/Makefile`](member1-mahnoor/changed_files/kernel/Makefile).
4. **User-Space Verification Program** ([`test_part1.c`](member1-mahnoor/test_part1.c))
   - Invokes both syscalls directly via `syscall(463, ...)` and `syscall(464, ...)` and verifies `-EINVAL` / `-EFAULT` error handling.

---

## Ubuntu Terminal Output & Verification

### `uname -r`, `dmesg` Boot Banner, and `test_part1` Output

![Ubuntu Terminal — uname -r, dmesg Boot Banner, and Syscall Test](member1-mahnoor/screenshots/part1_uname_banner_test.png)

### Kernel Boot Banner in `dmesg`

![dmesg Boot Banner Output](member1-mahnoor/screenshots/part1_dmesg_banner.png)

### Custom System Calls (`463` & `464`) Test Output

![Custom Syscalls Test Output](member1-mahnoor/screenshots/part1_syscalls_test.png)

---

## Part 3 — Memory Management (`member2-ammara/part3_memstat/`)

- **`memstat.c` / `memstat.ko`:** Loadable kernel module creating `/proc/memstat_g7`. Reports Total/Free RAM and, for a PID written to it, virtual memory size, resident pages, minor/major page faults, and logs a `pr_warn` kernel warning when resident memory exceeds `80 MB`.
- **`memtest.c`:** Allocates and touches memory in `24 MB` steps (`0` → `120 MB`), showing all memory metrics change and triggering the `80 MB` warning in `dmesg`.

![Part 3 Output — /proc/memstat_g7 & memtest](member2-ammara/screenshots/part3_memstat_terminal.png)

---

## Part 4 — Device Driver and I/O (`member2-ammara/part4_dev/`)

- **`group_dev.c` / `group_dev.h` / `group_dev.ko`:** Character device driver creating `/dev/group7` supporting `open`, `release`, `read`, `write`, a mutex-protected `4 KB` internal buffer, and `ioctl` commands (`G7_IOCTL_CLEAR` and `G7_IOCTL_GET_COUNT`).
- **`devtest.c`:** Spawns two concurrent processes (`fork()`) writing simultaneously to `/dev/group7`, proving mutex safety, `ioctl` byte count, `read()`, and buffer clearing.

![Part 4 Output — /dev/group7 & devtest](member2-ammara/screenshots/part4_dev_terminal.png)

---

---

## Quick Build & Test Steps (Ubuntu VM)

```bash
# 1. Configure & compile kernel
make localmodconfig
scripts/config --disable CONFIG_SYSTEM_TRUSTED_KEYS --disable CONFIG_SYSTEM_REVOCATION_KEYS
make -j$(nproc)
sudo make modules_install install
sudo update-grub && sudo reboot

# 2. Verify after reboot
uname -r
sudo dmesg | grep -E "mazora|242741"
gcc -Wall -Wextra -O2 member1-mahnoor/test_part1.c -o test_part1 && ./test_part1
```

---

## Repository Structure (Branch `part-1`)

- [`member1-mahnoor/changed_files/`](member1-mahnoor/changed_files/) — Modified and new Linux `6.12.121` kernel source files (`Makefile`, `init/main.c`, `arch/x86/entry/syscalls/syscall_64.tbl`, `include/linux/syscalls.h`, `include/uapi/linux/g7_syscalls.h`, `kernel/Makefile`, `kernel/g7_syscalls.c`)
- [`member1-mahnoor/group7_part1.patch`](member1-mahnoor/group7_part1.patch) — Unified `git diff` against pristine Linux `6.12.121`
- [`member1-mahnoor/test_part1.c`](member1-mahnoor/test_part1.c) — User-space test program using `syscall()`
- [`member1-mahnoor/test_log.txt`](member1-mahnoor/test_log.txt) — Captured `uname -r`, `dmesg`, and `test_part1` execution output
- [`member1-mahnoor/screenshots/`](member1-mahnoor/screenshots/) — Ubuntu terminal screenshots of `uname -r`, boot banner, and syscall verification
- [`BUILDLOG.md`](BUILDLOG.md) — Chronological commands run, errors encountered, and fixes applied

> Note: This repository stores only the changed kernel files, patches, test programs, logs, and documentation — not the full Linux kernel source tree.
