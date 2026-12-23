/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Direct access to the GPIO registers of the BCM2711 (Raspberry Pi 4).
 * Shared by lock.c and rgbled.c.
 *
 * Only pins 0..31 are supported (bank 0): enough for GPIO 17, 23, 24, 25.
 */
#ifndef GPIO_REGS_H
#define GPIO_REGS_H

#include <linux/io.h>
#include <linux/types.h>

#define GPIO_BASE   0xFE200000   /* physical address of the GPIO block (Pi 4) */
#define GPIO_SIZE   0xF4         /* size of the register block */

#define GPFSEL0     0x00         /* function select: 3 bits per pin, 10 pins per register */
#define GPSET0      0x1C         /* write 1 to bit n -> pin n goes HIGH */
#define GPCLR0      0x28         /* write 1 to bit n -> pin n goes LOW  */


static inline void gpio_set_output(void __iomem *gpio, int pin){ //Set GPIO pin as output
	u32 offset = GPFSEL0 + (pin / 10) * 4;  //Calculates pin offset (10 pins per register, 4 bytes per register)
	int shift = (pin % 10) * 3; //Calculates bit shift for the pin (3 bits per pin)
	u32 value = ioread32(gpio + offset); //Read the current value of the register

	value &= ~(7u << shift);     // clear the 3 bits of this pin
	value |= (1u << shift);      // 001 = output
	iowrite32(value, gpio + offset);
}

/* Puts "pin" HIGH (high = true) or LOW (high = false). */
static inline void gpio_write(void __iomem *gpio, int pin, bool high){
	iowrite32(1u << pin, gpio + (high ? GPSET0 : GPCLR0)); //Write to the appropriate register to set or clear the pin
}

#endif /* GPIO_REGS_H */