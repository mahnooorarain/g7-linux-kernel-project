# Part 1 — Kernel Build and System Calls (Mahnoor, 242741)

## Tasks
- Configure and compile the kernel with version suffix `-G7-mazora`.
- Print the Group 7 boot banner with `printk` (visible in `dmesg`).
- Add two new system calls:
  1. `g7_proc_info` — returns information about the calling process to user
     space with `copy_to_user`.
  2. `g7_group_info` — group-specific call returning Group 7 parameters.
- Bonus: `g7_proc_info_by_pid` — same process info for a given PID, with
  argument checks and proper error codes (`-EINVAL`, `-EFAULT`, `-ESRCH`).
- User-space test program using `syscall()` to test all calls, including
  error cases.

## Status
- [ ] Environment check (Ubuntu VM, kernel source)
- [ ] Syscalls implemented
- [ ] Kernel built and booted
- [ ] `uname -r` and boot banner verified
- [ ] Test program output recorded
