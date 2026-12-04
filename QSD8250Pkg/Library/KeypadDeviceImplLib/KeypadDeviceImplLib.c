#include <PiDxe.h>

#include <Library/KeypadDeviceImplLib.h>
#include <Library/KeypadDeviceHelperLib.h>
#include <Protocol/KeypadDevice.h>
#include <Protocol/EmbeddedGpio.h>

EMBEDDED_GPIO *gGpio;

typedef enum {
  KEY_DEVICE_TYPE_UNKNOWN,

  KEY_DEVICE_TYPE_LEGACY,
  KEY_DEVICE_TYPE_KEYMATRIX,
} KEY_DEVICE_TYPE;

typedef struct {
  KEY_CONTEXT     EfiKeyContext;
  BOOLEAN         IsValid;
  KEY_DEVICE_TYPE DeviceType;

  // gpio
  UINT8   Gpio;
  BOOLEAN ActiveLow;

  // gpio keymatrix

  UINT8 GpioIn;
  UINT8 GpioOut;
} KEY_CONTEXT_PRIVATE;

STATIC KEY_CONTEXT_PRIVATE KeyContextVolumeUp;
STATIC KEY_CONTEXT_PRIVATE KeyContextVolumeDown;
STATIC KEY_CONTEXT_PRIVATE KeyContextDial;
STATIC KEY_CONTEXT_PRIVATE KeyContextHome;
STATIC KEY_CONTEXT_PRIVATE KeyContextWindows;
STATIC KEY_CONTEXT_PRIVATE KeyContextBack;
STATIC KEY_CONTEXT_PRIVATE KeyContextPower;

STATIC KEY_CONTEXT_PRIVATE* KeyList[] = {
  &KeyContextVolumeUp,
  &KeyContextVolumeDown,
  &KeyContextDial,
  &KeyContextHome,
  &KeyContextWindows,
  &KeyContextBack,
  &KeyContextPower
};

STATIC
VOID 
KeypadInitializeKeyContextPrivate(
  KEY_CONTEXT_PRIVATE *Context
)
{
  Context->IsValid     = FALSE;
  Context->Gpio        = 0;
  Context->GpioOut     = 0;
  Context->GpioIn      = 0;
  Context->DeviceType  = KEY_DEVICE_TYPE_UNKNOWN;
  Context->ActiveLow   = FALSE;
}

STATIC
KEY_CONTEXT_PRIVATE*
KeypadKeyCodeToKeyContext (
  UINT32 KeyCode
  )
{
  if (KeyCode == 114)
    return &KeyContextVolumeUp;
  else if (KeyCode == 115)
    return &KeyContextVolumeDown;
  else if (KeyCode == 116)
    return &KeyContextDial;
  else if (KeyCode == 117)
    return &KeyContextHome;
  else if (KeyCode == 118)
    return &KeyContextWindows;
  else if (KeyCode == 119)
    return &KeyContextBack;
  else if (KeyCode == 120)
    return &KeyContextPower;
  else
    return NULL;
}

RETURN_STATUS
EFIAPI
KeypadDeviceImplConstructor (
  VOID
  )
{
  EFI_STATUS Status = EFI_SUCCESS;
  UINTN                          Index;
  KEY_CONTEXT_PRIVATE            *StaticContext;

  // Find the gpio controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gEmbeddedGpioProtocolGuid, NULL, (VOID **)&gGpio);
  ASSERT_EFI_ERROR (Status);

  // Reset all keys
  for (Index=0; Index<ARRAY_SIZE(KeyList); Index++) {
    KeypadInitializeKeyContextPrivate (KeyList[Index]);
  }

  // Configure keys

  // volume up button
  StaticContext              = KeypadKeyCodeToKeyContext(114);
  StaticContext->DeviceType  = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut     = 33;
  StaticContext->GpioIn      = 42;
  StaticContext->ActiveLow   = 0x1 & 0x1;
  StaticContext->IsValid     = TRUE;

  // volume down button
  StaticContext              = KeypadKeyCodeToKeyContext(115);
  StaticContext->DeviceType  = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut     = 33;
  StaticContext->GpioIn      = 41;
  StaticContext->ActiveLow   = 0x1 & 0x1;
  StaticContext->IsValid     = TRUE;

  // dial button
  StaticContext             = KeypadKeyCodeToKeyContext(116);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut    = 32;
  StaticContext->GpioIn     = 41;
  StaticContext->ActiveLow  = 0x1 & 0x1;
  StaticContext->IsValid    = TRUE;

  // home button
  StaticContext             = KeypadKeyCodeToKeyContext(117);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut    = 31;
  StaticContext->GpioIn     = 41;
  StaticContext->ActiveLow  = 0x1 & 0x1;
  StaticContext->IsValid    = TRUE;

  // windows button
  StaticContext             = KeypadKeyCodeToKeyContext(118);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut    = 32;
  StaticContext->GpioIn     = 42;
  StaticContext->ActiveLow  = 0x1 & 0x1;
  StaticContext->IsValid    = TRUE;

  // back button
  StaticContext             = KeypadKeyCodeToKeyContext(119);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_KEYMATRIX;
  StaticContext->GpioOut    = 31;
  StaticContext->GpioIn     = 42;
  StaticContext->ActiveLow  = 0x1 & 0x1;
  StaticContext->IsValid    = TRUE;

  // power button
  StaticContext             = KeypadKeyCodeToKeyContext(120);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_LEGACY;
  StaticContext->Gpio       = 94;
  StaticContext->ActiveLow  = 0x1 & 0x1;
  StaticContext->IsValid    = TRUE;

  return RETURN_SUCCESS;
}

EFI_STATUS EFIAPI KeypadDeviceImplReset (KEYPAD_DEVICE_PROTOCOL *This)
{
  LibKeyInitializeKeyContext(&KeyContextVolumeUp.EfiKeyContext);
  KeyContextVolumeUp.EfiKeyContext.KeyData.Key.ScanCode = SCAN_UP;

  LibKeyInitializeKeyContext(&KeyContextVolumeDown.EfiKeyContext);
  KeyContextVolumeDown.EfiKeyContext.KeyData.Key.ScanCode = SCAN_DOWN;

  LibKeyInitializeKeyContext(&KeyContextDial.EfiKeyContext);
  KeyContextDial.EfiKeyContext.KeyData.Key.ScanCode = SCAN_F10;

  LibKeyInitializeKeyContext(&KeyContextHome.EfiKeyContext);
  KeyContextHome.EfiKeyContext.KeyData.Key.ScanCode = SCAN_HOME;

  LibKeyInitializeKeyContext(&KeyContextWindows.EfiKeyContext);
  KeyContextWindows.EfiKeyContext.KeyData.Key.ScanCode = SCAN_F8;

  LibKeyInitializeKeyContext(&KeyContextBack.EfiKeyContext);
  KeyContextBack.EfiKeyContext.KeyData.Key.ScanCode = SCAN_ESC;

  LibKeyInitializeKeyContext(&KeyContextPower.EfiKeyContext);
  KeyContextWindows.EfiKeyContext.KeyData.Key.ScanCode = SCAN_NULL;
  KeyContextPower.EfiKeyContext.KeyData.Key.UnicodeChar = CHAR_CARRIAGE_RETURN;

  return EFI_SUCCESS;
}

EFI_STATUS KeypadDeviceImplGetKeys (KEYPAD_DEVICE_PROTOCOL *This, KEYPAD_RETURN_API *KeypadReturnApi, UINT64 Delta)
{
  EFI_STATUS Status = EFI_SUCCESS;
  UINTN    GpioStatus;
  BOOLEAN  IsPressed;
  UINTN    Index;

  for (Index = 0; Index < (sizeof(KeyList) / sizeof(KeyList[0])); Index++) {
    KEY_CONTEXT_PRIVATE *Context = KeyList[Index];
      
    // check if this is a valid key
    if (Context->IsValid == FALSE)
        continue;

    // get status
    if (Context->DeviceType == KEY_DEVICE_TYPE_LEGACY) {
        Status = gGpio->Get(gGpio, Context->Gpio, &GpioStatus);
    } else if (Context->DeviceType == KEY_DEVICE_TYPE_KEYMATRIX) {
        Status = gGpio->SetPull(gGpio, Context->GpioOut, 0);
        Status = gGpio->Get(gGpio, Context->GpioIn, &GpioStatus);
    } else {
        continue;
    }

    // update key status
    IsPressed = (GpioStatus ? 1 : 0) ^ Context->ActiveLow;

    if (Context->DeviceType == KEY_DEVICE_TYPE_KEYMATRIX) {
        Status = gGpio->SetPull(gGpio, Context->GpioOut, 1);
    }
    LibKeyUpdateKeyStatus(&Context->EfiKeyContext, KeypadReturnApi, IsPressed, Delta);
  }

  return EFI_SUCCESS;
}
