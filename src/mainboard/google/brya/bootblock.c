/* SPDX-License-Identifier: GPL-2.0-or-later */

#include <baseboard/variants.h>
#include <bootblock_common.h>
#include <bootmode.h>
#include <security/tpm/tss.h>

void bootblock_mainboard_early_init(void)
{
	const struct pad_config *pads;
	size_t num;
	pads = variant_early_gpio_table(&num);
	gpio_configure_pads(pads, num);

	/* Init TPM in non-vboot case so ready in early ramstage before i2c init */
	if (!CONFIG(VBOOT))
		tlcl_lib_init();
}

void bootblock_mainboard_init(void)
{
	/* The sleep state is read from the ACPI base, which is set up after the early init. */
	if (!platform_is_resuming()) {
		const struct pad_config *pads;
		size_t num;

		pads = variant_early_cold_boot_gpio_table(&num);
		gpio_configure_pads(pads, num);
	}

	variant_update_descriptor();
}

void __weak variant_update_descriptor(void) {}

const struct pad_config *__weak variant_early_cold_boot_gpio_table(size_t *num)
{
	*num = 0;
	return NULL;
}
