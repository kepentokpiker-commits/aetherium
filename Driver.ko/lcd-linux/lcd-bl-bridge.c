#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/backlight.h>
#include <linux/leds.h>
#include <linux/err.h>
#include <linux/string.h>

static char *led_name = "lcd-backlight";
module_param(led_name, charp, 0444);
MODULE_PARM_DESC(led_name, "Target LED class device name");

extern struct rw_semaphore leds_list_lock;
extern struct list_head leds_list;

static struct led_classdev *led;
static struct backlight_device *bl;

static int bridge_update(struct backlight_device *b)
{
	if (!led || !b)
		return -ENODEV;

	led_set_brightness(led, b->props.brightness);
	return 0;
}

static int bridge_get(struct backlight_device *b)
{
	if (!led)
		return 0;

	return led->brightness;
}

static const struct backlight_ops bridge_ops = {
	.update_status = bridge_update,
	.get_brightness = bridge_get,
};

static int __init bridge_init(void)
{
	struct backlight_properties props = {
		.type = BACKLIGHT_PLATFORM,
	};
	struct led_classdev *it, *found = NULL;

	down_read(&leds_list_lock);
	list_for_each_entry(it, &leds_list, node) {
		if (it->name && !strcmp(it->name, led_name)) {
			found = it;
			break;
		}
	}
	up_read(&leds_list_lock);

	if (!found) {
		pr_err("lcd-bl-bridge: LED '%s' not found\n", led_name);
		return -ENODEV;
	}

	led = found;
	props.max_brightness = led->max_brightness;
	props.brightness = led->brightness;

	bl = backlight_device_register("lcd-bridge", NULL, NULL, &bridge_ops, &props);
	if (IS_ERR(bl)) {
		int err = PTR_ERR(bl);
		bl = NULL;
		return err;
	}

	return 0;
}

static void __exit bridge_exit(void)
{
	if (bl) {
		backlight_device_unregister(bl);
		bl = NULL;
	}
	led = NULL;
}

module_init(bridge_init);
module_exit(bridge_exit);
MODULE_LICENSE("GPL");
