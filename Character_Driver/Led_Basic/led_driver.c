#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

// insmod
static int __init led_driver_init(void) {
    printk(KERN_INFO "LED Driver Initialized: Hello Kernel!\n");
    return 0;
}

static void __exit led_driver_exit(void) {
    printk(KERN_INFO "LED Driver Exited: Goodbye Kernel!\n");
}

module_init(led_driver_init);
module_exit(led_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("NMC");
MODULE_DESCRIPTION("A simple LED driver module");

