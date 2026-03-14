# disable position independent code
ccflags-y := -fno-pic

obj-m += led_driver.o

KDIR := /home/nmc/nmc/Udooneo/Workspace/linux_kernel

all:
	# -C: move into kernel source directory
	# M: specify the directory of our module source code
	make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- -C $(KDIR) M=$(PWD) modules

clean:
	make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- -C $(KDIR) M=$(PWD) clean

