# Mazora OS — Group 7 Linux Kernel Project

OS Lab Final Semester Project (CLO-2): Design, Customization and
Recompilation of the Linux Kernel.

**OS name:** Mazora (Mahnoor + Ammara + Zainab)
**Kernel version suffix:** `-G7-mazora`

## Group Members

| Roll Number | Name | Part |
|---|---|---|
| 242741 | Mahnoor | Part 1 — Kernel build and system calls |
| 242750 | Ammara | To be confirmed |
| 242783 | Zainab | To be confirmed |

## Group 7 Parameters

| Customization | Value |
|---|---|
| Kernel version string | ends with `-G7-mazora` |
| SCHED_RR time slice | 200 ms |
| Memory threshold | 80 MB per process |
| Device | `/dev/group7`, buffer 4 KB |

## Repository Structure

- `member1-mahnoor/` — Part 1: changed kernel files, syscall test program
- `BUILDLOG.md` — commands run, errors met, and how each was fixed

> This repository holds only the changed kernel files, module sources, and
> test programs — not the whole kernel tree.
