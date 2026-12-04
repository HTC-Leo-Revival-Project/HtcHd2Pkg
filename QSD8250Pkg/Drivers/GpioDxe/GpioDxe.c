/** @file
  GPIO driver for QSD8250

  Copyright (c) 2008 - 2009, Apple Inc. All rights reserved.<BR>
  Copyright (c) 2023 - 2026, Htc Leo Revival Project

  This program and the accompanying materials
  are licensed and made available under the terms and conditions of the BSD License
  which accompanies this distribution.  The full text of the license may be found at
  http://opensource.org/licenses/bsd-license.php

  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.

  **/

#include <Uefi.h>

#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/Gpio.h>

#include <Protocol/HardwareInterrupt.h>
#include <Protocol/EmbeddedGpio.h>

#include <IndustryStandard/Qsd8250Gpio.h>

#include <Chipset/iomap.h>
#include <Chipset/gpio.h>
#include <Chipset/irqs.h>


// Cached copy of the Hardware Interrupt protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;

static gpioregs GPIO_REGS[] = {
	{
	.out 		= GPIO_OUT_0,
	.in 		= GPIO_IN_0,
	.int_status = GPIO_INT_STATUS_0,
	.int_clear 	= GPIO_INT_CLEAR_0,
	.int_en 	= GPIO_INT_EN_0,
	.int_edge 	= GPIO_INT_EDGE_0,
	.int_pos 	= GPIO_INT_POS_0,
	.oe 		= GPIO_OE_0,
	.owner 		= GPIO_OWNER_0,
	.start 		= 0,
	.end 		= 15,
	},
	{
	.out 		= GPIO_OUT_1,
	.in 		= GPIO_IN_1,
	.int_status = GPIO_INT_STATUS_1,
	.int_clear 	= GPIO_INT_CLEAR_1,
	.int_en 	= GPIO_INT_EN_1,
	.int_edge 	= GPIO_INT_EDGE_1,
	.int_pos 	= GPIO_INT_POS_1,
	.oe 		= GPIO_OE_1,
	.owner 		= GPIO_OWNER_1,
	.start	 	= 16,
	.end 		= 42,
	},
	{
	.out 		= GPIO_OUT_2,
	.in 		= GPIO_IN_2,
	.int_status = GPIO_INT_STATUS_2,
	.int_clear 	= GPIO_INT_CLEAR_2,
	.int_en 	= GPIO_INT_EN_2,
	.int_edge 	= GPIO_INT_EDGE_2,
	.int_pos 	= GPIO_INT_POS_2,
	.oe 		= GPIO_OE_2,
	.owner 		= GPIO_OWNER_2,
	.start 		= 43,
	.end 		= 67,
	},
	{
	.out 		= GPIO_OUT_3,
	.in 		= GPIO_IN_3,
	.int_status = GPIO_INT_STATUS_3,
	.int_clear 	= GPIO_INT_CLEAR_3,
	.int_en 	= GPIO_INT_EN_3,
	.int_edge 	= GPIO_INT_EDGE_3,
	.int_pos 	= GPIO_INT_POS_3,
	.oe 		= GPIO_OE_3,
	.owner 		= GPIO_OWNER_3,
	.start 		= 68,
	.end 		= 94
	},
	{
	.out 		= GPIO_OUT_4,
	.in 		= GPIO_IN_4,
	.int_status = GPIO_INT_STATUS_4,
	.int_clear 	= GPIO_INT_CLEAR_4,
	.int_en 	= GPIO_INT_EN_4,
	.int_edge 	= GPIO_INT_EDGE_4,
	.int_pos 	= GPIO_INT_POS_4,
	.oe 		= GPIO_OE_4,
	.owner 		= GPIO_OWNER_4,
	.start 		= 95,
	.end 		= 103,
	},
	{
	.out 		= GPIO_OUT_5,
	.in 		= GPIO_IN_5,
	.int_status = GPIO_INT_STATUS_5,
	.int_clear 	= GPIO_INT_CLEAR_5,
	.int_en 	= GPIO_INT_EN_5,
	.int_edge 	= GPIO_INT_EDGE_5,
	.int_pos 	= GPIO_INT_POS_5,
	.oe 		= GPIO_OE_5,
	.owner 		= GPIO_OWNER_5,
	.start 		= 104,
	.end 		= 121,
	},
	{
	.out        = GPIO_OUT_6,
	.in         = GPIO_IN_6,
	.int_status = GPIO_INT_STATUS_6,
	.int_clear  = GPIO_INT_CLEAR_6,
	.int_en     = GPIO_INT_EN_6,
	.int_edge   = GPIO_INT_EDGE_6,
	.int_pos    = GPIO_INT_POS_6,
	.oe         = GPIO_OE_6,
	.owner      = GPIO_OWNER_6,
	.start      = 122,
	.end        = 152,
	},
	{
	.out        = GPIO_OUT_7,
	.in         = GPIO_IN_7,
	.int_status = GPIO_INT_STATUS_7,
	.int_clear  = GPIO_INT_CLEAR_7,
	.int_en     = GPIO_INT_EN_7,
	.int_edge   = GPIO_INT_EDGE_7,
	.int_pos    = GPIO_INT_POS_7,
	.oe         = GPIO_OE_7,
	.owner      = GPIO_OWNER_7,
	.start      = 153,
	.end        = 164,
	},
};

static gpioregs *find_gpio(unsigned n, unsigned *bit)
{
	gpioregs *ret = 0;
	if (n > GPIO_REGS[ARRAY_SIZE(GPIO_REGS) - 1].end)
		goto end;

	for (unsigned i = 0; i < ARRAY_SIZE(GPIO_REGS); i++) {
		ret = GPIO_REGS + i;
		if (n >= ret->start && n <= ret->end) {
			*bit = 1 << (n - ret->start);
			break;
		}
	}

end:
	return ret;
}

int gpio_config(unsigned n, unsigned flags)
{
	gpioregs *r = 0;
	unsigned b = 0;
	unsigned v;

	if ((r = find_gpio(n, &b)) == 0) {
		return EFI_INVALID_PARAMETER;
    }

	v = MmioRead32(r->oe);
	if (flags & GPIO_OUTPUT) {
		MmioWrite32(r->oe, v | b);
	} else {
		MmioWrite32(r->oe, v & (~b));
	}
	
	return EFI_SUCCESS;
}

static void msm_gpio_irq_ack(unsigned gpio)
{
    gpioregs *r = 0;
	unsigned b = 0;

    int loop_limit = 100;
	unsigned pol, val, val2, intstat;

    if ((r = find_gpio(gpio, &b)) != 0)
    {
        // Clear irq
        MmioWrite32(r->int_clear, b);

        // msm_gpio_update_both_edge_detect
        do {
            val = MmioRead32(r->in);
            pol = MmioRead32(r->int_pos);
            pol |= ~val;
            MmioWrite32(r->int_pos, pol);
            intstat = MmioRead32(r->int_status);
            val2 = MmioRead32(r->in);
            if (((val ^ val2) & ~intstat) == 0)
                return;
        } while (loop_limit-- > 0);
    }
}

VOID
EFIAPI
GpioIsr()
{
    unsigned s, e;
	gpioregs *r;

	for (unsigned i = 0; i < ARRAY_SIZE(GPIO_REGS); i++) {
		r = GPIO_REGS + i;
		s = MmioRead32(r->int_status);
		e = MmioRead32(r->int_en);
		for (int j = 0; j < 32; j++)
			if (e & s & (1 << j)) {
				msm_gpio_irq_ack(r->start + j);
		}
	}
}

/**

Routine Description:

  Gets the state of a GPIO pin

Arguments:

  This  - pointer to protocol
  Gpio  - which pin to read
  Value - state of the pin

Returns:

  EFI_SUCCESS           - GPIO state returned in Value
  EFI_INVALID_PARAMETER - Value is NULL pointer or Gpio pin is out of range
**/
EFI_STATUS
EFIAPI
Get (
  IN  EMBEDDED_GPIO      *This,
  IN  EMBEDDED_GPIO_PIN  Gpio,
  OUT UINTN              *Value
  )
{
  gpioregs *GpioRegisters = 0;
  unsigned Bit = 0;

  GpioRegisters = find_gpio(Gpio, &Bit);
		
  gpio_config(Gpio, GPIO_INPUT);

  if (MmioRead32(GpioRegisters->in) & Bit) {
    *Value = 1;
  } else {
    *Value = 0;
  }

  return EFI_SUCCESS;
}

/**

Routine Description:

  Sets the state of a GPIO pin

Arguments:

  This  - pointer to protocol
  Gpio  - which pin to modify
  Mode  - mode to set

Returns:

  EFI_SUCCESS           - GPIO set as requested
  EFI_UNSUPPORTED       - Mode is not supported
  EFI_INVALID_PARAMETER - Gpio pin is out of range
**/
EFI_STATUS
EFIAPI
Set (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  IN  EMBEDDED_GPIO_MODE  Mode
  )
{
  return EFI_UNSUPPORTED;
}

/**

Routine Description:

  Gets the mode (function) of a GPIO pin

Arguments:

  This  - pointer to protocol
  Gpio  - which pin
  Mode  - pointer to output mode value

Returns:

  EFI_SUCCESS           - mode value retrieved
  EFI_INVALID_PARAMETER - Mode is a null pointer or Gpio pin is out of range

**/
EFI_STATUS
EFIAPI
GetMode (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  OUT EMBEDDED_GPIO_MODE  *Mode
  )
{
  return EFI_UNSUPPORTED;
}

/**

Routine Description:

  Sets the pull-up / pull-down resistor of a GPIO pin

Arguments:

  This  - pointer to protocol
  Gpio  - which pin
  Direction - pull-up, pull-down, or none

Returns:

  EFI_UNSUPPORTED - Can not perform the requested operation

**/
EFI_STATUS
EFIAPI
SetPull (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  IN  EMBEDDED_GPIO_PULL  Direction
  )
{
  gpioregs *GpioRegisters = 0;
  unsigned Bit = 0;
  unsigned Value;

  gpio_config(Gpio, GPIO_OUTPUT);
  GpioRegisters = find_gpio(Gpio, &Bit);
  
  Value = MmioRead32(GpioRegisters->out);

  // a bit hacky
  if ( Direction == GPIO_PULL_UP ) {
	MmioWrite32(GpioRegisters->out, Value | Bit);
  } else 
  if ( Direction == GPIO_PULL_DOWN ) {
	MmioWrite32(GpioRegisters->out, Value & (~Bit));
  }

  return EFI_SUCCESS;
}

/**
 Protocol variable definition
 **/
EMBEDDED_GPIO  gGpio = {
  Get,
  Set,
  GetMode,
  SetPull
};

EFI_STATUS
EFIAPI
GpioDxeInitialize(
	IN EFI_HANDLE         ImageHandle,
	IN EFI_SYSTEM_TABLE   *SystemTable
)
{
  EFI_STATUS  Status = EFI_SUCCESS;
  EFI_HANDLE       Handle;

  //
  // Make sure the Gpio protocol has not been installed in the system yet.
  //
  ASSERT_PROTOCOL_ALREADY_INSTALLED (NULL, &gEmbeddedGpioProtocolGuid);

  // Find the interrupt controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gHardwareInterruptProtocolGuid, NULL, (VOID **)&gInterrupt);
  ASSERT_EFI_ERROR (Status);

  // Clear
  for (unsigned i = 0; i < ARRAY_SIZE(GPIO_REGS); i++) {
	MmioWrite32(GPIO_REGS[i].int_clear, -1);
	MmioWrite32(GPIO_REGS[i].int_en, 0);
  }

  // Install interrupt handler
  Status = gInterrupt->RegisterInterruptSource (gInterrupt, INT_GPIO_GROUP1, GpioIsr);
  Status = gInterrupt->RegisterInterruptSource (gInterrupt, INT_GPIO_GROUP2, GpioIsr);
  ASSERT_EFI_ERROR (Status);

  // Install the Embedded GPIO Protocol onto a new handle
  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEmbeddedGpioProtocolGuid,
                  &gGpio,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    Status = EFI_OUT_OF_RESOURCES;
  }

  return Status;
}