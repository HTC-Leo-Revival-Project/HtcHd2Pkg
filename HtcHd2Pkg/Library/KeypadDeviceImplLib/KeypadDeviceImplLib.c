#include <PiDxe.h>

#include <Library/KeypadDeviceImplLib.h>
#include <Library/KeypadDeviceHelperLib.h>
#include <Protocol/KeypadDevice.h>
//#include <Library/GpioLib.h>

typedef enum {
  KEY_DEVICE_TYPE_UNKNOWN,

  KEY_DEVICE_TYPE_GPIO,
} KEY_DEVICE_TYPE;

typedef struct {
  KEY_CONTEXT      EfiKeyContext;
  KEY_DEVICE_TYPE  DeviceType;

  // gpio
  UINT8            Gpio;
  BOOLEAN          ActiveLow;
} KEY_CONTEXT_PRIVATE;

STATIC KEY_CONTEXT_PRIVATE KeyContextUp;
STATIC KEY_CONTEXT_PRIVATE KeyContextDown;

STATIC KEY_CONTEXT_PRIVATE* KeyList[] = {
  &KeyContextUp,
  &KeyContextDown
};

STATIC
VOID
KeypadInitializeKeyContextPrivate (
  KEY_CONTEXT_PRIVATE  *Context
  )
{
  Context->Gpio = 0;
  Context->DeviceType = KEY_DEVICE_TYPE_UNKNOWN;
  Context->ActiveLow = FALSE;
}

STATIC
KEY_CONTEXT_PRIVATE*
KeypadKeyCodeToKeyContext (
  UINT32 KeyCode
  )
{
  if (KeyCode == 100){
    return &KeyContextUp;
  }else if (KeyCode == 101){
    return &KeyContextDown;
  }else
    return NULL;
}

RETURN_STATUS
EFIAPI
KeypadDeviceImplConstructor (
  VOID
  )
{
  UINTN                          Index;
  KEY_CONTEXT_PRIVATE            *StaticContext;

  // Reset all keys
  for (Index=0; Index<ARRAY_SIZE(KeyList); Index++) {
    KeypadInitializeKeyContextPrivate (KeyList[Index]);
  }

  // Configure keys

  // Vol Up
  StaticContext = KeypadKeyCodeToKeyContext(100);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_GPIO;
  //StaticContext->Gpio = 4;
  StaticContext->ActiveLow = TRUE;

  // Vol Down
  StaticContext = KeypadKeyCodeToKeyContext(101);
  StaticContext->DeviceType = KEY_DEVICE_TYPE_GPIO;
  //StaticContext->Gpio = 4;
  StaticContext->ActiveLow = TRUE;


  return RETURN_SUCCESS;
}

EFI_STATUS EFIAPI KeypadDeviceImplReset (KEYPAD_DEVICE_PROTOCOL *This)
{
  LibKeyInitializeKeyContext(&KeyContextUp.EfiKeyContext);
  KeyContextUp.EfiKeyContext.KeyData.Key.ScanCode = SCAN_UP;

  LibKeyInitializeKeyContext(&KeyContextDown.EfiKeyContext);
  KeyContextDown.EfiKeyContext.KeyData.Key.ScanCode = SCAN_DOWN;

  return EFI_SUCCESS;
}

EFI_STATUS KeypadDeviceImplGetKeys (KEYPAD_DEVICE_PROTOCOL *This, KEYPAD_RETURN_API *KeypadReturnApi, UINT64 Delta)
{
  BOOLEAN  IsPressed;
  UINTN    Index;

    for (Index = 0; Index < (sizeof(KeyList) / sizeof(KeyList[0])); Index++) {
        KEY_CONTEXT_PRIVATE *Context = KeyList[Index];
      

    IsPressed = FALSE;
    // get status
    /*if(GpioPinRead(Context->GpioBank, Context->Gpio) == 1)
    {
      IsPressed = TRUE;
      DEBUG((EFI_D_INFO | EFI_D_LOAD, "IsPressed= %d\n", IsPressed));
    }*/
    //DEBUG((EFI_D_INFO | EFI_D_LOAD, "GpioBank:%u, Gpio:%u, GpioStatus:%u\n", Context->GpioBank, Context->Gpio, GpioStatus));
    //DEBUG((EFI_D_INFO | EFI_D_LOAD, "IsPressed is:%u\n", IsPressed));
    LibKeyUpdateKeyStatus(&Context->EfiKeyContext, KeypadReturnApi, IsPressed, Delta);
  }

  return EFI_SUCCESS;
}
