#ifndef _USBFN_HSUSB_DXE_H_
#define _USBFN_HSUSB_DXE_H_

#include <Uefi.h>

#define HSUSB_MAX_PHYSICAL_EP      16 //??
#define HSUSB_MAX_LOGICAL_EP       (HSUSB_MAX_PHYSICAL_EP / 2)

#define HSUSB_MESSAGE_QUEUE_DEPTH  32

#define HSUSB_MAX_TRANSFER_BUFFERS 1 //16 ??

#define HSUSB_DEV_SIGNATURE  SIGNATURE_32 ('U', 'S', 'B', '2')
#define HSUSB_DEV_FROM_PROTOCOL(a) \
  CR (a, HSUSB_DEV, UsbfnIo, HSUSB_DEV_SIGNATURE)

//
// Transfer Request Block
//
#pragma pack(1)
typedef struct {
  UINT32 BufferPtrLow;
  UINT32 BufferPtrHigh;
  UINT32 Size;
  UINT32 Control;
} HSUSB_TRB;
#pragma pack()

typedef struct {
  EFI_USBFN_MESSAGE         Message;
  EFI_USBFN_MESSAGE_PAYLOAD Payload;
} HSUSB_MESSAGE;

typedef struct {
  VOID  *Buffer;
  UINTN  Pages;
} HSUSB_TRANSFER_BUFFER;

typedef enum {
  Ep0StateSetup = 0,
  Ep0StateData,
  Ep0StateStatus
} HSUSB_EP0_STATE;

typedef struct {
  BOOLEAN                      Enabled;
  BOOLEAN                      Stalled;
  BOOLEAN                      TransferStarted;

  UINT8                        PhysEpNum;
  UINT8                        EpType;
  UINT16                       MaxPacketSize;
  UINT8                        ResourceIndex;

  HSUSB_TRB                    *TrbPool;
  EFI_PHYSICAL_ADDRESS         TrbPoolPhys;

  VOID                        *TransferBuffer;
  UINTN                        TransferTrbLength;

  BOOLEAN                      ZeroLengthTermination;
} HSUSB_ENDPOINT;

typedef struct {
  UINT32                       Signature;
  EFI_USBFN_IO_PROTOCOL        UsbfnIo;
  EFI_HANDLE                   Handle;

  //USBFN_PLATFORM_DATA          Platform; // TODO
  UINTN                        Base;
  BOOLEAN                      IsUsb31;
  UINT8                        NumPhysicalEps;

  BOOLEAN                      Started;
  BOOLEAN                      Suspended;
  UINT8                        LinkState;
  EFI_USB_BUS_SPEED            Speed;

  UINT8                       *EventBuffer;
  EFI_PHYSICAL_ADDRESS         EventBufferPhys;
  UINT32                       EventPos;
  UINT32                       EventTraceBudget;

  UINT8                       *Ep0Buffer;
  EFI_PHYSICAL_ADDRESS         Ep0BufferPhys;
  HSUSB_EP0_STATE               Ep0State;

  BOOLEAN                      ThreeStageSetup;

  BOOLEAN                      Ep0ExpectIn;
  BOOLEAN                      Ep0StatusStarted;
  EFI_USB_DEVICE_REQUEST       SetupPacket;
  BOOLEAN                      Ep0Bounced;
  VOID                        *Ep0BounceTarget;
  UINTN                        Ep0BounceLength;

  HSUSB_ENDPOINT                Endpoints[HSUSB_MAX_PHYSICAL_EP];
  HSUSB_TRANSFER_BUFFER         TransferBuffers[HSUSB_MAX_TRANSFER_BUFFERS];

  HSUSB_MESSAGE                 Messages[HSUSB_MESSAGE_QUEUE_DEPTH];
  UINT32                       MessageHead;
  UINT32                       MessageTail;
} HSUSB_DEV;

EFI_STATUS
CoreInit (IN HSUSB_DEV *Dev);

VOID
CoreExit (IN HSUSB_DEV *Dev);

EFI_STATUS
RunStop (
  IN HSUSB_DEV *Dev,
  IN BOOLEAN   Run
  );

VOID
EventBufferSetup (IN HSUSB_DEV *Dev);

VOID
EventBufferCleanup (IN HSUSB_DEV *Dev);

VOID *
AllocateDmaBuffer (
  IN  UINTN                 Size,
  OUT EFI_PHYSICAL_ADDRESS *PhysicalAddress
  );

VOID
FreeDmaBuffer (
  IN VOID  *Buffer,
  IN UINTN  Size
  );

EFI_STATUS
SendEpCommand (
  IN  HSUSB_DEV *Dev,
  IN  UINT8     PhysEpNum,
  IN  UINT32    Command,
  IN  UINT32    Param0,
  IN  UINT32    Param1,
  IN  UINT32    Param2,
  OUT UINT32   *CommandRegister OPTIONAL
  );

EFI_STATUS
EnableEndpoint (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN UINT8     EpType,
  IN UINT16    MaxPacketSize,
  IN BOOLEAN   Modify
  );

VOID
DisableEndpoint (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum
  );

EFI_STATUS
StartTransfer (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN UINT64    BufferPhys,
  IN UINT32    Length,
  IN UINT32    TrbType
  );

VOID
EndTransfer (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum
  );

EFI_STATUS
SetHalt (
  IN HSUSB_DEV *Dev,
  IN UINT8     PhysEpNum,
  IN BOOLEAN   Stall
  );

VOID
Ep0OutStart (IN HSUSB_DEV *Dev);

VOID
ResetState (IN HSUSB_DEV *Dev);

VOID
Ep0StallAndRestart (IN HSUSB_DEV *Dev);

EFI_STATUS
ProcessEvents (IN HSUSB_DEV *Dev);

BOOLEAN
PopMessage (
  IN  HSUSB_DEV     *Dev,
  OUT HSUSB_MESSAGE *Message
  );

#endif /* _USBFNDXE_H_ */