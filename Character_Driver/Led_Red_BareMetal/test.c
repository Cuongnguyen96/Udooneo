#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

static __init int led_driver_init(void) {
    printk(KERN_INFO "LED Driver: Initializing ... \ n");
    return 0;
}

static __exit void led_driver_exit(void) {
    printk(KERN_INFO "LED Driver: Exited \n");
}

module_init(led_driver_init);
module_exit(led_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("NMC");
MODULE_DESCRPTION("A simple LED driver moudle");
