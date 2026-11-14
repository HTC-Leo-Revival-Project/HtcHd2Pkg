/*
 * Copyright (c) 2009, Google Inc.
 * All rights reserved.
 * Copyright (c) 2011-2012, ARM Limited. All rights reserved.
 * Copyright (c) 2015, The EFIDroid Project. All rights reserved.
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

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/ArmLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include <Protocol/UsbFunctionIo.h>
#include <IndustryStandard/Usb.h>

#include <Library/Udc.h>

#include "FastbootApp.h"

STATIC EFI_EVENT mExitBootServicesEvent;
STATIC EFI_EVENT mUsbOnlineEvent = NULL;
STATIC EFI_EVENT txn_done = NULL;

EFI_USBFN_IO_PROTOCOL  *gUsbFnIo = NULL;

static unsigned mFastbootState = STATE_OFFLINE;

STATIC VOID 
FastbootNotify(
	struct udc_gadget *Gadget, 
	unsigned Event)
{
	if (Event == UDC_EVENT_ONLINE) {
        gBS->SignalEvent (mUsbOnlineEvent);
	}
}

static struct udc_device surf_udc_device = {
	.vendor_id	= 0x18d1,
	.product_id	= 0x0D02,
	.version_id	= 0x0001,
	.manufacturer	= "HTC",
	.product	= "LEO EDK2",
};

static struct udc_gadget fastboot_gadget = {
	.notify		= FastbootNotify,
	.ifc_class	= 0xff,
	.ifc_subclass	= 0x42,
	.ifc_protocol	= 0x03,
	.ifc_endpoints	= 2,
	.ifc_string	= "fastboot",
	//.ept		= fastboot_endpoints,
};

static 
VOID 
FastbootHandler(
	void *arg
)
{
	for (;;) {
        UINTN EventIndex;

        gBS->WaitForEvent (1, &mUsbOnlineEvent, &EventIndex);
		//FastbootCommandLoop();
		if (mFastbootState==STATE_STOP || mFastbootState==STATE_STOPPED)
      		break;
	}
}

EFI_STATUS 
EFIAPI
StartFastboot(
	IN EFI_HANDLE ImageHandle, 
	IN EFI_SYSTEM_TABLE *SystemTable)
{
	EFI_STATUS Status = EFI_SUCCESS;

	DEBUG((EFI_D_INFO | EFI_D_LOAD, "FastbootApp: Start\n"));

	Status = gBS->CreateEvent (0, TPL_CALLBACK, NULL, NULL, &mUsbOnlineEvent);
	ASSERT_EFI_ERROR (Status);

	//Status = gBS->CreateEvent (0, TPL_CALLBACK, NULL, NULL, &txn_done);
    //ASSERT_EFI_ERROR(Status);

	// Find the interrupt controller protocol.  ASSERT if not found.
  	Status = gBS->LocateProtocol (&gEfiUsbFunctionIoProtocolGuid, NULL, (VOID **)&gUsbFnIo);
  	ASSERT_EFI_ERROR (Status);

	// Init
	Status = gUsbFnIo->StartController(gUsbFnIo);
	ASSERT_EFI_ERROR(Status);
		
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "Controller Initialized\n"));

	FastbootHandler(NULL); // we don't use threads so just loop

	if (mFastbootState!=STATE_STOPPED) {
    	Status = gBS->CloseEvent(mExitBootServicesEvent);
    	gUsbFnIo->StopController(gUsbFnIo);
		ASSERT_EFI_ERROR(Status);
  	}

	return EFI_SUCCESS;
}