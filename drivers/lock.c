// SPDX-License-Identifier: GPL-2.0
/*
 * lock.ko - character device driver for the electric lock.
 *
 * Creates /dev/lock. The lock relay is controlled by GPIO 17
 * (GPIO HIGH -> MOSFET conducts -> relay on -> lock powered -> door opens).
 *
 *   echo 1 > /dev/lock    unlock
 *   echo 0 > /dev/lock    lock
 *   anything else         rejected with -EINVAL
 *
 * Fail-secure: the door is locked when the module is loaded and removed.
 */

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include "gpio_regs.h"

#define DEVICE_NAME "lock"
#define LOCK_PIN    17

static dev_t dev_number;          // major + minor number of /dev/lock
static struct cdev lock_cdev;     // the character device inside the kernel
static struct class *lock_class;  // needed so that /dev/lock is created
static void __iomem *gpio;        // GPIO registers, mapped with ioremap

/* open() and release() come in pair: nothing to prepare or free. */
static int lockdev_open(struct inode *inode, struct file *file){
	return 0;
}

static int lockdev_release(struct inode *inode, struct file *file){
	return 0;
}

// read() is the pair of write(): /dev/lock is write-only, so a read returns 0
static ssize_t lockdev_read(struct file *file, char __user *buf, size_t len, loff_t *off){
	return 0;
}

// Called when the program does write(fd, "1", 1) on /dev/lock
static ssize_t lockdev_write(struct file *file, const char __user *buf, size_t len, loff_t *off){
	ssize_t ret = len;        // success: "all bytes were written"
	char c;

	if (len == 0){
		ret = -EINVAL;
	} else if (copy_from_user(&c, buf, 1)){ //copy the first byte from user space to kernel space
		ret = -EFAULT;
	} else if (c == '1'){
		gpio_write(gpio, LOCK_PIN, true);    // unlock
	} else if (c == '0'){
		gpio_write(gpio, LOCK_PIN, false);   // lock
	} else {
		ret = -EINVAL;
	}
	return ret;
}

static const struct file_operations lock_fops = {
	.owner   = THIS_MODULE,
	.open    = lockdev_open,
	.release = lockdev_release,
	.read    = lockdev_read,
	.write   = lockdev_write,
};

// insmod lock.ko
static int __init lock_init(void){
	int ret;

	gpio = ioremap(GPIO_BASE, GPIO_SIZE); // map GPIO registers to kernel virtual memory
	if (!gpio)
		return -ENOMEM;

	gpio_set_output(gpio, LOCK_PIN); // configure GPIO 17 as output
	gpio_write(gpio, LOCK_PIN, false);       // start locked 

	ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME); // allocate a major/minor number for /dev/lock
	if (ret)
		goto err_unmap;

	cdev_init(&lock_cdev, &lock_fops); // initialize the character device with the file operations
	ret = cdev_add(&lock_cdev, dev_number, 1); // add the character device to the system
	if (ret)
		goto err_region;

	lock_class = class_create(DEVICE_NAME); //make /dev/lock appear in /dev
	if (IS_ERR(lock_class)) {
		ret = PTR_ERR(lock_class);
		goto err_cdev;
	}

	if (IS_ERR(device_create(lock_class, NULL, dev_number, NULL, DEVICE_NAME))) { // create /dev/lock
		ret = -ENODEV;
		goto err_class;
	}

	printk(KERN_INFO "lock: /dev/lock ready (GPIO %d)\n", LOCK_PIN);
	return 0;

	// If a step fails, undo the steps already done, in reverse order
err_class:
	class_destroy(lock_class);
err_cdev:
	cdev_del(&lock_cdev);
err_region:
	unregister_chrdev_region(dev_number, 1);
err_unmap:
	iounmap(gpio);
	return ret;
}

// rmmod lock
static void __exit lock_exit(void){
	gpio_write(gpio, LOCK_PIN, false);       // leave the door locked
	device_destroy(lock_class, dev_number);
	class_destroy(lock_class);
	cdev_del(&lock_cdev);
	unregister_chrdev_region(dev_number, 1);
	iounmap(gpio);
	printk(KERN_INFO "lock: removed\n");
}

module_init(lock_init);
module_exit(lock_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Afonso Machado, Luis Oliveira");
MODULE_DESCRIPTION("Electric lock driver (GPIO 17) - Smart Library Room Access");
