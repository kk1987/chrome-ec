/* Copyright 2021 The ChromiumOS Authors
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

/*
 * Custom fan policy for primus (community rework, 2026-09).
 *
 * Replaces the stock stepped table, which had two real bugs:
 *  - the level-walk had no upper clamp, so one bogus temp sample pushed
 *    current_level past the table (out-of-bounds read of fan_table[8]),
 *    pinning the fan at a garbage RPM until the EC was reset
 *  - thermal_control() stored the temperature into the table input array
 *    before checking the read result, so a failed ADC read fed
 *    uninitialized stack garbage into the curve
 *
 * New design: use the generic thermal engine. The fan is driven only by
 * TEMP_SENSOR_1_DDR_SOC via thermal_params[].temp_fan_off/temp_fan_max
 * (sensors.c: default 42C/66C, tunable at runtime with `ectool
 * thermalset`), mapped to RPM through the shared
 * temp_ratio_to_rpm_hysteresis() helper (absolute re-evaluation, bounded,
 * with proper on/off hysteresis).
 *
 * The table lives in temp-ratio space: ratio = 100*(T - fan_off) /
 * (fan_max - fan_off). At the default 42/66 endpoints 1C ~= 4.17 ratio
 * points; comments give the equivalent temperatures. Changing the
 * endpoints with thermalset shifts/scales the whole curve without
 * reflashing.
 *
 * Goals: fan fully off at idle (fanless soak measured 33-37C at ~4W
 * ambient ~25C), near-silent 1300 RPM first step (fan measured stable
 * down to ~960 RPM), full speed at 66C, before the 70C PROCHOT limit in
 * thermal_params.
 */

#include "common.h"
#include "fan.h"
#include "util.h"

static const struct fan_step_1_1 fan_table[] = {
	{ .decreasing_temp_ratio_threshold = 0,
	  .increasing_temp_ratio_threshold = 8,
	  .rpm = 1300 }, /* on >=44C, off <=42C */
	{ .decreasing_temp_ratio_threshold = 16,
	  .increasing_temp_ratio_threshold = 25,
	  .rpm = 1600 }, /* on >=48C, off <=46C */
	{ .decreasing_temp_ratio_threshold = 33,
	  .increasing_temp_ratio_threshold = 41,
	  .rpm = 2000 }, /* on >=52C, off <=50C */
	{ .decreasing_temp_ratio_threshold = 50,
	  .increasing_temp_ratio_threshold = 58,
	  .rpm = 2500 }, /* on >=56C, off <=54C */
	{ .decreasing_temp_ratio_threshold = 66,
	  .increasing_temp_ratio_threshold = 75,
	  .rpm = 3100 }, /* on >=60C, off <=58C */
	{ .decreasing_temp_ratio_threshold = 79,
	  .increasing_temp_ratio_threshold = 87,
	  .rpm = 3800 }, /* on >=63C, off <=61C */
	{ .decreasing_temp_ratio_threshold = 91,
	  .increasing_temp_ratio_threshold = 100,
	  .rpm = 4500 }, /* on >=66C, off <=64C */
};

int fan_percent_to_rpm(int fan, int temp_ratio)
{
	return temp_ratio_to_rpm_hysteresis(fan_table, ARRAY_SIZE(fan_table),
					    fan, temp_ratio, NULL);
}
