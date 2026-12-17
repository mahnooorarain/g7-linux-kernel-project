#ifndef _GROUP_DEV_H
#define _GROUP_DEV_H

#include <linux/ioctl.h>

#define G7_DEV_NAME    "group7"
#define G7_GROUP_NUM   7
#define G7_BUF_SIZE    (((G7_GROUP_NUM % 4) + 1) * 1024) /* 4096 bytes (4 KB) */

#define G7_IOC_MAGIC   'G'
#define G7_IOCTL_CLEAR     _IO(G7_IOC_MAGIC, 1)
#define G7_IOCTL_GET_COUNT _IOR(G7_IOC_MAGIC, 2, int)

#endif /* _GROUP_DEV_H */
