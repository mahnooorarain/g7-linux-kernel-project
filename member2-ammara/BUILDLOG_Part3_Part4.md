# BUILDLOG — Group 7 (`mazora`) Part 3 & Part 4 (Ammara Aslam — `242750`)

- **Group Number:** `G7` (7)
- **OS Name:** `mazora`
- **Kernel Release:** `6.12.121-G7-mazora`
- **Member:** `242750` — Ammara Aslam (**Part 3: Memory Management** & **Part 4: Device Driver and I/O**)

---

## 1. Part 3 — Memory Management (`~/os_project/part3_memstat`)

### Files Created
- `memstat.c`: Loadable kernel module creating `/proc/memstat_g7`, reporting Total/Free RAM (`si_meminfo`), per-PID virtual size (`mm->total_vm`), resident pages (`get_mm_rss(mm)`), minor & major page faults (`task->min_flt`, `task->maj_flt`), and printing a `pr_warn` kernel warning when resident memory exceeds `64 + 8 * (7 mod 5) = 80 MB`.
- `Makefile`: Out-of-tree Kbuild Makefile targeting `/lib/modules/$(shell uname -r)/build`.
- `memtest.c`: User-space test program that writes its PID to `/proc/memstat_g7` and allocates & touches memory in five `24 MB` steps (`0` -> `120 MB`).

### Commands Run
```bash
cd ~/os_project/part3_memstat
make
gcc -Wall -Wextra -O2 memtest.c -o memtest
sudo insmod memstat.ko
./memtest
sudo dmesg | grep memstat_g7
```

---

## 2. Part 4 — Device Driver and I/O (`~/os_project/part4_dev`)

### Files Created
- `group_dev.h`: Shared `ioctl` definitions (`G7_IOCTL_CLEAR`, `G7_IOCTL_GET_COUNT`) and buffer size `((7 mod 4) + 1) * 1024 = 4096` bytes (`4 KB`).
- `group_dev.c`: Character device driver registering `/dev/group7` (`open`, `release`, `read`, `write`, `unlocked_ioctl`), protected by `DEFINE_MUTEX(g7_mutex)`.
- `Makefile`: Out-of-tree Kbuild Makefile.
- `devtest.c`: User-space test program using `fork()` + pipe synchronization so two processes (`PROC-A` and `PROC-B`) write concurrently to `/dev/group7`, then verifies `ioctl` byte count, `read()`, and `G7_IOCTL_CLEAR`.

### Commands Run
```bash
cd ~/os_project/part4_dev
make
gcc -Wall -Wextra -O2 devtest.c -o devtest
sudo insmod group_dev.ko
./devtest
sudo dmesg | grep group7
```

---

## 3. Auto-Load on Boot (Parts 1, 3, and 4 Together)
```bash
sudo mkdir -p /lib/modules/$(uname -r)/extra
sudo cp ~/os_project/part3_memstat/memstat.ko /lib/modules/$(uname -r)/extra/
sudo cp ~/os_project/part4_dev/group_dev.ko /lib/modules/$(uname -r)/extra/
sudo depmod -a
printf "memstat\ngroup_dev\n" | sudo tee /etc/modules-load.d/g7_mazora.conf
sudo reboot
```

---

## 4. Errors Met & Fixes

1. **`devtest.c`: `Step 1` line printed 3 times and `-Wunused-result` warnings**
   - *Cause:* `stdout` was still buffered in user space when `fork()` ran, so both child processes inherited and flushed the buffered `Step 1` line; `write()` on synchronization pipes also triggered `-Wunused-result`.
   - *Fix:* Added `fflush(stdout);` before `fork()` and checked the `write()` return values. Recompiled cleanly with zero warnings.
2. **Linux `6.12` `class_create()` API**
   - *Note:* In Linux `6.12.121`, `class_create()` takes a single argument (`class_create(G7_DEV_NAME)`), verified against `include/linux/device/class.h`.
