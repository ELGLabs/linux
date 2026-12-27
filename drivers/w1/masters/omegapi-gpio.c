// SPDX-License-Identifier: GPL-2.0-only
/*
 * Optional GPIO 1-Wire master for the OmegaPI expansion header.
 * Leave every line untouched until userspace selects a free GPIO.
 */
#include <linux/device.h>
#include <linux/gpio/consumer.h>
#include <linux/gpio/driver.h>
#include <linux/gpio/machine.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/kstrtox.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/sysfs.h>

static DEFINE_MUTEX(omega_w1_lock);
static struct platform_device *omega_w1;
static int active_pin = -1;

GPIO_LOOKUP_SINGLE(omega_w1_pins, "w1-gpio.0", "10000600.gpio-bank0", 0,
		   NULL, GPIO_ACTIVE_HIGH | GPIO_OPEN_DRAIN);

static ssize_t gpio_show(struct kobject *kobj, struct kobj_attribute *attr,
			 char *buf)
{
	guard(mutex)(&omega_w1_lock);
	if (!omega_w1)
		return sysfs_emit(buf, "off\n");

	return sysfs_emit(buf, "%d\n", active_pin);
}

static int omega_w1_check_line(const struct gpiod_lookup *pin)
{
	struct gpio_device *bank __free(gpio_device_put) =
		gpio_device_find_by_label(pin->key);
	struct gpio_desc *line;

	if (!bank)
		return -ENODEV;
	line = gpio_device_get_desc(bank, pin->chip_hwnum);
	if (IS_ERR(line))
		return PTR_ERR(line);
	if (gpiod_cansleep(line))
		return -EOPNOTSUPP;
	return 0;
}

static int omega_w1_start(unsigned int pin)
{
	struct platform_device *pdev;
	bool bound;
	int err;

	/*
	 * Expansion muxes reserve non-GPIO pads. Keep the boot flash,
	 * console, SD, reset and Arduino ISP signals out of this list.
	 */
	switch (pin) {
	case 0 ... 6:
	case 14:
	case 18:
	case 20 ... 21:
		omega_w1_pins.table[0].key = "10000600.gpio-bank0";
		break;
	case 35 ... 37:
	case 39 ... 43:
	case 45:
		omega_w1_pins.table[0].key = "10000600.gpio-bank1";
		break;
	default:
		return -EINVAL;
	}
	omega_w1_pins.table[0].chip_hwnum = pin % 32;
	err = omega_w1_check_line(&omega_w1_pins.table[0]);
	if (err)
		return err;
	gpiod_add_lookup_table(&omega_w1_pins);
	pdev = platform_device_register_simple("w1-gpio", 0, NULL, 0);
	if (IS_ERR(pdev)) {
		gpiod_remove_lookup_table(&omega_w1_pins);
		return PTR_ERR(pdev);
	}

	/* Registration may succeed even when the GPIO is already owned. */
	device_lock(&pdev->dev);
	bound = device_is_bound(&pdev->dev);
	device_unlock(&pdev->dev);
	if (!bound) {
		platform_device_unregister(pdev);
		gpiod_remove_lookup_table(&omega_w1_pins);
		return -EBUSY;
	}

	omega_w1 = pdev;
	active_pin = pin;
	return 0;
}

static ssize_t gpio_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t count)
{
	unsigned int pin;
	int err;

	guard(mutex)(&omega_w1_lock);
	if (sysfs_streq(buf, "off")) {
		if (omega_w1) {
			platform_device_unregister(omega_w1);
			gpiod_remove_lookup_table(&omega_w1_pins);
			omega_w1 = NULL;
			active_pin = -1;
		}
		return count;
	}

	err = kstrtouint(buf, 10, &pin);
	if (err)
		return err;
	if (omega_w1) {
		if (pin != active_pin)
			return -EBUSY;
		return count;
	}
	err = omega_w1_start(pin);
	if (err)
		return err;

	return count;
}
static struct kobj_attribute gpio_attr = __ATTR_RW_MODE(gpio, 0600);

static int __init omega_w1_init(void)
{
	struct kobject *dir;
	int err;

	dir = kobject_create_and_add("omegapi_w1", kernel_kobj);
	if (!dir)
		return -ENOMEM;

	err = sysfs_create_file(dir, &gpio_attr.attr);
	if (err)
		kobject_put(dir);
	return err;
}
late_initcall(omega_w1_init);
