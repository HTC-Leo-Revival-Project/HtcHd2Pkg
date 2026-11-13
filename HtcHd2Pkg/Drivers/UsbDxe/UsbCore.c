#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DxeServicesTableLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include "UsbDxe.h"

VOID *
AllocateDmaBuffer (
  IN  UINTN                 Size,
  OUT EFI_PHYSICAL_ADDRESS *PhysicalAddress)
{
  EFI_STATUS Status;
  VOID      *Buffer;
  UINTN      Pages = EFI_SIZE_TO_PAGES (Size);

  Buffer = AllocateAlignedPages (Pages, SIZE_4KB);
  if (Buffer == NULL) {
    return NULL;
  }

  ZeroMem (Buffer, EFI_PAGES_TO_SIZE (Pages));

  Status = gDS->SetMemorySpaceAttributes ((EFI_PHYSICAL_ADDRESS)(UINTN)Buffer, EFI_PAGES_TO_SIZE (Pages), EFI_MEMORY_UC);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "HSUSB: Failed to set memory attribs! Status = %r\n", Status));
    FreeAlignedPages (Buffer, Pages);
    return NULL;
  }

  if (PhysicalAddress != NULL) {
    *PhysicalAddress = (EFI_PHYSICAL_ADDRESS)(UINTN)Buffer;
  }

  return Buffer;
}

VOID
FreeDmaBuffer (
  IN VOID  *Buffer,
  IN UINTN  Size)
{
  UINTN Pages = EFI_SIZE_TO_PAGES (Size);

  if (Buffer == NULL) {
    return;
  }

  gDS->SetMemorySpaceAttributes ((EFI_PHYSICAL_ADDRESS)(UINTN)Buffer, EFI_PAGES_TO_SIZE (Pages), EFI_MEMORY_WB);

  FreeAlignedPages (Buffer, Pages);
}

/*STATIC
EFI_STATUS
SoftReset (IN HSUSB_DEV *Dev)
{
  return EFI_UNSUPPORTED;
}

STATIC
VOID
PhyInterfaceSetup (IN HSUSB_DEV *Dev)
{

}

STATIC
VOID
FrameLengthAdjust (IN HSUSB_DEV *Dev)
{
}*/

VOID
EventBufferSetup (IN HSUSB_DEV *Dev)
{
  
}

VOID
EventBufferCleanup (IN HSUSB_DEV *Dev)
{

}

EFI_STATUS
RunStop (
  IN HSUSB_DEV *Dev,
  IN BOOLEAN   Run
  )
{
  return EFI_UNSUPPORTED;
}

EFI_STATUS
CoreInit (IN HSUSB_DEV *Dev)
{
  return EFI_UNSUPPORTED;
}

VOID
CoreExit (IN HSUSB_DEV *Dev)
{

}
