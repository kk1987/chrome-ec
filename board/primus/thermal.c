/* Copyright 2021 The ChromiumOS Authors
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

/*
 * Custom fan curve for primus.
 *
 * The fan is driven from TEMP_SENSOR_1_DDR_SOC through the generic
 * thermal engine: thermal_params[].temp_fan_off / .temp_fan_max
 * (sensors.c, 42C/66C by default and tunable at runtime with `ectool
 * thermalset`) turn the temperature into a ratio, and
 * temp_ratio_to_rpm_hysteresis() turns the ratio into an RPM with on/off
 * hysteresis.
 *
 * The table lives in temp-ratio space: ratio = 100*(T - fan_off) /
 * (fan_max - fan_off). At the default 42/66 endpoints 1C ~= 4.17 ratio
 * points; the comments give the equivalent temperatures. Moving the
 * endpoints with thermalset shifts and scales the whole curve without
 * reflashing.
 *
 * The curve keeps the fan off at idle (fanless soak measured 33-37C at
 * ~4W, ambient ~25C), makes 1300 RPM the first audible step (the fan
 * measured stable down to ~960 RPM), and reaches full speed at 66C,
 * below the 70C PROCHOT limit in thermal_params.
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
