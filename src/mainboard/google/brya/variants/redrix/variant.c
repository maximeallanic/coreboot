/* SPDX-License-Identifier: GPL-2.0-only */

#include <baseboard/variants.h>
#include <bootstate.h>
#include <chip.h>
#include <commonlib/helpers.h>
#include <console/console.h>
#include <fw_config.h>
#include <gpio.h>
#include <sar.h>

const char *get_wifi_sar_cbfs_filename(void)
{
	return "wifi_sar_0.hex";
}

/* The M.2 WWAN slot is empty: rail off, full card power off asserted, no reset or PERST line. */
static const struct pad_config wwan_absent_pads[] = {
	PAD_CFG_GPO(GPP_A12, 0, DEEP),	/* EN_PP3300_WWAN */
	PAD_CFG_GPO(GPP_F21, 0, DEEP),	/* WWAN_FCPO_L */
	PAD_NC(GPP_E16, NONE),		/* WWAN_RST_L */
	PAD_NC(GPP_E0, NONE),		/* WWAN_PERST_L */
};

static void wwan_absent_handle(void *unused)
{
	if (!fw_config_probe(FW_CONFIG(DB_LTE, LTE_ABSENT)))
		return;

	printk(BIOS_INFO, "No WWAN: power off the slot and release its control pads.\n");
	gpio_configure_pads(wwan_absent_pads, ARRAY_SIZE(wwan_absent_pads));
}
BOOT_STATE_INIT_ENTRY(BS_DEV_ENABLE, BS_ON_ENTRY, wwan_absent_handle, NULL);

void variant_update_soc_chip_config(struct soc_intel_alderlake_config *config)
{
	/* The M.2 WWAN slot is empty on this SKU: no PHY to power for its USB2 and USB3 ports. */
	if (fw_config_probe(FW_CONFIG(DB_LTE, LTE_ABSENT))) {
		printk(BIOS_INFO, "No WWAN: disable USB2 port 4 and USB3 port 4.\n");
		config->usb2_ports[3].enable = 0;
		config->usb2_ports[3].ocpin = OC_SKIP;
		config->usb2_ports[3].tx_bias = USB2_BIAS_0MV;
		config->usb2_ports[3].tx_emp_enable = USB2_EMP_OFF;
		config->usb2_ports[3].pre_emp_bias = USB2_BIAS_0MV;
		config->usb2_ports[3].pre_emp_bit = USB2_HALF_BIT_PRE_EMP;
		config->usb3_ports[3].enable = 0;
		config->usb3_ports[3].ocpin = OC_SKIP;
	}
}
