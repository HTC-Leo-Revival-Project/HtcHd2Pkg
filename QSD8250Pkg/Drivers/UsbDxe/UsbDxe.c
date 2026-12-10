#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/ChargingLib.h>

#include <Chipset/hsusb.h>
#include <IndustryStandard/Usb.h>

#include <Protocol/HardwareInterrupt.h>
#include <Protocol/UsbFunctionIo.h>

#include "UsbDxe.h"

// Cached interrupt vector
volatile UINTN  gVector;

// Cached copy of the Hardware Interrupt protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;

BOOLEAN IsControllerInitialized = FALSE;
BOOLEAN IsHighSpeed = FALSE;
CHAR8 UsbConfigValue = 0; //??

EFI_EVENT UsbChargerEvent = NULL;

/* check if USB cable is connected
 *
 * RETURN: If cable connected return 1
 * If cable disconnected return 0
 */
BOOLEAN 
IsUsbConnected(void)
{
	/*Verify B Session Valid Bit to verify vbus status */
	if (B_SESSION_VALID & MmioRead32(USB_OTGSC)) {
		return TRUE;
	} else {
		return FALSE;
	}
}

BOOLEAN 
IsAcOnline() 
{
	return !!((MmioRead32(USB_PORTSC) & PORTSC_LS) == PORTSC_LS);
}

VOID
EFIAPI
UsbInterruptHandler (
  IN  HARDWARE_INTERRUPT_SOURCE   Source,
  IN  EFI_SYSTEM_CONTEXT          SystemContext
  )
{
  UINTN n = MmioRead32(USB_USBSTS);
  MmioWrite32(USB_USBSTS, n); //Ack
    
  n &= (STS_SLI | STS_URI | STS_PCI | STS_UI | STS_UEI);

  if (n == 0) {
	  goto end;
  }

  if (n & STS_URI) {
    MmioWrite32(USB_ENDPTCOMPLETE, MmioRead32(USB_ENDPTCOMPLETE)); //Ack
    MmioWrite32(USB_ENDPTSETUPSTAT, MmioRead32(USB_ENDPTSETUPSTAT));
    MmioWrite32(USB_ENDPTFLUSH, 0xffffffff);
    //MmioWrite32(USB_ENDPTCTRL(1), 0);
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Reset\n"));
    // TODO: notify gadget
    // Notify charging
    SetUsbState(USB_DISCONNECTED);
    SetChargerState(CHG_OFF);
    gBS->SignalEvent (UsbChargerEvent);
  }
  if (n & STS_SLI) {
	  DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Suspend\n"));
    if(IsUsbConnected()) {
      SetUsbState(USB_CONNECTED);
      SetChargerState(CHG_USB_HIGH);
      gBS->SignalEvent (UsbChargerEvent);
    }
	}
  if (n & STS_PCI) {
	  DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbInterrupt: Portchange\n"));
	  UINTN Speed = (MmioRead32(USB_PORTSC) >> 26) & 3;
	  if( Speed == 2 ) {
      IsHighSpeed = TRUE;
	  } else {
      IsHighSpeed = FALSE;
	  }
    if(IsUsbConnected()) {
      SetUsbState(USB_CONNECTED);
      SetChargerState(UsbConfigValue ? CHG_USB_HIGH : CHG_USB_LOW);
      gBS->SignalEvent (UsbChargerEvent);
    }
    else {
      // To be safe
      SetUsbState(USB_DISCONNECTED);
      SetChargerState(CHG_OFF);
      gBS->SignalEvent (UsbChargerEvent);
    }
  }
  if ((n & STS_UI) || (n & STS_UEI)) {
    n = MmioRead32(USB_ENDPTSETUPSTAT);
    /*if (n & EPT_RX(0)) {
      handle_setup(ep0out);
    }*/

    n = MmioRead32(USB_ENDPTCOMPLETE);
    if (n != 0) {
      MmioWrite32(USB_ENDPTCOMPLETE, n);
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

  // Prevent DUP initialization
  if(IsControllerInitialized) {
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "UsbDxe: Controller already inited\n"));
    goto end;
  }

  /* go to RUN mode (D+ pullup enable) */
  MmioWrite32(USB_USBCMD, 0x00080001);

  gVector = FixedPcdGet32(PcdMsmUsbInterrupt);

  // Install interrupt handler
  Status = gInterrupt->RegisterInterruptSource (gInterrupt, gVector, UsbInterruptHandler);
  ASSERT_EFI_ERROR (Status);

  MmioWrite32(USB_USBINTR, STS_URI | STS_SLI | STS_UI | STS_PCI);

  /* TODO: PHY init*/
  IsControllerInitialized = TRUE;

end:
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
StopController (IN EFI_USBFN_IO_PROTOCOL *This)
{
  EFI_STATUS Status = EFI_SUCCESS;

  // Disable USB interrupt
  MmioWrite32(USB_USBINTR, 0);
  Status = gInterrupt->DisableInterruptSource(gInterrupt, gVector);
  ASSERT_EFI_ERROR (Status);

  /* Disable pullup */
  MmioWrite32(USB_USBCMD, 0x00080000);
  MicroSecondDelay(10);
  IsControllerInitialized = FALSE;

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

  Dev = AllocateZeroPool (sizeof (HSUSB_DEV));
  if (Dev == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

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

  // Find the interrupt controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gHardwareInterruptProtocolGuid, NULL, (VOID **)&gInterrupt);
  ASSERT_EFI_ERROR (Status);

  UsbChargerEvent = GetChargerEvent();

  Status = gBS->InstallMultipleProtocolInterfaces (&Dev->Handle,
                                                   &gEfiUsbFunctionIoProtocolGuid, &Dev->UsbfnIo,
                                                   NULL);

  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to install USB Function IO Protocol! Status = %r\n", Status));
    goto Failure;
  }

  return EFI_SUCCESS;

Failure:
  return Status;
}