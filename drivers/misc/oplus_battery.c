// SPDX-License-Identifier: GPL-2.0
/*
 * The battery values that ColorOS looks for in /sys/class/oplus_chg/battery,
 * taken from the fuel gauge. Capacities are in mAh. The cycle count is left
 * out because the gauge does not count cycles here.
 */
#include <linux/device.h>
#include <linux/err.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/power_supply.h>

static int gauge_mah(enum power_supply_property psp, int *mah)
{
	union power_supply_propval val = { 0, };
	/* "bms" answers every property with 0, the charger driver asks the gauge */
	struct power_supply *psy = power_supply_get_by_name("battery");
	int rc;

	if (!psy)
		return -ENODEV;
	rc = power_supply_get_property(psy, psp, &val);
	power_supply_put(psy);
	if (rc)
		return rc;
	if (val.intval <= 0)
		return -ENODATA;
	*mah = val.intval / 1000;
	return 0;
}

#define GAUGE_ATTR(_name, _psp)						\
static ssize_t _name##_show(struct device *dev,				\
			    struct device_attribute *attr, char *buf)	\
{									\
	int mah, rc = gauge_mah(_psp, &mah);				\
									\
	return rc ? rc : scnprintf(buf, PAGE_SIZE, "%d\n", mah);	\
}									\
static DEVICE_ATTR_RO(_name)

GAUGE_ATTR(battery_fcc, POWER_SUPPLY_PROP_CHARGE_FULL);
GAUGE_ATTR(battery_rm, POWER_SUPPLY_PROP_CHARGE_COUNTER);
GAUGE_ATTR(design_capacity, POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN);

/* learned capacity against the capacity when new */
static ssize_t battery_soh_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int full, design, rc;

	rc = gauge_mah(POWER_SUPPLY_PROP_CHARGE_FULL, &full);
	if (!rc)
		rc = gauge_mah(POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN, &design);
	if (rc)
		return rc;
	if (!design)
		return -ENODATA;
	return scnprintf(buf, PAGE_SIZE, "%d\n",
			 min(100, DIV_ROUND_CLOSEST(full * 100, design)));
}
static DEVICE_ATTR_RO(battery_soh);
static struct device_attribute dev_attr_battery_ui_soh =
	__ATTR(battery_ui_soh, 0444, battery_soh_show, NULL);

static struct attribute *oplus_battery_attrs[] = {
	&dev_attr_battery_fcc.attr,
	&dev_attr_battery_rm.attr,
	&dev_attr_design_capacity.attr,
	&dev_attr_battery_soh.attr,
	&dev_attr_battery_ui_soh.attr,
	NULL,
};
ATTRIBUTE_GROUPS(oplus_battery);

static int __init oplus_battery_init(void)
{
	struct class *cls = class_create(THIS_MODULE, "oplus_chg");
	struct device *dev;

	if (IS_ERR(cls))
		return PTR_ERR(cls);
	dev = device_create_with_groups(cls, NULL, MKDEV(0, 0), NULL,
					oplus_battery_groups, "battery");
	if (IS_ERR(dev)) {
		class_destroy(cls);
		return PTR_ERR(dev);
	}
	return 0;
}
late_initcall(oplus_battery_init);
