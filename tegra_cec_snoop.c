// SPDX-License-Identifier: GPL-2.0
/*
 * tegra_cec_snoop: puts the Tegra210 HDMI-CEC controller of an NVIDIA Shield TV into RX snoop mode,
 * so it receives every frame on the CEC bus (e.g. TV <-> soundbar) instead of only frames addressed
 * to the Shield or broadcast. In snoop mode the controller still ACKs only its own logical addresses,
 * so it does not impersonate other devices. The stock tegra_cec driver keeps handling RX/TX.
 *
 * The bit can be cleared when the stock driver rewrites HW_CONTROL (address change, error recovery),
 * so a 1 s worker re-applies it.
 *
 * Params: write=0 only reads and logs the register (dry run).
 */
#include <linux/module.h>
#include <linux/io.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>

#define CEC_PHYS	0x70015000
#define CEC_SIZE	0x100
#define HW_CONTROL	0x004
#define HWCTRL_RX_SNOOP	(1u << 15)

static int write = 1;
module_param(write, int, 0444);
MODULE_PARM_DESC(write, "0 = dry run (read and log HW_CONTROL only)");

static void __iomem *base;
static unsigned int reapplied;
static struct delayed_work keep_work;

static void keep_snoop(struct work_struct *w)
{
	u32 v = readl(base + HW_CONTROL);

	if (!(v & HWCTRL_RX_SNOOP)) {
		writel(v | HWCTRL_RX_SNOOP, base + HW_CONTROL);
		reapplied++;
		pr_info("tegra_cec_snoop: re-enabled snoop (HW_CONTROL was 0x%08x, count %u)\n", v, reapplied);
	}
	schedule_delayed_work(&keep_work, msecs_to_jiffies(1000));
}

static int __init snoop_init(void)
{
	u32 v;

	base = ioremap(CEC_PHYS, CEC_SIZE);
	if (!base)
		return -ENOMEM;
	v = readl(base + HW_CONTROL);
	pr_info("tegra_cec_snoop: HW_CONTROL=0x%08x (rx laddr mask 0x%04x, snoop %d)\n",
		v, v & 0x7fff, !!(v & HWCTRL_RX_SNOOP));
	if (!write)
		return 0;
	writel(v | HWCTRL_RX_SNOOP, base + HW_CONTROL);
	pr_info("tegra_cec_snoop: snoop on, HW_CONTROL=0x%08x\n", readl(base + HW_CONTROL));
	INIT_DELAYED_WORK(&keep_work, keep_snoop);
	schedule_delayed_work(&keep_work, msecs_to_jiffies(1000));
	return 0;
}

static void __exit snoop_exit(void)
{
	if (write) {
		cancel_delayed_work_sync(&keep_work);
		writel(readl(base + HW_CONTROL) & ~HWCTRL_RX_SNOOP, base + HW_CONTROL);
		pr_info("tegra_cec_snoop: snoop off, HW_CONTROL=0x%08x\n", readl(base + HW_CONTROL));
	}
	iounmap(base);
}

module_init(snoop_init);
module_exit(snoop_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Tegra210 HDMI-CEC RX snoop enabler for Shield TV");
