/* SPDX-License-Identifier: GPL-2.0-only */

#include <acpi/acpi.h>
#include <baseboard/variants.h>
#include <soc/gpio.h>

static bool is_fpmcu_pad(gpio_t pad)
{
	return pad == GPP_D1 /* FP_RST_ODL */ || pad == GPP_D2 /* EN_FP_PWR */;
}

/*
 * On a S3 resume the FPMCU keeps the power and the reset state the OS gave it before the
 * suspend: its pads (in their PWROK reset domain since the cold boot configuration) are left
 * alone, only their lock is applied again, and everything else is configured as on a cold
 * boot. Asserting the reset or cutting the power here would restart the FPMCU behind the back
 * of the OS, which believes the power resource of CRFP is still on and never powers it up again.
 */
void variant_configure_pads(void)
{
	const struct pad_config *base_pads, *override_pads;
	size_t base_num, override_num, start = 0, i;

	base_pads = variant_gpio_table(&base_num);
	override_pads = variant_gpio_override_table(&override_num);

	if (!acpi_is_wakeup_s3()) {
		gpio_configure_pads_with_override(base_pads, base_num, override_pads,
						  override_num);
		return;
	}

	for (i = 0; i <= base_num; i++) {
		if (i < base_num && !is_fpmcu_pad(base_pads[i].pad))
			continue;
		gpio_configure_pads_with_override(base_pads + start, i - start, override_pads,
						  override_num);
		/* Not written, but still locked as the base table asks. */
		if (i < base_num && base_pads[i].lock_action)
			gpio_lock_pad(base_pads[i].pad, base_pads[i].lock_action);
		start = i + 1;
	}
}
