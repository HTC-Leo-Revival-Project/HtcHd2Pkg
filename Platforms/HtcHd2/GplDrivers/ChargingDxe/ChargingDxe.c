/** @file
 * Charging driver for QSD8250 HTC HD2
 *
 * LK port: Copyright (C) 2011 Alexander Tarasikov <alexander.tarasikov@gmail.com>
 * Copyright (C) 2007 Google, Inc.
 * UEFI port: Copyright (c) 2023 - 2026, Htc Leo Revival Project
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>
#include <Library/TimerLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/ChargingLib.h>
#include <Library/DS2746Lib.h>
#include <Library/UlpiLib.h>

#include <Chipset/hsusb.h>

#include <Protocol/I2C.h>

// Cached copy of the I2C protocol instance
QSD8250_I2C_PROTOCOL *gI2C = NULL;

// Notify func
EFI_EVENT EfiExitBootServicesEvent      = (EFI_EVENT)NULL;

EFI_EVENT m_CallbackTimer = NULL;
EFI_EVENT ChargerEvent = NULL;

static int ChargerState = -1;

VOID
EFIAPI
WantsCharging (
	IN EFI_EVENT Event,
	IN VOID      *Context
)
{
	UINT32 Voltage = DS2746Voltage(DS2746_I2C_SLAVE_ADDR);
	if (Voltage >= DS2746_HIGH_VOLTAGE) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "Charging: Disable\n"));
		SetChargerState(CHG_OFF);
	}
}

// This function should be called in a sort-of loop
VOID
EFIAPI
ChargeHandler (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
	UINT32 Voltage;

	DEBUG((EFI_D_INFO | EFI_D_LOAD, "Charger notify signaled\n"));

	Voltage = DS2746Voltage(DS2746_I2C_SLAVE_ADDR);
	if (Voltage < DS2746_HIGH_VOLTAGE) {
		// If battery needs charging, set new charger state
		ChargerState = GetChargerState();
		if (IsUsbStateConnected()) { //AC ONLINE
			if(ChargerState != CHG_AC) {
				MmioWrite32(USB_USBCMD, 0x00080000);
				UlpiWrite(0x48, 0x04);
				SetChargerState(CHG_AC);
			}
		} else {
			if(ChargerState != CHG_USB_LOW) {
				MmioWrite32(USB_USBCMD, 0x00080001);
				MicroSecondDelay(10);
				SetChargerState(CHG_USB_LOW);
			}
		}
		DEBUG((EFI_D_ERROR, "Charging enabled!\n"));
	} else {
		// Battery is full
		DEBUG((EFI_D_ERROR, "Charging disabled, battery full!\n"));
		ChargerState = GetChargerState();
		if(ChargerState != CHG_OFF_FULL_BAT) {
			MmioWrite32(USB_USBCMD, 0x00080001);
			MicroSecondDelay(10);
			SetChargerState(CHG_OFF_FULL_BAT);
		}
	}
}

VOID
EFIAPI
ExitBootServicesEvent (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  gBS->CloseEvent (ChargerEvent);
  gBS->CloseEvent (m_CallbackTimer);

  // Disable charging
  // Set charger state to CHG_OFF
  ChargerState = GetChargerState();
  if(ChargerState != CHG_OFF) {
	MmioWrite32(USB_USBCMD, 0x00080001);
	MicroSecondDelay(10);
	SetChargerState(CHG_OFF);
  }
}

EFI_STATUS
EFIAPI
StartCharging(
	IN EFI_HANDLE         ImageHandle,
	IN EFI_SYSTEM_TABLE   *SystemTable
)
{
  EFI_STATUS  Status = EFI_SUCCESS;

  // Find the i2c protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gQSD8250I2CProtocolGuid, NULL, (VOID **)&gI2C);
  ASSERT_EFI_ERROR (Status);

  ChargerEvent = GetChargerEvent();

  // Start charging
  // If event signaled, start 

  // Setup event notify
  Status = gBS->CreateEvent (
                  EVT_NOTIFY_SIGNAL, // Type
                  TPL_NOTIFY,        // Notify Tpl
                  ChargeHandler,     // NotifyFunction
                  NULL,              // NotifyContext
                  &ChargerEvent     //Event
                  );
  if (EFI_ERROR (Status)) {
    Status      = EFI_OUT_OF_RESOURCES;
    goto ErrorExit;
  }

  // Install a timer to check for want charging every 100ms
  Status = gBS->CreateEvent (
                EVT_TIMER | EVT_NOTIFY_SIGNAL,  // Type
                TPL_NOTIFY,                     // NotifyTpl
                WantsCharging,                  // NotifyFunction
                NULL,                           // NotifyContext
                &m_CallbackTimer                // Event
                );
  ASSERT_EFI_ERROR(Status);

  //
  // Program the timer event to be signaled every 100 ms.
  //
  Status = gBS->SetTimer (
                m_CallbackTimer,
                TimerPeriodic,
                EFI_TIMER_PERIOD_MILLISECONDS (100)
                );
  ASSERT_EFI_ERROR(Status);

  // Register for ExitBootServicesEvent
  Status = gBS->CreateEvent (
             EVT_SIGNAL_EXIT_BOOT_SERVICES,
             TPL_NOTIFY,
             ExitBootServicesEvent,
             NULL,
             &EfiExitBootServicesEvent);

  ASSERT_EFI_ERROR (Status);
ErrorExit:
  return Status;
}