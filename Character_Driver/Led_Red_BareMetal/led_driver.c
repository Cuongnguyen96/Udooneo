#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/device.h>

#define DEVICE_NAME "red_led_driver"

// --- ĐỊA CHỈ ĐÚNG CỦA LED ĐỎ (GPIO 160 = GPIO6_IO00) ---
// Base address của GPIO 6 trên i.MX6SX
#define GPIO6_BASE_ADDR      0x020B0000 
#define GPIO_DR_OFFSET       0x00
#define GPIO_GDIR_OFFSET     0x04

// Bit 0 (Vì 160 % 32 = 0)
#define LED_PIN_BIT          (1 << 0) 

struct class *dev_class;
struct cdev my_cdev;
dev_t my_device_nr;
void __iomem *gpio6_base = NULL;

// Map địa chỉ thanh ghi GPIO6
bool map_gpio6_base(void) {
    gpio6_base = ioremap(GPIO6_BASE_ADDR, 0x100);
    if (!gpio6_base) {
        printk(KERN_ALERT "Red Driver: Failed to map GPIO6!\n");
        return false;
    }
    return true;
}

// Hàm điều khiển trực tiếp (Bỏ qua sự quản lý của Linux)
void set_red_led(int state) {
    u32 val;
    if (!gpio6_base) return;

    // 1. Cưỡng chế hướng Output (GDIR) - Bit 0 phải là 1
    val = ioread32(gpio6_base + GPIO_GDIR_OFFSET);
    if (!(val & LED_PIN_BIT)) {
        iowrite32(val | LED_PIN_BIT, gpio6_base + GPIO_GDIR_OFFSET);
        printk(KERN_INFO "Red Driver: Force GDIR Output\n");
    }

    // 2. Ghi dữ liệu (DR)
    val = ioread32(gpio6_base + GPIO_DR_OFFSET);
    if (state) val |= LED_PIN_BIT;  // Bật
    else       val &= ~LED_PIN_BIT; // Tắt
    
    iowrite32(val, gpio6_base + GPIO_DR_OFFSET);
    printk(KERN_INFO "Red Driver: GPIO6_00 -> %d (Val: 0x%x)\n", state, val);
}

static ssize_t driver_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *offset) {
    char k_buffer[50];
    ssize_t byteCount = count > 50 ? 50 : count;
    if (copy_from_user(k_buffer, user_buffer, byteCount) != 0) return -EFAULT;

    if (k_buffer[0] == '1')      set_red_led(1);
    else if (k_buffer[0] == '0') set_red_led(0);
    return byteCount;
} 

static int driver_open(struct inode *inode, struct file *file) { return 0; }
static int driver_release(struct inode *inode, struct file *file) { return 0; }

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = driver_write,
    .open = driver_open,
    .release = driver_release,
};

static int __init red_led_init(void)
{
    int ret;
    printk(KERN_INFO "Red Driver (GPIO 160): Initializing...\n");

    // 1. Map phần cứng (Quan trọng nhất)
    if (!map_gpio6_base()) return -ENOMEM;

    // 2. Cấp phát device number
    ret = alloc_chrdev_region(&my_device_nr, 0, 1, DEVICE_NAME);
    if (ret < 0) return ret;

    // 3. Tạo Class & Device
    dev_class = class_create(THIS_MODULE, DEVICE_NAME);
    device_create(dev_class, NULL, my_device_nr, NULL, DEVICE_NAME);

    // 4. Init cdev
    cdev_init(&my_cdev, &fops);
    cdev_add(&my_cdev, my_device_nr, 1);

    // Bật đèn test ngay lập tức
    set_red_led(1);
    
    return 0;
}

static void __exit red_led_exit(void)
{
    set_red_led(0); // Tắt đèn khi thoát
    if (gpio6_base) iounmap(gpio6_base);
    
    cdev_del(&my_cdev);
    device_destroy(dev_class, my_device_nr);
    class_destroy(dev_class);
    unregister_chrdev_region(my_device_nr, 1);
    printk(KERN_INFO "Red Driver: Exited\n");
}

module_init(red_led_init);
module_exit(red_led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("NMC");