/*
 * Copyright (c) 2008 QUALCOMM Incorporated.
 * Copyright (c) 2009 Google, Inc.
 * Copyright (c) 2012 Shantanu Gupta <shans95g@gmail.com>
 *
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

#include <Chipset/iomap.h>
#include <Chipset/clock.h>
#include <Library/ArmLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/Pcom.h>
#include <Library/TimerLib.h>
#include "AcpuClock.h"

unsigned InitDone = 0;

// HACK
unsigned long __stack_chk_guard;
void __stack_chk_guard_setup(void)
{
     __stack_chk_guard = 0xBAAAAAAD;//provide some magic numbers
}

void __stack_chk_fail(void)                         
{
 /* Error message */                                 
}// will be called when guard variable is corrupted 
// END HACK

/* Set rate and enable the clock */
void 
ClockConfig(
	UINT32 ns, 
	UINT32 md, 
	UINT32 ns_addr, 
	UINT32 md_addr
)
{
	unsigned int val = 0;

	/* Activate the reset for the M/N Counter */
	val = 1 << 7;
	MmioWrite32(ns_addr, val);

	/* Write the MD value into the MD register */
	if (md_addr != 0x0)
		MmioWrite32(md_addr, md);

	/* Write the ns value, and active reset for M/N Counter, again */
	val = 1 << 7;
	val |= ns;
	MmioWrite32(ns_addr, val);

	/* De-activate the reset for M/N Counter */
	val = 1 << 7;
	val = ~val;
	val = val & MmioRead32(ns_addr);
	MmioWrite32(ns_addr, val);

	/* Enable the Clock Root */
	val = 1 << 11;
	val = val | MmioRead32(ns_addr);
	MmioWrite32(ns_addr, val);

	/* Enable the Clock Branch */
	val = 1 << 9;
	val = val | MmioRead32(ns_addr);
	MmioWrite32(ns_addr, val);

	/* Enable the M/N Counter */
	val = 1 << 8;
	val = val | MmioRead32(ns_addr);
	MmioWrite32(ns_addr, val);
}

struct clkctl_acpu_speed {
	unsigned acpu_khz;
	unsigned clk_cfg;
	unsigned clk_sel;
	unsigned sc_l_value;
	int      vdd;
	unsigned axiclk_khz;
};

struct clkctl_acpu_speed acpu_freq_tbl[] = {
	{ 245000, CCTL(CLK_MODEM_PLL, 1),	SRC_RAW,   0x00, 1050, 29000 },
	{ 384000, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0A, 1050, 58000 },
	{ 422400, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0B, 1050, 117000 },
	{ 460800, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0C, 1050, 117000 },
	{ 499200, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0D, 1075, 117000 },
	{ 537600, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0E, 1100, 117000 },
	{ 576000, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x0F, 1100, 117000 },
	{ 614400, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x10, 1125, 117000 },
	{ 652800, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x11, 1150, 117000 },
	{ 691200, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x12, 1175, 117000 },
	{ 729600, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x13, 1200, 117000 },
	{ 768000, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x14, 1200, 128000 },
	{ 806400, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x15, 1225, 128000 },
	{ 844800, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x16, 1250, 128000 },
	{ 883200, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x17, 1275, 128000 },
	{ 921600, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x18, 1300, 128000 },
	{ 960000, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x19, 1300, 128000 },
	{ 998400, CCTL(CLK_TCXO, 1),		SRC_SCPLL, 0x1A, 1300, 128000 },
	{ 0, 0, 0, 0, 0, 0 }
};

struct clkctl_acpu_speed *acpu_stby = &acpu_freq_tbl[0];
struct clkctl_acpu_speed *acpu_mpll = &acpu_freq_tbl[0];
struct clkctl_acpu_speed *current_speed = NULL;

static 
VOID
ScpllPowerDown(VOID)
{
	UINT32 val;

	/* Wait for any frequency switches to finish. */
	while (MmioRead32(SCPLL_STATUS_ADDR) & 0x1);

	/* put the pll in standby mode */
	val = MmioRead32(SCPLL_CTL_ADDR);
	val = (val & (~PLLMODE_MASK)) | PLLMODE_STANDBY;
	MmioWrite32(SCPLL_CTL_ADDR, val);
	ArmDataMemoryBarrier();

	/* wait to stabilize in standby mode */
	NanoSecondDelay(10);

	val = (val & (~PLLMODE_MASK)) | PLLMODE_POWERDOWN;
	MmioWrite32(SCPLL_CTL_ADDR, val);
	ArmDataMemoryBarrier();
}

static 
VOID 
ScpllSetFreq(UINT32 lval)
{
	UINT32 val, ctl;

	if (lval > 33)
		lval = 33;
	if (lval < 10)
		lval = 10;

	/* wait for any calibrations or frequency switches to finish */
	while (MmioRead32(SCPLL_STATUS_ADDR) & 0x3);

	ctl = MmioRead32(SCPLL_CTL_ADDR);

	if ((ctl & PLLMODE_MASK) != PLLMODE_NORMAL) {
		/* put the pll in standby mode */
		MmioWrite32(SCPLL_CTL_ADDR, (ctl & (~PLLMODE_MASK)) | PLLMODE_STANDBY);
		ArmDataMemoryBarrier();

		/* wait to stabilize in standby mode */
		NanoSecondDelay(10);

		/* switch to 384 MHz */
		val = MmioRead32(SCPLL_FSM_CTL_EXT_ADDR);
		val = (val & (~0x1FF)) | (0x0A << 3) | SHOT_SWITCH;
		MmioWrite32(SCPLL_FSM_CTL_EXT_ADDR, val);
		ArmDataMemoryBarrier();

		ctl = MmioRead32(SCPLL_CTL_ADDR);
		MmioWrite32(SCPLL_CTL_ADDR, ctl | PLLMODE_NORMAL);
		ArmDataMemoryBarrier();

		/* wait for frequency switch to finish */
		while (MmioRead32(SCPLL_STATUS_ADDR) & 0x1) ;

		/* completion bit is not reliable for SHOT switch */
		NanoSecondDelay(25);
	}

	/* write the new L val and switch mode */
	val = MmioRead32(SCPLL_FSM_CTL_EXT_ADDR);
	val = (val & (~0x1FF)) | (lval << 3) | HOP_SWITCH;
	MmioWrite32(SCPLL_FSM_CTL_EXT_ADDR, val);
	ArmDataMemoryBarrier();

	ctl = MmioRead32(SCPLL_CTL_ADDR);
	MmioWrite32(SCPLL_CTL_ADDR, ctl | PLLMODE_NORMAL);
	ArmDataMemoryBarrier();

	/* wait for frequency switch to finish */
	while (MmioRead32(SCPLL_STATUS_ADDR) & 0x1) ;
}

/* this is still a bit weird... */
static 
VOID 
SelectClock(
	unsigned src, 
	unsigned config
)
{
	UINT32 val;

	if (src == SRC_RAW) {
		UINT32 sel = MmioRead32(SPSS_CLK_SEL_ADDR);
		unsigned shift = (sel & 1) ? 8 : 0;

		/* set other clock source to the new configuration */
		val = MmioRead32(SPSS_CLK_CNTL_ADDR);
		val = (val & (~(0x7F << shift))) | (config << shift);
		MmioWrite32(SPSS_CLK_CNTL_ADDR, val);

		/* switch to other clock source */
		MmioWrite32(SPSS_CLK_SEL_ADDR, sel ^ 1);

		ArmDataMemoryBarrier(); /* necessary? */
	}

	/* switch to new source */
	val = MmioRead32(SPSS_CLK_SEL_ADDR) & (~6);
	MmioWrite32(SPSS_CLK_SEL_ADDR, val | ((src & 3) << 1));
}

static 
unsigned 
FindSpeed(VOID)
{
	UINT32 sel, val;

	sel = MmioRead32(SPSS_CLK_SEL_ADDR);
	switch ((sel & 6) >> 1) {
	case 1:
		val = MmioRead32(SCPLL_FSM_CTL_EXT_ADDR);
		val = (val >> 3) & 0x3f;
		return val * 38400;
	case 2:
		return 128000;
	default:
        DEBUG((EFI_D_INFO | EFI_D_LOAD, "AcpuFindSpeed: failed, spinning forever!\n"));
		for(;;);
		return 0;
	}
}

VOID 
InitAcpuClock(int freq_num)
{
	if (InitDone)
		return;

	unsigned init_khz;
	init_khz = FindSpeed();
	/*
	 * request the modem pll, and then drop it. We don't want to keep a
	 * ref to it, but we do want to make sure that it is initialized at
	 * this point. The ARM9 will ensure that the MPLL is always on
	 * once it is fully booted, but it may not be up by the time we get
	 * to here. So, our pll_request for it will block until the mpll is
	 * actually up. We want it up because we will want to use it as a
	 * temporary step during frequency scaling.
	 */
	pcom_pll_request(PCOM_MODEM_PLL, 1);
	pcom_pll_request(PCOM_MODEM_PLL, 0);

	if (!(MmioRead32(MSM_CLK_CTL_BASE + 0x300) & 1)) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "AcpuclkInit: MPLL IS NOT ON!!! RUN AWAY!!\n"));
		InitDone = 1;
		for(;;); /* DO NOT RETURN */
	}

	/* 
	 * Move to 768MHz for boot, which is a safe frequency
	 * for all versions of Scorpion at the moment.
	 */
	current_speed = (struct clkctl_acpu_speed *) &acpu_freq_tbl[freq_num];

	/*
	 * Bootloader needs to have SCPLL operating, but we're
	 * going to step over to the standby clock and make sure
	 * we select the right frequency on SCPLL and then
	 * step back to it, to make sure we're sane here.
	 */
	SelectClock(acpu_stby->clk_sel, acpu_stby->clk_cfg);
	ScpllPowerDown();
	ScpllSetFreq(current_speed->sc_l_value);
	SelectClock(SRC_SCPLL, 0);
	InitDone = 1;
	
	return;
}

UINTN
AcpuClkGetRate()
{
	return (InitDone == 1 ? current_speed->acpu_khz : 998001);
}