#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/ChargingLib.h>
#include <Library/Gpio.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/EmbeddedGpio.h>

// Cached copy of the GPIO protocol instance
EMBEDDED_GPIO *mGpio = NULL;

static int mChargerState = -1;
BOOLEAN mUsbConnected = FALSE;

EFI_EVENT mChargerNotify;

int GetChargerState()
{
    return mChargerState;
}

BOOLEAN IsUsbStateConnected()
{
    return mUsbConnected;
}

EFI_EVENT GetChargerEvent()
{
    return mChargerNotify;
}

VOID 
SetChargerState(
	enum psy_charger_state state
)
{
	mChargerState = state;
	switch (state) {
		case CHG_USB_LOW:
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, 0);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, GPIO_OUTPUT);
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, 0);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, GPIO_OUTPUT);
			break;
		case CHG_AC: case CHG_USB_HIGH:
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, 1);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, GPIO_OUTPUT);
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, 0);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, GPIO_OUTPUT);
			break;
		case CHG_OFF_FULL_BAT: // zzz
		case CHG_OFF:
		default:	
			// 0 enable; 1 disable;
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, 1);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_ENABLE, GPIO_OUTPUT);
			mGpio->SetPull(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, 1);
			mGpio->Set(mGpio, HTCLEO_GPIO_BATTERY_CHARGER_CURRENT, GPIO_OUTPUT);
			/*mGpio->SetPull(mGpio, HTCLEO_GPIO_POWER_USB, 0);
			mGpio->Set(mGpio, HTCLEO_GPIO_POWER_USB, GPIO_OUTPUT);*/
			break;
	}
}

VOID 
SetUsbState(
	BOOLEAN State
)
{
	mUsbConnected = State;
	if(!mUsbConnected) {
		SetChargerState(CHG_OFF);
	}
}

RETURN_STATUS
EFIAPI
ChargingLibConstructor (
  VOID
  )
{
  EFI_STATUS Status = EFI_SUCCESS;

  // Find the GPIO protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gEmbeddedGpioProtocolGuid, NULL, (VOID **)&mGpio);
  ASSERT_EFI_ERROR (Status);

  return Status;
}