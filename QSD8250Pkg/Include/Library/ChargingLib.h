/* Battery */
#define HTCLEO_GPIO_BATTERY_CHARGER_ENABLE	22
#define HTCLEO_GPIO_BATTERY_CHARGER_CURRENT	16
#define HTCLEO_GPIO_BATTERY_OVER_CHG		147
#define HTCLEO_GPIO_POWER_USB     			109
#define HTCLEO_GPIO_USBPHY_3V3_ENABLE		104

#define USB_CONNECTED TRUE
#define USB_DISCONNECTED FALSE

enum psy_charger_state {
	CHG_OFF,
	CHG_AC,
	CHG_USB_LOW,
	CHG_USB_HIGH,
	CHG_OFF_FULL_BAT,
};

VOID SetChargerState(enum psy_charger_state state);
VOID SetUsbState(BOOLEAN State);
int GetChargerState();
BOOLEAN IsUsbStateConnected();
EFI_EVENT GetChargerEvent();