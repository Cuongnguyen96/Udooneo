#include <linux/module.h>   // For module macros
#include <linux/kernel.h>   // For printk
#include <linux/init.h>     // For module init and exit macros
#include <linux/device.h>   // For struct class
#include <linux/io.h>       // For ioremap, ioread32, iowrite32
#include <linux/uaccess.h>  // For copy_from_user
#include <linux/fs.h>       // For struct file_operations
#include <linux/cdev.h>     // For cdev
#include <linux/gpio.h>     // For GPIO functions

#define DEVICE_NAME     "led_driver"

// GPIO 180 = GPIO6_IO20 (J4 - PIN 18)
#define GPIO_PIN_NUM    180
#define GPIO_PIN_BIT    (1 << (GPIO_PIN_NUM % 32))

// Base address GPIO6 on I.MX6SX
#define GPIO6_BASE_ADDR      0x020B0000
#define GPIO_DR_OFFSET       0x00   // Data Register
#define GPIO_GDIR_OFFSET     0x04   // Direction Register

//IOMUXC Address GPIO 180 -> Pad SD4_DATA6
#define IOMUXC_BASE_ADDR            0x020E0000
#define SW_MUX_CTL_PAD_SD4_DATA6    0x0298
#define SW_PAD_CTL_PAD_SD4_DATA6    0x05E0

struct class *dev_class;
struct cdev my_cdev;
dev_t my_device_nr;

// Mapped base address of GPIO6
void __iomem *gpio6_base = NULL;
void __iomem *iomux_base = NULL;


bool configure_pin_mux(void) {
    void __iomem *mux_reg;
    void __iomem *pad_reg;

    iomux_base = ioremap(IOMUXC_BASE_ADDR, 0x4000); // Map 16KB
    if (!iomux_base) {
        printk(KERN_ALERT "LED Driver: Failed to map IOMUXC \n");
        return false;
    }

    mux_reg = iomux_base + SW_MUX_CTL_PAD_SD4_DATA6;
    pad_reg = iomux_base + SW_PAD_CTL_PAD_SD4_DATA6;
    
    // Set MUX to ALT5 (GPIO6_IO20)
    iowrite32(0x05, mux_reg);
    printk(KERN_INFO "LED Driver: MUX set to ALT5 (GPIO6) \n");

    // Configure PAD settings
    iowrite32(0x1B0B0, pad_reg);
    printk(KERN_INFO "LED Driver: PAD configure 0x1B0B0 \n");

    iounmap(iomux_base);
    return true;
}
bool map_gpio6_base(void) {
    gpio6_base = ioremap(GPIO6_BASE_ADDR, 0x100); // Map 256 bytes
    if (!gpio6_base) {
        printk(KERN_ALERT "LED Driver: Failed to map GPIO6 \n");
        return false;
    }
    return true;
}

void set_led_state(int state) {
    u32 val;
    if (!gpio6_base) return;

    // 1. Force GDIR Output (Bit 20 must be set to 1)
    val = ioread32(gpio6_base + GPIO_GDIR_OFFSET);
    if (!(val &GPIO_PIN_BIT)) {
        iowrite32(val | GPIO_PIN_BIT, gpio6_base + GPIO_GDIR_OFFSET);
        printk(KERN_INFO "LED Driver: Force GDIR Output \n");
    }

    // 2. Write Data (DR)
    val = ioread32(gpio6_base + GPIO_DR_OFFSET);
    if (state) {
        val |= GPIO_PIN_BIT;  // Turn ON
    }
    else {
        val &= ~GPIO_PIN_BIT; // Turn OFF
    }
    
    iowrite32(val, gpio6_base + GPIO_DR_OFFSET);
    printk(KERN_INFO "LED Driver: GPIO 180 -> %d (val: 0x%x) \n", state, val);
}

static int driver_open(struct inode *inode, struct file *file) { 
    printk(KERN_INFO "LED Driver: Device opened \n");
    return 0;
}

static int driver_release(struct inode *inode, struct file *file) {
    printk(KERN_INFO "LED Driver: Device closed \n");
    return 0;
}

static ssize_t driver_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *offset) {
    char k_buffer[2];
    ssize_t byteCount = min(count, (size_t)2);

    if (copy_from_user(k_buffer, user_buffer, byteCount) != 0) {
        return -EFAULT;
    }

    if (k_buffer[0] == '1') {
        set_led_state(1);
    }
    else if (k_buffer[0] == '0') {
        set_led_state(0);
    }

    return byteCount;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = driver_write,
    .open = driver_open,
    .release = driver_release,
};

static __init int led_driver_init(void) {
    printk(KERN_INFO "LED Driver: Initializing ... \n");

    // 
    int ret  = gpio_request(GPIO_PIN_NUM, "led_driver");
    if (ret < 0) {
        printk(KERN_ALERT "LED Driver: Failed to request GPIO %d - Error Code :%d \n", GPIO_PIN_NUM, ret);
        return -EBUSY;
    }

    if (!configure_pin_mux()) {
        gpio_free(GPIO_PIN_NUM);
        return -ENOMEM;
    }

    ret = gpio_direction_output(GPIO_PIN_NUM, 1);
    if (ret < 0) {
        printk(KERN_ALERT "LED Driver: Failed to set output direction \n");
        gpio_free(GPIO_PIN_NUM);
        return ret;
    }

    if (!map_gpio6_base()) {
        if (ret == 0) {
            gpio_free(GPIO_PIN_NUM);
        }
        return -ENOMEM;
    }

    if (alloc_chrdev_region(&my_device_nr, 0 ,1 , DEVICE_NAME) < 0) {
        printk(KERN_ALERT "LED Driver: Failed to allocate device number \n");
        return -1;
    }

    printk(KERN_INFO "LED Driver: Device number Major: %d, Minor: %d \n", MAJOR(my_device_nr), MINOR(my_device_nr));

    dev_class = class_create(THIS_MODULE, DEVICE_NAME);
    device_create(dev_class, NULL, my_device_nr, NULL, DEVICE_NAME);

    cdev_init(&my_cdev, &fops);
    cdev_add(&my_cdev, my_device_nr, 1);
        
    set_led_state(1); // Ensure LED is ON at start

    return 0;
}

static __exit void led_driver_exit(void) {
    printk(KERN_INFO "LED Driver: Exited \n");

    set_led_state(0); // Ensure LED is OFF at start
    if (gpio6_base) {
        iounmap(gpio6_base);
    }
    cdev_del(&my_cdev);
    device_destroy(dev_class, my_device_nr);
    class_destroy(dev_class);
    unregister_chrdev_region(my_device_nr, 1);
    gpio_free(GPIO_PIN_NUM);
}

module_init(led_driver_init);
module_exit(led_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("NMC");
MODULE_DESCRIPTION("A simple LED driver moudle");
