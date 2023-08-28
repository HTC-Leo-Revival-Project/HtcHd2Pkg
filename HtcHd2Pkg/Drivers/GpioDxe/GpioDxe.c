/** @file
  GPIO driver for QSD8250

  Copyright (c) 2008 - 2009, Apple Inc. All rights reserved.<BR>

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

#include <Protocol/DevicePath.h>
#include <Protocol/HardwareInterrupt.h>

#include <Chipset/iomap.h>
#include <Chipset/gpio.h>
#include <Chipset/irqs.h>


// Cached copy of the Hardware Interrupt protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;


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
	gpioregs *r;
	unsigned b = 0;
	unsigned v;

	if ((r = find_gpio(n, &b)) == 0)
		return -1;

	v = MmioRead32(r->oe);
	if (flags & GPIO_OUTPUT) {
		MmioWrite32(r->oe, v | b);
	} else {
		MmioWrite32(r->oe, v & (~b));
	}
	
	return 0;
}

void gpio_set(unsigned n, unsigned on)
{
	gpioregs *r;
	unsigned b = 0;
	unsigned v;

	if ((r = find_gpio(n, &b)) == 0)
		return;
		
	gpio_config(n, GPIO_OUTPUT);

	v = MmioRead32(r->out);
	if (on) {
		MmioWrite32(r->out, v | b);
	} else {
		MmioWrite32(r->out, v & (~b));
	}
}

int gpio_get(unsigned n)
{
	gpioregs *r;
	unsigned b = 0;

	if ((r = find_gpio(n, &b)) == 0)
		return 0;
		
	gpio_config(n, GPIO_INPUT);

	return (MmioRead32(r->in) & b) ? 1 : 0;
}

static void msm_gpio_update_both_edge_detect(unsigned gpio)
{
	gpioregs *r;
	unsigned b = 0;

	if ((r = find_gpio(gpio, &b)) == 0)
		return;

	int loop_limit = 100;
	unsigned pol, val, val2, intstat;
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

static int msm_gpio_irq_clear(unsigned gpio)
{
	gpioregs *r;
	unsigned b = 0;

	if ((r = find_gpio(gpio, &b)) == 0)
		return -1;

	MmioWrite32(r->int_clear, b);
	
	return 0;
}

static void msm_gpio_irq_ack(unsigned gpio)
{
	msm_gpio_irq_clear(gpio);
	msm_gpio_update_both_edge_detect(gpio);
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

EFI_STATUS
EFIAPI
GpioDxeInitialize(
	IN EFI_HANDLE         ImageHandle,
	IN EFI_SYSTEM_TABLE   *SystemTable
)
{
  EFI_STATUS  Status = EFI_SUCCESS;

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

  return Status;
}