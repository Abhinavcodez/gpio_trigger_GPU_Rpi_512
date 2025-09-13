#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include<linux/gpio/consumer.h>

static dev_t dev_num;
static struct class* gpio_trigger_class;
static struct cdev my_cdev;

#define DEVICE_NAME "gpio_trigger"
#define CLASS_NAME  "gpio_trigger_class"
#define GPU_TRIGGER_IOCTL _IO('K', 1)

static int gpio_num = 512;   // default GPIO
module_param(gpio_num, int, S_IRUGO);
MODULE_PARM_DESC(gpio_num, "GPIO number to use as trigger");

static int irq_number;
static struct work_struct gpu_work;

static void trigger_gpu_computation(void) {
    printk(KERN_INFO "gpio_trigger: Simulating GPU computation launch...\n");
    msleep(100);
    printk(KERN_INFO "gpio_trigger: GPU computation launched.\n");
}

static void gpu_work_handler(struct work_struct* work) {
    printk(KERN_INFO "gpio_trigger: Work handler called. Triggering GPU now.\n");
    trigger_gpu_computation();
}

static irqreturn_t my_gpio_isr(int irq, void* dev_id) {
    printk(KERN_INFO "gpio_trigger: GPIO interrupt received! Scheduling GPU work.\n");
    schedule_work(&gpu_work);
    return IRQ_HANDLED;
}

// ---- char dev ops ----
static int dev_open(struct inode* inode, struct file* file) { return 0; }
static int dev_release(struct inode* inode, struct file* file) { return 0; }

static long dev_ioctl(struct file* file, unsigned int cmd, unsigned long arg) {
    switch (cmd) {
    case GPU_TRIGGER_IOCTL:
        printk(KERN_INFO "gpio_trigger: IOCTL command received.\n");
        schedule_work(&gpu_work);
        return 0;
    default:
        return -EINVAL;
    }
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = dev_open,
    .release = dev_release,
    .unlocked_ioctl = dev_ioctl,
};

// ---- module init/exit ----
static int __init gpio_trigger_init(void) {
    int ret;
    struct device *dev;

    printk(KERN_INFO "gpio_trigger: Initializing.\n");

    // alloc char dev
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret) return ret;

    gpio_trigger_class = class_create(CLASS_NAME);
    if (IS_ERR(gpio_trigger_class)) {
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(gpio_trigger_class);
    }

    dev = device_create(gpio_trigger_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(dev)) {
        class_destroy(gpio_trigger_class);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(dev);
    }

    cdev_init(&my_cdev, &fops);
    cdev_add(&my_cdev, dev_num, 1);

    // request GPIO
    if (!gpio_is_valid(gpio_num)) {
        printk(KERN_ALERT "gpio_trigger: Invalid GPIO %d\n", gpio_num);
        return -ENODEV;
    }
    gpio_request(gpio_num, "sysfs");
    gpio_direction_input(gpio_num);
    gpiod_export(gpio_num, false);

    // map GPIO to IRQ
    irq_number = gpio_to_irq(gpio_num);
    printk(KERN_INFO "gpio_trigger: Using GPIO %d mapped to IRQ %d\n", gpio_num, irq_number);

    ret = request_irq(irq_number, my_gpio_isr, IRQF_TRIGGER_RISING, DEVICE_NAME, NULL);
    if (ret) {
        printk(KERN_ALERT "gpio_trigger: Cannot request IRQ %d\n", irq_number);
        return ret;
    }

    INIT_WORK(&gpu_work, gpu_work_handler);

    printk(KERN_INFO "gpio_trigger: Module loaded.\n");
    return 0;
}

static void __exit gpio_trigger_exit(void) {
    free_irq(irq_number, NULL);
    gpiod_unexport(gpio_num);
    gpio_free(gpio_num);

    cdev_del(&my_cdev);
    device_destroy(gpio_trigger_class, dev_num);
    class_destroy(gpio_trigger_class);
    unregister_chrdev_region(dev_num, 1);

    cancel_work_sync(&gpu_work);
    printk(KERN_INFO "gpio_trigger: Module unloaded.\n");
}

module_init(gpio_trigger_init);
module_exit(gpio_trigger_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("GPIO-triggered Character Device Driver for GPU simulation");