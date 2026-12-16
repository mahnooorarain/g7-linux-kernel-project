# BUILDLOG — Group 7 (`mazora`) OS Lab Project (Part 1)

- **Group Number:** `G7` (7)
- **OS Name:** `mazora`
- **Members:** `242741` (Mahnoor), `242750` (Ammara Aslam), `242783` (Zainab)
- **Part 1 Owner:** Member 1 — Kernel Build and System Calls (`242741`)
- **Target Kernel:** Linux `6.12.121` (`kernel.org`)
- **Guest Platform:** Ubuntu 26.04.1 LTS (x86_64) in VMware Workstation (`G7-Mazora.vmx`, 6 vCPUs, 4096 MB RAM, 40 GB disk)

---

## 1. Commands Run

### VM & Environment Setup (Ubuntu Guest)
```bash
sudo apt-get update
sudo apt-get install -y build-essential libncurses-dev bison flex libssl-dev libelf-dev bc dwarves git curl wget xz-utils cpio zstd
```

### Kernel Source & Baseline Git Setup
```bash
mkdir -p ~/os_project && cd ~/os_project
curl -fSL -o linux-6.12.121.tar.xz https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.121.tar.xz
tar -xf linux-6.12.121.tar.xz
cd linux-6.12.121
git init -b main && git add -A && git commit -m "Pristine Linux 6.12.121"
git checkout -b part-1
```

### Kernel Configuration
```bash
cp /boot/config-$(uname -r) .config
yes "" | make localmodconfig
scripts/config --disable CONFIG_SYSTEM_TRUSTED_KEYS
scripts/config --disable CONFIG_SYSTEM_REVOCATION_KEYS
scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""
scripts/config --set-str CONFIG_SYSTEM_REVOCATION_KEYS ""
scripts/config --disable CONFIG_WERROR
scripts/config --enable CONFIG_DEBUG_INFO_NONE
scripts/config --disable CONFIG_DEBUG_INFO_DWARF5
scripts/config --disable CONFIG_DEBUG_INFO
scripts/config --disable CONFIG_DEBUG_INFO_BTF
scripts/config --disable CONFIG_LOCALVERSION_AUTO
make olddefconfig
```

### Part 1 Source Customizations
- `Makefile`: Set `EXTRAVERSION = -G7-mazora`.
- `init/main.c`: Added `printk(KERN_INFO ...)` boot banner in `start_kernel()` printing OS name `mazora`, Group `7 (G7)`, and roll numbers `242741`, `242750`, `242783`.
- `arch/x86/entry/syscalls/syscall_64.tbl`: Registered syscalls `463` (`g7_procinfo` -> `sys_g7_procinfo`) and `464` (`g7_groupinfo` -> `sys_g7_groupinfo`).
- `include/uapi/linux/g7_syscalls.h` & `include/linux/syscalls.h`: Declared `struct g7_procinfo`, `struct g7_groupinfo`, and syscall prototypes.
- `kernel/g7_syscalls.c` & `kernel/Makefile`: Implemented `SYSCALL_DEFINE1(g7_procinfo, ...)` and `SYSCALL_DEFINE1(g7_groupinfo, ...)` using `copy_to_user()` with `-EINVAL` / `-EFAULT` checks.

### Build, Install & GRUB Setup
```bash
make LOCALVERSION="" -j$(nproc)
sudo apt-get install -y gawk
make LOCALVERSION="" -j$(nproc)
sudo make LOCALVERSION="" modules_install install
# Set GRUB_DEFAULT="Advanced options for Ubuntu>Ubuntu, with Linux 6.12.121-G7-mazora"
sudo update-grub
sudo reboot
```

### Verification & Test Program
```bash
gcc -Wall -Wextra -O2 ~/os_project/test_part1.c -o ~/os_project/test_part1
uname -r
sudo dmesg | grep -E "Linux version|OS Name: mazora|Members: 242741"
~/os_project/test_part1
```

---

## 2. Errors Encountered & Fixes

1. **`apt` failed on stale installer CD-ROM entry (`/etc/apt/sources.list.d/cdrom.sources`)**
   - *Error:* `E: Malformed entry 1 in sources file /etc/apt/sources.list.d/cdrom.sources (URI)`
   - *Fix:* Removed `/etc/apt/sources.list.d/cdrom.sources` and re-ran `sudo apt-get update`.

2. **Kernel release string got `+` suffix (`6.12.121-G7-mazora+`)**
   - *Cause:* Initializing a local git repo without an annotated tag matching `KERNELVERSION` caused `scripts/setlocalversion` to append `+`.
   - *Fix:* Built with `LOCALVERSION=""` and created an annotated tag `v6.12.121-G7-mazora` on the committed `part-1` branch so `make -s kernelrelease` outputs `6.12.121-G7-mazora` cleanly.

3. **`modules.builtin.ranges` failed near end of build (`gawk: not found`)**
   - *Error:* `/bin/sh: 1: gawk: not found` -> `make[2]: *** [scripts/Makefile.vmlinux:51: modules.builtin.ranges] Error 127`
   - *Fix:* Installed `gawk` (`sudo apt-get install -y gawk`) and re-ran incremental `make LOCALVERSION="" -j$(nproc)` which completed `bzImage` cleanly.

4. **Ubuntu 26.04 default kernel (`7.0.0-48-generic`) sorted above `6.12.121-G7-mazora` in GRUB**
   - *Cause:* GRUB sorts newer version numbers (`7.0.0`) first by default.
   - *Fix:* Configured `GRUB_DEFAULT="Advanced options for Ubuntu>Ubuntu, with Linux 6.12.121-G7-mazora"`, `GRUB_TIMEOUT_STYLE=menu`, `GRUB_TIMEOUT=5` in `/etc/default/grub` and ran `sudo update-grub`.
