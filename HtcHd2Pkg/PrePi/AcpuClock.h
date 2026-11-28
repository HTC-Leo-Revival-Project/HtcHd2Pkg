/*
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __QSD8K_PLATFORM_ACPUCLOCK_H_
#define __QSD8K_PLATFORM_ACPUCLOCK_H_

#define ACPU_PLL_FREQ 17

#define SHOT_SWITCH  4
#define HOP_SWITCH   5
#define SIMPLE_SLEW  6
#define COMPLEX_SLEW 7

#define SPSS_CLK_CNTL_ADDR		(MSM_CSR_BASE + 0x100)
#define SPSS_CLK_SEL_ADDR		(MSM_CSR_BASE + 0x104)

#define SCPLL_CTL_ADDR			(MSM_SCPLL_BASE + 0x4)
#define SCPLL_STATUS_ADDR		(MSM_SCPLL_BASE + 0x18)
#define SCPLL_FSM_CTL_EXT_ADDR	(MSM_SCPLL_BASE + 0x10)

#define CLK_TCXO		0 /* 19.2 MHz */
#define CLK_GLOBAL_PLL	1 /* 768 MHz */
#define CLK_MODEM_PLL	4 /* 245 MHz (UMTS) or 235.93 MHz (CDMA) */

#define CCTL(src, div) (((src) << 4) | (div - 1))

#define SRC_RAW		0 /* clock from SPSS_CLK_CNTL */
#define SRC_SCPLL	1 /* output of scpll 128-998 MHZ */

#define IS_ACPU_STANDBY(x)	(((x)->clk_cfg == acpu_stby->clk_cfg) && ((x)->clk_sel == acpu_stby->clk_sel))

#define PLLMODE_POWERDOWN	0
#define PLLMODE_BYPASS		1
#define PLLMODE_STANDBY		2
#define PLLMODE_FULL_CAL	4
#define PLLMODE_HALF_CAL	5
#define PLLMODE_STEP_CAL	6
#define PLLMODE_NORMAL		7
#define PLLMODE_MASK		7
#define PCOM_MODEM_PLL	0

enum setrate_reason {
	SETRATE_CPUFREQ = 0,
	SETRATE_SWFI,
};

VOID ClockConfig(UINT32 ns, UINT32 md, UINT32 ns_addr, UINT32 md_addr);
UINTN AcpuClkGetRate(VOID);
VOID InitAcpuClock(int freq_num);
#endif //__QSD8K_PLATFORM_ACPUCLOCK_H_