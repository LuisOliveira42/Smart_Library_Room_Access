# Builds lock.ko and rgbled.ko for the Raspberry Pi 4.
#   make          -> lock.ko and rgbled.ko
#   make clean
#
# BR is the Buildroot folder. If it is somewhere else:
#   make BR=/path/to/buildroot

obj-m := lock.o rgbled.o

BR            ?= $(HOME)/buildroot/buildroot-2026.08
KDIR          ?= $(BR)/output/build/linux-custom
ARCH          ?= arm64
CROSS_COMPILE ?= $(BR)/output/host/bin/aarch64-linux-

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

.PHONY: all clean
