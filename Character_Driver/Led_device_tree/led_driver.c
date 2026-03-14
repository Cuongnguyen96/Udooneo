#include <linux/module.h>   // For module macros
#include <linux/kernel.h>   // For printk
#include <linux/init.h>     // For module init and exit macros
#include <linux/platform_device.h> // For platform device
#include <linux/gpio/consumer.h>
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>  // Get GPIO Device Tree
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>  

#define DRIVER_NAME     "led_driver"
#define DEVICE_FILE     "my_led" 

// struct gpio_desc *led_gpio;
int led_gpio_num;


static ssize_t led_write(struct file *file, const char __user *user_buf, size_t count, loff_t *pos)
{
    char buf[2];
    int ret;

    if (copy_from_user(buf, user_buf, 1)) {
        return -EFAULT;
    }
    buf[1] = '\0';

    if (buf[0] == '1') {
        gpio_set_value(led_gpio_num, 1);
        printk(KERN_INFO "LED Driver: Turn ON \n");
    } else if (buf[0] == '0') {
        gpio_set_value(led_gpio_num, 0);
        printk(KERN_INFO "LED Driver: Turn OFF \n");
    }

    return count;
}

static const struct file_operations led_fops = {
    .owner = THIS_MODULE,
    .write = led_write,
};

static struct miscdevice led_misc_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = DEVICE_FILE,
    .fops = &led_fops,
};

static int driver_probe(struct platform_device *pdev) {
    printk(KERN_INFO "LED Driver: probe called \n");
    
    //// Kernel 3.14
    int ret;
    struct device_node* np = pdev->dev.of_node;

    if (!np) {
        printk(KERN_ALERT "Platform Driver: No Device Node found !\n");
        return -ENOENT;
    }

    // Get number GPIO from "gpios" property in DTS
    led_gpio_num = of_get_named_gpio(np, "gpios", 0);
    if (!gpio_is_valid(led_gpio_num)) {
        printk(KERN_ALERT "Platform Driver: Invalid GPIO number from DTS\n");
        return -EINVAL;
    }

    printk(KERN_INFO "Platform Driver: Found GPIO number %d \n", led_gpio_num);

    // Request GPIO
    ret = devm_gpio_request_one(&pdev->dev, led_gpio_num, GPIOF_OUT_INIT_HIGH, "my_led");
    if (ret) {
        printk(KERN_ALERT "Platform Driver: Failed to request GPIO %d \n", led_gpio_num);
        return ret;
    }

    printk(KERN_INFO "PLatform Driver: Led Turned ON \n");

    // Register Character driver create /dev/my_led
    ret = misc_register(&led_misc_device);
    if (ret) {
        printk(KERN_ALERT "Failed to register misc device \n");
        return ret;
    }

    printk(KERN_INFO "LED Driver: /dev/%s created successfully! \n", DEVICE_FILE);
    return 0;
}

static int driver_remove(struct platform_device *pdev) {
    misc_deregister(&led_misc_device);
    gpio_set_value(led_gpio_num, 0);
    printk(KERN_INFO "Platfrom Driver: Removed \n");
    return 0;
}

static const struct of_device_id my_of_ids[] ={
    { .compatible = "NMC,my_led_device" },
    {}
};

MODULE_DEVICE_TABLE(of, my_of_ids);

static struct platform_driver my_driver = {
    .probe  = driver_probe,
    .remove = driver_remove,
    .driver = {
        .name = DRIVER_NAME,
        .of_match_table = my_of_ids,
        .owner = THIS_MODULE,
    },
};

module_platform_driver(my_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("NMC");
MODULE_DESCRIPTION("A simple LED driver moudle");
