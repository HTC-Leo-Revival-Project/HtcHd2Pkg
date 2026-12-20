/*
 * Copyright (c) 2008-2009, Google Inc. All rights reserved.
 * Copyright (c) 2009-2010, Code Aurora Forum. All rights reserved.
 * Copyright (c) 2023 - 2026, Htc Leo Revival Project
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UlpiLib.h>
#include <Chipset/hsusb.h>

UINTN
UlpiRead(
	UINTN reg
)
{
	UINTN timeout = 10000;

	/* initiate read operation */
	MmioWrite32(USB_ULPI_VIEWPORT, ULPI_RUN | ULPI_READ | ULPI_ADDR(reg));

	/* wait for completion */
	while ((MmioRead32(USB_ULPI_VIEWPORT) & ULPI_RUN) && (--timeout));
	
	if (!timeout) {
		return -1UL;
	}

	return ULPI_DATA_READ(MmioRead32(USB_ULPI_VIEWPORT));
}

VOID
UlpiWrite (
	UINTN val, 
	UINTN reg
)
{
	UINTN timeout = 10000;
	
	/* initiate write operation */
	MmioWrite32(USB_ULPI_VIEWPORT, ULPI_RUN | ULPI_WRITE | ULPI_ADDR(reg) | ULPI_DATA(val));

	/* wait for completion */
	while ((MmioRead32(USB_ULPI_VIEWPORT) & ULPI_RUN) && (--timeout));
}
