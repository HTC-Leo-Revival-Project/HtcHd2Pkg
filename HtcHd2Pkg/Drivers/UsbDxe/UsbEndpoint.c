#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

#include <IndustryStandard/Usb.h>
#include "UsbDxe.h"

EFI_STATUS
SendEpCommand (
  IN  HSUSB_DEV *Dev,
  IN  UINT8     PhysEpNum,
  IN  UINT32    Command,
  IN  UINT32    Param0,
  IN  UINT32    Param1,
  IN  UINT32    Param2,
  OUT UINT32   *CommandRegister OPTIONAL
  )
{
  return EFI_UNSUPPORTED;
}

EFI_STATUS
EnableEndpoint (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN UINT8     EpType,
  IN UINT16    MaxPacketSize,
  IN BOOLEAN   Modify
  )
{
  return EFI_UNSUPPORTED;
}

VOID
DisableEndpoint (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum
  )
{
}