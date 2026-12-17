# Mazora OS — Group 7 Linux Kernel Project

OS Lab Final Semester Project (CLO-2, C3, GA4): **Design, Customization and Recompilation of the Linux Kernel**.

- **OS Name:** `mazora`
- **Group Number:** `7` (`G7`)
- **Base Kernel:** Linux `6.12.121` (`kernel.org`)
- **Kernel Release (`uname -r`):** `6.12.121-G7-mazora`

---

## Group Members

| Roll Number | Name | Area / Part |
|---|---|---|
| `242741` | Mahnoor | Part 1 — Kernel build and system calls |
| `242750` | Ammara Aslam | **Part 3** — Memory management & **Part 4** — Device driver and I/O |
| `242783` | Zainab | Part 2 — Process scheduler |

---

## Group 7 (`G7`) Parameters

| Customization | Value |
|---|---|
| Kernel version string | `6.12.121-G7-mazora` |
| `SCHED_RR` time slice | `200 ms` |
| Memory threshold | `80 MB` per process (`64 + 8 × (7 mod 5)`) |
| Device & buffer | `/dev/group7`, `4 KB` buffer (`(7 mod 4) + 1`) |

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

## Build & Verify Commands (Ubuntu VM)

```bash
# Part 3
cd member2-ammara/part3_memstat
make && gcc -Wall -Wextra -O2 memtest.c -o memtest
sudo insmod memstat.ko
./memtest
sudo dmesg | grep memstat_g7

# Part 4
cd ../part4_dev
make && gcc -Wall -Wextra -O2 devtest.c -o devtest
sudo insmod group_dev.ko
./devtest
sudo dmesg | grep group7
```

- Build & error log: [`member2-ammara/BUILDLOG_Part3_Part4.md`](member2-ammara/BUILDLOG_Part3_Part4.md)
- Test outputs: [`test_log_part3.txt`](member2-ammara/part3_memstat/test_log_part3.txt), [`test_log_part4.txt`](member2-ammara/part4_dev/test_log_part4.txt)
