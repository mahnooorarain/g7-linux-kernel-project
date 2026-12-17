// SPDX-License-Identifier: GPL-2.0
/*
 * Group 7 (mazora) - Part 4: Character Device Driver (/dev/group7)
 * Author: Ammara Aslam (242750)
 */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include "group_dev.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ammara Aslam (242750) - Group 7 mazora");
MODULE_DESCRIPTION("Part 4: /dev/group7 character device driver with 4KB buffer, mutex, and ioctl");
MODULE_VERSION("1.0");

static dev_t g7_dev_num;
static struct cdev g7_cdev;
static struct class *g7_class;
static struct device *g7_device;

static char *g7_buffer;
static size_t g7_buf_len;
static DEFINE_MUTEX(g7_mutex);

static char *g7_devnode(const struct device *dev, umode_t *mode)
{
	if (mode)
		*mode = 0666;
	return NULL;
}

static int g7_open(struct inode *inode, struct file *file)
{
	pr_info("group7: opened by PID %d (%s)\n", current->pid, current->comm);
	return 0;
}

static int g7_release(struct inode *inode, struct file *file)
{
	pr_info("group7: closed by PID %d (%s)\n", current->pid, current->comm);
	return 0;
}

static ssize_t g7_read(struct file *file, char __user *ubuf,
		       size_t count, loff_t *ppos)
{
	size_t avail, to_copy;

	if (!ubuf)
		return -EINVAL;

	if (mutex_lock_interruptible(&g7_mutex))
		return -ERESTARTSYS;

	if (*ppos >= g7_buf_len) {
		mutex_unlock(&g7_mutex);
		return 0;
	}

	avail = g7_buf_len - *ppos;
	to_copy = min(count, avail);

	if (copy_to_user(ubuf, g7_buffer + *ppos, to_copy)) {
		mutex_unlock(&g7_mutex);
		return -EFAULT;
	}

	*ppos += to_copy;
	mutex_unlock(&g7_mutex);

	return to_copy;
}

static ssize_t g7_write(struct file *file, const char __user *ubuf,
			size_t count, loff_t *ppos)
{
	size_t space, to_write;

	if (!ubuf)
		return -EINVAL;

	if (count == 0)
		return 0;

	if (mutex_lock_interruptible(&g7_mutex))
		return -ERESTARTSYS;

	space = G7_BUF_SIZE - g7_buf_len;
	if (space == 0) {
		mutex_unlock(&g7_mutex);
		return -ENOSPC;
	}

	to_write = min(count, space);
	if (copy_from_user(g7_buffer + g7_buf_len, ubuf, to_write)) {
		mutex_unlock(&g7_mutex);
		return -EFAULT;
	}

	g7_buf_len += to_write;
	pr_info("group7: PID %d (%s) wrote %zu bytes (total=%zu/%d)\n",
		current->pid, current->comm, to_write, g7_buf_len, G7_BUF_SIZE);
	mutex_unlock(&g7_mutex);

	return to_write;
}

static long g7_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int count_val;

	switch (cmd) {
	case G7_IOCTL_CLEAR:
		if (mutex_lock_interruptible(&g7_mutex))
			return -ERESTARTSYS;
		memset(g7_buffer, 0, G7_BUF_SIZE);
		g7_buf_len = 0;
		mutex_unlock(&g7_mutex);
		pr_info("group7: buffer cleared via ioctl by PID %d\n", current->pid);
		return 0;

	case G7_IOCTL_GET_COUNT:
		if (!arg)
			return -EINVAL;
		if (mutex_lock_interruptible(&g7_mutex))
			return -ERESTARTSYS;
		count_val = (int)g7_buf_len;
		mutex_unlock(&g7_mutex);
		if (copy_to_user((int __user *)arg, &count_val, sizeof(count_val)))
			return -EFAULT;
		return 0;

	default:
		return -ENOTTY;
	}
}

static const struct file_operations g7_fops = {
	.owner          = THIS_MODULE,
	.open           = g7_open,
	.release        = g7_release,
	.read           = g7_read,
	.write          = g7_write,
	.unlocked_ioctl = g7_ioctl,
	.llseek         = default_llseek,
};

static int __init g7_dev_init(void)
{
	int ret;

	g7_buffer = kzalloc(G7_BUF_SIZE, GFP_KERNEL);
	if (!g7_buffer)
		return -ENOMEM;

	ret = alloc_chrdev_region(&g7_dev_num, 0, 1, G7_DEV_NAME);
	if (ret < 0)
		goto err_free_buf;

	cdev_init(&g7_cdev, &g7_fops);
	g7_cdev.owner = THIS_MODULE;
	ret = cdev_add(&g7_cdev, g7_dev_num, 1);
	if (ret < 0)
		goto err_unreg;

	g7_class = class_create(G7_DEV_NAME);
	if (IS_ERR(g7_class)) {
		ret = PTR_ERR(g7_class);
		goto err_cdev;
	}
	g7_class->devnode = g7_devnode;

	g7_device = device_create(g7_class, NULL, g7_dev_num, NULL, G7_DEV_NAME);
	if (IS_ERR(g7_device)) {
		ret = PTR_ERR(g7_device);
		goto err_class;
	}

	pr_info("group7: /dev/%s registered (major=%d minor=%d, buffer=%d bytes)\n",
		G7_DEV_NAME, MAJOR(g7_dev_num), MINOR(g7_dev_num), G7_BUF_SIZE);
	return 0;

err_class:
	class_destroy(g7_class);
err_cdev:
	cdev_del(&g7_cdev);
err_unreg:
	unregister_chrdev_region(g7_dev_num, 1);
err_free_buf:
	kfree(g7_buffer);
	return ret;
}

static void __exit g7_dev_exit(void)
{
	device_destroy(g7_class, g7_dev_num);
	class_destroy(g7_class);
	cdev_del(&g7_cdev);
	unregister_chrdev_region(g7_dev_num, 1);
	kfree(g7_buffer);
	pr_info("group7: /dev/%s unregistered\n", G7_DEV_NAME);
}

module_init(g7_dev_init);
module_exit(g7_dev_exit);
