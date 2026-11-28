#
#  Copyright (c) 2018, Linaro Limited. All rights reserved.
#
#  This program and the accompanying materials
#  are licensed and made available under the terms and conditions of the BSD License
#  which accompanies this distribution.  The full text of the license may be found at
#  http://opensource.org/licenses/bsd-license.php
#
#  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
#  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.
#
#

#include <AsmMacroLib.h>
#include <Library/ArmLib.h>

ASM_FUNC(ArmPlatformPeiBootAction)
  /* Do some cpu setup - scorpion needed bits +
   * uefi cpu setup from PrimeG2Pkg
	 * (cleaned up by feherneoh)
   *
	 *		3322 2222 2222 1111 1111 1100 0000 0000
	 *		1098 7654 3210 9876 5432 1098 7654 3210
	 * Clear bits	---- ---- ---- ---- ?-V- --RS ---- -CAM
	 * Set bits	---- ---- ---- ---- ---I ---- ---- ----
	*/
	mrc		p15, 0, r0, c1, c0, 0		// read SCTLR
	bic		r0, r0, #0x0000A300
	bic		r0, r0, #0x00000007
	orr		r0, r0, #0x00001000
	mcr		p15, 0, r0, c1, c0, 0		// write SCTLR

	// Martijn Stolk's code so kernel will not crash. aux control register
	mrc		p15, 0, r0, c1, c0, 1		// read ACTLR
	bic		r0, r0, #0x40
	bic		r0, r0, #0x200000
	mcr		p15, 0, r0, c1, c0, 1		// write ACTLR

	// Invalidate the UTLB
	mov		r0, #0
	mcr		p15, 0, r0, c8, c7, 0

	// Clean and invalidate cache - Ensure pipeline flush
	mov		r0, #0
	dsb
	isb
  bx    lr
