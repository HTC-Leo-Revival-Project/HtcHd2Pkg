#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

#include <Chipset/iomap.h>
#include <Chipset/hsusb.h>
#include <IndustryStandard/Usb.h>

#include <Protocol/HardwareInterrupt.h>
//#include <Protocol/EFIChipInfo.h>

#include "UsbDxe.h"

// Cached copy of the Hardware Interrupt protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;

// Cached interrupt vector
volatile UINTN  gVector;

/*EFI_STATUS
StartTransfer (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN UINT64    BufferPhys,
  IN UINT32    Length,
  IN UINT32    TrbType
  )
{
  return EFI_UNSUPPORTED;
}

VOID
EndTransfer (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum
  )
{
}

EFI_STATUS
SetHalt (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN BOOLEAN   Stall
  )
{
  return EFI_UNSUPPORTED;
}

VOID
Ep0OutStart (IN HSUSB_DEV *Dev)
{
}

VOID
ResetState (IN HSUSB_DEV *Dev)
{
}

VOID
Ep0StallAndRestart (IN HSUSB_DEV *Dev)
{
}

EFI_STATUS
ProcessEvents (IN HSUSB_DEV *Dev)
{
  return EFI_UNSUPPORTED;
}

BOOLEAN
PopMessage (
  IN  HSUSB_DEV     *Dev,
  OUT HSUSB_MESSAGE *Message
  )
{
  return EFI_UNSUPPORTED;
}*/

#if 0
struct udc_descriptor *desc;
	unsigned char *data;
	unsigned size;

	dprintf(ALWAYS, "udc_start()\n");

	

	if (!the_device) {
		dprintf(CRITICAL, "udc cannot start before init\n");
		return -1;
	}
	if (!the_gadget) {
		dprintf(CRITICAL, "udc has no gadget registered\n");
		return -1;
	}

	/* create our device descriptor */
	desc = udc_descriptor_alloc(TYPE_DEVICE, 0, 18);
	data = desc->data;
	data[2] = 0x10; /* usb spec rev 2.10 */
	data[3] = 0x02;
	data[4] = 0x00; /* class */
	data[5] = 0x00; /* subclass */
	data[6] = 0x00; /* protocol */
	data[7] = 0x40; /* max packet size on ept 0 */
	memcpy(data + 8, &the_device->vendor_id, sizeof(short));
	memcpy(data + 10, &the_device->product_id, sizeof(short));
	memcpy(data + 12, &the_device->version_id, sizeof(short));
	data[14] = udc_string_desc_alloc(the_device->manufacturer);
	data[15] = udc_string_desc_alloc(the_device->product);
	data[16] = udc_string_desc_alloc(the_device->serialno);
	data[17] = 1; /* number of configurations */
	udc_descriptor_register(desc);

	/* create our configuration descriptor */
	size = 9 + udc_ifc_desc_size(the_gadget);
	desc = udc_descriptor_alloc(TYPE_CONFIGURATION, 0, size);
	data = desc->data;
	data[0] = 0x09;
	data[2] = size;
	data[3] = size >> 8;
	data[4] = 0x01; /* number of interfaces */
	data[5] = 0x01; /* configuration value */
	data[6] = 0x00; /* configuration string */
	data[7] = 0x80; /* attributes */
	data[8] = 0x80; /* max power (250ma) -- todo fix this */
	udc_ifc_desc_fill(the_gadget, data + 9);
	udc_descriptor_register(desc);

        /* go to RUN mode (D+ pullup enable) */
	writel(0x00080001, USB_USBCMD);
	/*register_int_handler(INT_USB_HS, udc_interrupt, (void*) 0);
	unmask_interrupt(INT_USB_HS);*/
	// Install interrupt handler
  	Status = gInterrupt->RegisterInterruptSource(gInterrupt, INT_USB_HS, UdcInterrupt);
  	ASSERT_EFI_ERROR (Status);
  	Status = gInterrupt->EnableInterruptSource(gInterrupt, INT_USB_HS);
  	ASSERT_EFI_ERROR (Status);
	
	writel(STS_URI | STS_SLI | STS_UI | STS_PCI, USB_USBINTR);
	return 0;
#endif

static 
VOID 
SetSpeed()
{
	//Add tpl stuff
	//switch ((MmioRead32(USB_PORTSC) >> 26 ) & PORTSC_PSPD_MASK) {
  switch (MmioRead32(USB_PORTSC) & PORTSC_PSPD_MASK) {
	case PORTSC_PSPD_FS:
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "Portchange: USB_SPEED_FULL\n"));
		//ui->gadget.speed = USB_SPEED_FULL;
		break;
	case PORTSC_PSPD_LS:
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "Portchange: USB_SPEED_LOW\n"));
		//ui->gadget.speed = USB_SPEED_LOW;
		break;
	case PORTSC_PSPD_HS:
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "Portchange: USB_SPEED_HIGH\n"));
		//ui->gadget.speed = USB_SPEED_HIGH;
		break;
	}
}

VOID
EFIAPI
UsbInterruptHandler (
  IN  HARDWARE_INTERRUPT_SOURCE   Source,
  IN  EFI_SYSTEM_CONTEXT          SystemContext
  )
{
  DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: We got an interrupt\n"));

  UINTN n = MmioRead32(USB_USBSTS);
	MmioWrite32(USB_USBSTS, n); //Ack interrupt?
    
	n &= (STS_SLI | STS_URI | STS_PCI | STS_UI | STS_UEI);

	if (n == 0) {
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Bogus?\n"));
		goto end;
	}

  if (n & STS_PCI) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Portchange\n"));
    SetSpeed();
    // TODO: Notify charging
	}

  if (n & STS_URI) {
    MmioWrite32(USB_ENDPTSETUPSTAT, MmioRead32(USB_ENDPTSETUPSTAT));
		MmioWrite32(USB_ENDPTCOMPLETE, MmioRead32(USB_ENDPTCOMPLETE)); //Ack
		MmioWrite32(USB_ENDPTFLUSH, 0xffffffff);
		MmioWrite32(USB_ENDPTCTRL(1), 0);
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Reset\n"));
    // TODO: Notify endpoint offline
  }
  if (n & STS_SLI) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Suspend\n"));
    // TODO: Notify endpoint suspend
	}
	if (n & STS_UEI) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "<UEI %x>\n", MmioRead32(USB_ENDPTCOMPLETE)));
	}
  if ((n & STS_UI) || (n & STS_UEI)) {
		n = MmioRead32(USB_ENDPTSETUPSTAT);
		/*if (n & EPT_RX(0)) {
			handle_setup(ep0out); // this notifies the gadget
		}*/

		n = MmioRead32(USB_ENDPTCOMPLETE);
		if (n != 0) {
			MmioWrite32(USB_ENDPTCOMPLETE, n);// Ack
		}

    // TODO: Handle endpoints
		/*for (ept = ept_list; ept; ept = ept->next){
			if (n & ept->bit) {
				handle_ept_complete(ept);
			}
		}*/
	}
end:
  // signal end of interrupt
  gInterrupt->EndOfInterrupt (gInterrupt, Source);
}

STATIC
EFI_STATUS
EFIAPI
StartController (IN EFI_USBFN_IO_PROTOCOL *This)
{

  EFI_STATUS Status;
  //USBFN_DEV  *Dev;

  /* go to RUN mode (D+ pullup enable) */
	MmioWrite32(USB_USBCMD, 0x00080001);

  // Find the interrupt controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gHardwareInterruptProtocolGuid, NULL, (VOID **)&gInterrupt);
  ASSERT_EFI_ERROR (Status);

  gVector = FixedPcdGet32(PcdMsmUsbInterrupt);

  // Install interrupt handler
  Status = gInterrupt->RegisterInterruptSource (gInterrupt, gVector, UsbInterruptHandler);
  ASSERT_EFI_ERROR (Status);

  MmioWrite32(USB_USBINTR, STS_URI | STS_SLI | STS_UI | STS_PCI);

  return EFI_SUCCESS;

  /*

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Dev = DWC3_DEV_FROM_PROTOCOL (This);

  if (Dev->Started) {
    return EFI_SUCCESS;
  }

  Status = UsbfnPlatformPhyInit ();
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "DWC3: Failed to initialise the USB PHY! Status = %r\n", Status));
    return Status;
  }

  Status = Dwc3CoreInit (Dev);
  if (EFI_ERROR (Status)) {
    UsbfnPlatformPhyExit ();
    return Status;
  }

  Dev->Started          = TRUE;
  Dev->MessageHead      = 0;
  Dev->MessageTail      = 0;
  Dev->EventTraceBudget = DWC3_EVENT_TRACE_BUDGET;*/
}

STATIC
EFI_STATUS
EFIAPI
StopController (IN EFI_USBFN_IO_PROTOCOL *This)
{
  EFI_STATUS Status = EFI_SUCCESS;

  // Disable USB int
  MmioWrite32(USB_USBINTR, 0);
	Status = gInterrupt->DisableInterruptSource(gInterrupt, gVector);
	ASSERT_EFI_ERROR (Status);

   /* Disable pullup */
	MmioWrite32(USB_USBCMD, 0x00080000);

	MicroSecondDelay(10);

  /*USBFN_DEV *Dev;
  UINT8     Index;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Dev = DEV_FROM_PROTOCOL (This);

  if (!Dev->Started) {
    return EFI_SUCCESS;
  }

  RunStop (Dev, FALSE);

  for (Index = 0; Index < Dev->NumPhysicalEps; Index++) {
    DisableEndpoint (Dev, Index);
  }

  CoreExit (Dev);
  UsbfnPlatformPhyExit ();

  Dev->Started     = FALSE;
  Dev->Speed       = UsbBusSpeedUnknown;
  Dev->MessageHead = 0;
  Dev->MessageTail = 0;*/

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
InitUsbDriver (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_STATUS Status;
  HSUSB_DEV  *Dev;
  //UINT8      Index;

  Dev = AllocateZeroPool (sizeof (HSUSB_DEV));
  if (Dev == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }
/*
  Status = UsbfnPlatformGetData (&Dev->Platform);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, ": Unsupported platform! Status = %r\n", Status));
    FreePool (Dev);
    return Status;
  }

  Dev->Signature      = HSUSB_DEV_SIGNATURE;
  Dev->Base           = Dev->Platform.ControllerBase;
  Dev->NumPhysicalEps = HSUSB_MAX_PHYSICAL_EP;
  Dev->Speed          = UsbBusSpeedUnknown;

  Dev->EventBuffer = AllocateDmaBuffer (HSUSB_EVENT_BUFFER_SIZE, &Dev->EventBufferPhys);
  if (Dev->EventBuffer == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Failure;
  }

  Dev->Ep0Buffer = AllocateDmaBuffer (HSUSB_EP0_BOUNCE_SIZE, &Dev->Ep0BufferPhys);
  if (Dev->Ep0Buffer == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Failure;
  }

  for (Index = 0; Index < HSUSB_MAX_PHYSICAL_EP; Index++) {
    Dev->Endpoints[Index].PhysEpNum = Index;

    if (Index == HSUSB_EP0_IN) {
      Dev->Endpoints[Index].TrbPool     = Dev->Endpoints[HSUSB_EP0_OUT].TrbPool;
      Dev->Endpoints[Index].TrbPoolPhys = Dev->Endpoints[HSUSB_EP0_OUT].TrbPoolPhys;
      continue;
    }

    Dev->Endpoints[Index].TrbPool = AllocateDmaBuffer (sizeof (HSUSB_TRB) * HSUSB_TRB_PER_EP,
                                                           &Dev->Endpoints[Index].TrbPoolPhys);
    if (Dev->Endpoints[Index].TrbPool == NULL) {
      Status = EFI_OUT_OF_RESOURCES;
      goto Failure;
    }
  }*/

  Dev->UsbfnIo.Revision                 = EFI_USBFN_IO_PROTOCOL_REVISION;
  //Dev->UsbfnIo.DetectPort               = DetectPort;
  //Dev->UsbfnIo.ConfigureEnableEndpoints = ConfigureEnableEndpoints;
  //Dev->UsbfnIo.GetEndpointMaxPacketSize = GetEndpointMaxPacketSize;
  //Dev->UsbfnIo.GetDeviceInfo            = GetDeviceInfo;
  //Dev->UsbfnIo.GetVendorIdProductId     = GetVendorIdProductId;
  //Dev->UsbfnIo.AbortTransfer            = AbortTransfer;
  //Dev->UsbfnIo.GetEndpointStallState    = GetEndpointStallState;
  //Dev->UsbfnIo.SetEndpointStallState    = SetEndpointStallState;
  //Dev->UsbfnIo.EventHandler             = EventHandler;
  //Dev->UsbfnIo.Transfer                 = Transfer;
  //Dev->UsbfnIo.GetMaxTransferSize       = GetMaxTransferSize;
  //Dev->UsbfnIo.AllocateTransferBuffer   = AllocateTransferBuffer;
  //Dev->UsbfnIo.FreeTransferBuffer       = FreeTransferBuffer;
  Dev->UsbfnIo.StartController          = StartController;
  Dev->UsbfnIo.StopController           = StopController;
  //Dev->UsbfnIo.SetEndpointPolicy        = SetEndpointPolicy;
  //Dev->UsbfnIo.GetEndpointPolicy        = GetEndpointPolicy;

  Status = gBS->InstallMultipleProtocolInterfaces (&Dev->Handle,
                                                   &gEfiUsbFunctionIoProtocolGuid, &Dev->UsbfnIo,
                                                   NULL);
  //BuildSerialNumber();

  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to install USB Function IO Protocol! Status = %r\n", Status));
    goto Failure;
  }

  return EFI_SUCCESS;

Failure:
  //FreeResources (Dev);

  return Status;
}