// SPDX-License-Identifier: GPL-2.0
/*
 * rgbled.ko - character device driver for the RGB LED.
 *
 * Creates /dev/rgbled. Red, green and blue are on GPIO 23, 24 and 25
 * (GPIO HIGH -> that color is on).
 *
 *   echo 0 > /dev/rgbled    off
 *   echo 1 > /dev/rgbled    red
 *   echo 2 > /dev/rgbled    green
 *   echo 3 > /dev/rgbled    blue
 *   anything else           rejected with -EINVAL
 *
 * The LED is turned off when the module is loaded and removed.
 * The values match enum class Color in include/common/Types.h.
 */

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include "gpio_regs.h"

#define DEVICE_NAME "rgbled"
#define NUM_PINS    3

/* index 0 = red, 1 = green, 2 = blue -> color n uses led_pins[n - 1] */
static const int led_pins[NUM_PINS] = { 23, 24, 25 };

static dev_t dev_number;
static struct cdev rgbled_cdev;
static struct class *rgbled_class;
static void __iomem *gpio;

/* color: 0 = off, 1 = red, 2 = green, 3 = blue.
 * Turns on only the pin of that color and turns off the others. */
static void set_color(int color){
	int i;

	for (i = 0; i < NUM_PINS; i++)
		gpio_write(gpio, led_pins[i], color == i + 1);
}

/* open() and release() come in pair: nothing to prepare or free. */
static int rgbled_open(struct inode *inode, struct file *file){
	return 0;
}

static int rgbled_release(struct inode *inode, struct file *file){
	return 0;
}

/* read() is the pair of write(): /dev/rgbled is write-only, so a read
 * returns 0 bytes (end of file). */
static ssize_t rgbled_read(struct file *file, char __user *buf, size_t len, loff_t *off){
	return 0;
}

static ssize_t rgbled_write(struct file *file, const char __user *buf, size_t len, loff_t *off){
	ssize_t ret = len;
	char c;

	if (len == 0)
		ret = -EINVAL;
	else if (copy_from_user(&c, buf, 1))
		ret = -EFAULT;
	else if (c >= '0' && c <= '3')
		set_color(c - '0');          /* '2' - '0' = 2 */
	else
		ret = -EINVAL;

	return ret;
}

static const struct file_operations rgbled_fops = {
	.owner   = THIS_MODULE,
	.open    = rgbled_open,
	.release = rgbled_release,
	.read    = rgbled_read,
	.write   = rgbled_write,
};

static int __init rgbled_init(void){
	int ret;
	int i;

	gpio = ioremap(GPIO_BASE, GPIO_SIZE);
	if (!gpio)
		return -ENOMEM;

	for (i = 0; i < NUM_PINS; i++)
		gpio_set_output(gpio, led_pins[i]);
	set_color(0);                           /* start off */

	ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
	if (ret)
		goto err_unmap;

	cdev_init(&rgbled_cdev, &rgbled_fops);
	ret = cdev_add(&rgbled_cdev, dev_number, 1);
	if (ret)
		goto err_region;

	rgbled_class = class_create(DEVICE_NAME);
	if (IS_ERR(rgbled_class)) {
		ret = PTR_ERR(rgbled_class);
		goto err_cdev;
	}

	if (IS_ERR(device_create(rgbled_class, NULL, dev_number, NULL, DEVICE_NAME))) {
		ret = -ENODEV;
		goto err_class;
	}

	printk(KERN_INFO"rgbled: /dev/rgbled ready (GPIO 23, 24, 25)\n");
	return 0;

err_class:
	class_destroy(rgbled_class);
err_cdev:
	cdev_del(&rgbled_cdev);
err_region:
	unregister_chrdev_region(dev_number, 1);
err_unmap:
	iounmap(gpio);
	return ret;
}

static void __exit rgbled_exit(void){
	set_color(0);                           // leave the LED off
	device_destroy(rgbled_class, dev_number);
	class_destroy(rgbled_class);
	cdev_del(&rgbled_cdev);
	unregister_chrdev_region(dev_number, 1);
	iounmap(gpio);
	printk(KERN_INFO "rgbled: removed\n");
}

module_init(rgbled_init);
module_exit(rgbled_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Afonso Machado, Luis Oliveira");
MODULE_DESCRIPTION("RGB LED driver (GPIO 23/24/25) - Smart Library Room Access");
