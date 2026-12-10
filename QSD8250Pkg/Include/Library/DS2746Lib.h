/*
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __DS2746_H__
#define __DS2746_H__

#define DS2746_DATA_SIZE			0x12
#define DS2746_STATUS_REG			0x01
#define DS2746_AUX0_MSB				0x08
#define DS2746_AUX0_LSB				0x09
#define DS2746_AUX1_MSB				0x0a
#define DS2746_AUX1_LSB				0x0b
#define DS2745_TEMPERATURE_MSB		0x0a // aux1 on 2746 is temperature on 2745
#define DS2745_TEMPERATURE_LSB		0x0b
#define DS2746_VOLTAGE_MSB			0x0c
#define DS2746_VOLTAGE_LSB			0x0d
#define DS2746_CURRENT_MSB			0x0e
#define DS2746_CURRENT_LSB			0x0f
#define DS2746_CURRENT_ACCUM_MSB	0x10
#define DS2746_CURRENT_ACCUM_LSB	0x11
#define DS2746_OFFSET_BIAS			0x61
#define DS2746_ACCUM_BIAS			0x62

#define DS2746_DEFAULT_RSNS				1500
#define DS2746_DEFAULT_BATTERY_RATING	1500
#define DS2746_HIGH_VOLTAGE				4200 // mV
#define DS2746_LOW_VOLTAGE				3300

#define DS2746_CURRENT_ACCUM_RES	645
#define DS2746_VOLTAGE_RES			2440
#define DS2745_CURRENT_ACCUM_RES	1562500
#define DS2745_TEMPERATURE_RES		125

#define DS2746_I2C_SLAVE_ADDR		0x26

/*
 * koko: ..._chg_voltage_threshold is used along ds2746 driver
 *		 to detect when the battery is FULL.
 *		 Consider setting it to a value lower than DS2746_HIGH_VOLTAGE.
 *		 Avoiding full charge has benefits, and some manufacturers set
 *		 the charge threshold lower on purpose to prolong battery life.
 * ######################################################################
 * #			Typical charge characteristics of lithium-ion			#
 * ######################################################################
 * # Charge V/cell #   Capacity at	 # Charge time # Capacity with full #
 * #			   # cut-off voltage #			   #	 saturation     #
 * ######################################################################
 * #	 3.80	   #		60%		 #	 120 min   #		65%			#
 * #	 3.90	   #		70%		 #	 135 min   #		76%			#
 * #	 4.00	   #		75%		 #	 150 min   #		82%			#
 * #	 4.10	   #		80%		 #	 165 min   #		87%			#
 * #	 4.20	   #		85%		 #	 180 min   #	   100%			#
 * ######################################################################
 */
static UINT32 default_chg_voltage_threshold[] =
{
	3700,
	3800,
	3900,
	4000,
	4100,
	4200,//DS2746_HIGH_VOLTAGE
};

UINT32 DS2746Voltage(UINT8 Addr);
UINT16 DS2746Current(UINT8 Addr, UINT16 Resistance);
UINT16 DS2746Temperature(UINT8 Addr);

#endif //__DS2746_H__