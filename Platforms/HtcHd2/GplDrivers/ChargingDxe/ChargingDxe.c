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

#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>
#include <Library/TimerLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>

#include <Protocol/HardwareInterrupt.h>
//#include <Protocol/EmbeddedClock.h>
#include <Protocol/EmbeddedGpio.h>
#include <Protocol/I2C.h>

// Cached copy of the Hardware Interrupt, Gpio and i2c protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;
EMBEDDED_GPIO *gGpio = NULL;
QSD8250_I2C_PROTOCOL *gI2C = NULL;

// Notify func
EFI_EVENT EfiExitBootServicesEvent      = (EFI_EVENT)NULL;



VOID
EFIAPI
ExitBootServicesEvent (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  // Disable charging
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

  // Find the gpio controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gEmbeddedGpioProtocolGuid, NULL, (VOID **)&gGpio);
  ASSERT_EFI_ERROR (Status);

  // Start charging

  // Register for ExitBootServicesEvent
  Status = gBS->CreateEvent (
             EVT_SIGNAL_EXIT_BOOT_SERVICES,
             TPL_NOTIFY,
             ExitBootServicesEvent,
             NULL,
             &EfiExitBootServicesEvent);

  ASSERT_EFI_ERROR (Status);

  return Status;
}