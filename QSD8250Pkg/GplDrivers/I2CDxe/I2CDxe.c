/** @file
 * I2C driver for QSD8250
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
#include <Library/Gpio.h>
#include <Library/Pcom.h>

#include <Chipset/iomap.h>
#include <Chipset/irqs.h>
#include <Chipset/clock.h>
#include <Chipset/gpio.h>
// must come in order
#include <Chipset/i2c.h>

#include <Protocol/HardwareInterrupt.h>
#include <Protocol/EmbeddedClock.h>
#include <Protocol/EmbeddedGpio.h>
#include <Protocol/I2C.h>

#include "I2CDxe.h"

// Cached copy of the Hardware Interrupt protocol instance
EFI_HARDWARE_INTERRUPT_PROTOCOL *gInterrupt = NULL;

// Cached copy of the Hardware Gpio protocol instance
EMBEDDED_GPIO *gGpio = NULL;

// Cached copy of the Embedded Clock protocol instance
EMBEDDED_CLOCK_PROTOCOL *gClock = NULL;

// Notify func
EFI_EVENT EfiExitBootServicesEvent      = (EFI_EVENT)NULL;

// I2C Data (TODO: get from PCD)
struct msm_i2c_pdata I2CData = {
	.i2c_clock = 400000,
	.clk_nr	= I2C_CLK,
	.irq_nr = INT_PWB_I2C,
	.scl_gpio = GPIO_I2C_CLK,
	.sda_gpio = GPIO_I2C_DAT,
	.set_mux_to_i2c = &SetI2CMux,
	.i2c_base = MSM_I2C_BASE,
};

static struct msm_i2c_dev Dev;
static int timeout;

VOID
I2CWriteDelay()
{
  /* If scl is still high we have >4us (for 100kbps) to write the data
	 * register before we risk hitting a bug where the controller releases
	 * scl to soon after driving sda low. Writing the data after the
	 * scheduled release time for scl also avoids the bug.
	 */
	if (MmioRead32(I2CData.i2c_base + I2C_INTERFACE_SELECT) & I2C_INTERFACE_SELECT_SCL)
		return;
		
	NanoSecondDelay(6);
}

static
BOOLEAN
I2CFillWriteBuffer()
{
	UINT16 val;
	if (Dev.pos < 0) {
		val = I2C_WRITE_DATA_ADDR_BYTE | Dev.msg->addr << 1;
		if (Dev.msg->flags & I2C_M_RD)
			val |= 1;
			
		if (Dev.rem == 1 && Dev.msg->len == 0)
			val |= I2C_WRITE_DATA_LAST_BYTE;
			
		I2CWriteDelay();
		MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, val);
		Dev.pos++;
		
		return TRUE;
	}

	if (Dev.msg->flags & I2C_M_RD)
		return FALSE;

	if (!Dev.cnt)
		return FALSE;

	/* Ready to take a byte */
	val = Dev.msg->buf[Dev.pos];
	if (Dev.cnt == 1 && Dev.rem == 1)
		val |= I2C_WRITE_DATA_LAST_BYTE;

	I2CWriteDelay();
	MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, val);
	Dev.pos++;
	Dev.cnt--;
	
	return TRUE;
}

VOID 
I2CReadBuffer()
{
	/*
	 * Theres something in the FIFO.
	 * Are we expecting data or flush crap?
	 */
	if ((Dev.msg->flags & I2C_M_RD) && Dev.pos >= 0 && Dev.cnt) {
		switch (Dev.cnt) {
			case 1:
				if (Dev.pos != 0)
					break;
				Dev.need_flush = TRUE;
				/* fall-trough */
			case 2:
				MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, I2C_WRITE_DATA_LAST_BYTE);
		}
		Dev.msg->buf[Dev.pos] = MmioRead32(I2CData.i2c_base + I2C_READ_DATA);
		Dev.cnt--;
		Dev.pos++;
	} else { /* FLUSH */
		if (Dev.flush_cnt & 1) {
			/*
			* Stop requests are sometimes ignored, but writing
			* more than one request generates a write error.
			*/
			MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, I2C_WRITE_DATA_LAST_BYTE);
		}
		
		MmioRead32(I2CData.i2c_base + I2C_READ_DATA);
		
		if (Dev.need_flush)
			Dev.need_flush = FALSE;
		else
			Dev.flush_cnt++;
	}
}

VOID
I2CInterruptLocked()
{
	UINT32 status	= MmioRead32(I2CData.i2c_base + I2C_STATUS);
	BOOLEAN not_done = TRUE;

	if (!Dev.msg) {
		DEBUG((EFI_D_ERROR, "IRQ but nothing to do!, status %x\n", status));
    return;
	}
	
	if (status & I2C_STATUS_ERROR_MASK)
		goto out_err;

	if (!(status & I2C_STATUS_WR_BUFFER_FULL))
		not_done = I2CFillWriteBuffer();
		
	if (status & I2C_STATUS_RD_BUFFER_FULL)
		I2CReadBuffer();

	if (Dev.pos >= 0 && Dev.cnt == 0) {
		if (Dev.rem > 1) {
			Dev.rem--;
			Dev.msg++;
			Dev.pos = -1;
			Dev.cnt = Dev.msg->len;
		}
		else if (!not_done && !Dev.need_flush) {
			timeout = 0;
			return;
		}
	}
	return;

out_err:
  DEBUG((EFI_D_ERROR, "I2CDxe: error, status: %x\n", status));
	Dev.ret = -1;//ERROR
	timeout = ERR_TIMED_OUT;
}

VOID 
SetI2CMux(int mux_to_i2c) {
	if (mux_to_i2c) {
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_CLK, 0, MSM_GPIO_CFG_OUTPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_8MA), 0);
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_DAT, 0, MSM_GPIO_CFG_OUTPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_8MA), 0);
	} else {
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_CLK, 1, MSM_GPIO_CFG_INPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_2MA), 0);
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_DAT, 1, MSM_GPIO_CFG_INPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_2MA), 0);
	}
}

// int handler
VOID
EFIAPI
I2CInterruptHandler()
{
  I2CInterruptLocked();
}

INTN
I2cRecoverBusBusy()
{

  int i;
  UINTN Val = 0;
	UINTN gpio_clk_status = 0;
	UINT32 status = MmioRead32(I2CData.i2c_base + I2C_STATUS);

	if (!(status & (I2C_STATUS_BUS_ACTIVE | I2C_STATUS_WR_BUFFER_FULL)))
		return 0;

	if (I2CData.set_mux_to_i2c) {
		I2CData.set_mux_to_i2c(0);
  }

	if (status & I2C_STATUS_RD_BUFFER_FULL) {
		DEBUG((EFI_D_ERROR, "Read buffer full, status %x, intf %x\n",  
      status, MmioRead32(I2CData.i2c_base + I2C_INTERFACE_SELECT)));

		MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, I2C_WRITE_DATA_LAST_BYTE);
		MmioRead32(I2CData.i2c_base + I2C_READ_DATA);
	}
	else if (status & I2C_STATUS_BUS_MASTER) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "Still the bus master, status %x, intf %x\n", status, MmioRead32(I2CData.i2c_base + I2C_INTERFACE_SELECT)));
		MmioWrite32(I2CData.i2c_base + I2C_WRITE_DATA, I2C_WRITE_DATA_LAST_BYTE | 0xff);
	}

	//DEBUG((EFI_D_ERROR, "i2c_scl: %d, i2c_sda: %d\n", gGpio->Get(gGpio, I2CData.scl_gpio), gGpio->Get(gGpio, I2CData.sda_gpio)));

	for (i = 0; i < 9; i++) {
    gGpio->Get(gGpio, I2CData.sda_gpio, &Val);
		if (Val && gpio_clk_status)
			break;
			
		gGpio->SetPull(gGpio, I2CData.scl_gpio, 0);
		NanoSecondDelay(5);
		
		gGpio->SetPull(gGpio, I2CData.sda_gpio, 0);
		NanoSecondDelay(5);
		
		//gpio_config(I2CData.scl_gpio, GPIO_INPUT);
    gGpio->Set(gGpio, I2CData.scl_gpio, GPIO_INPUT);
		NanoSecondDelay(5);
		
    gGpio->Get(gGpio, I2CData.scl_gpio, &Val);
		if (!Val)
			NanoSecondDelay(20);
			
    gGpio->Get(gGpio, I2CData.scl_gpio, &Val);
		if (!Val)
			MicroSecondDelay(10);
			
		gGpio->Get(gGpio, I2CData.scl_gpio, &gpio_clk_status);
		//gpio_config(I2CData.sda_gpio, GPIO_INPUT);
    gGpio->Set(gGpio, I2CData.sda_gpio, GPIO_INPUT);
		NanoSecondDelay(5);
	}
	
	if (I2CData.set_mux_to_i2c)
		I2CData.set_mux_to_i2c(1);

	NanoSecondDelay(10);

	status = MmioRead32(I2CData.i2c_base + I2C_STATUS);
	if (!(status & I2C_STATUS_BUS_ACTIVE)) {
		DEBUG((EFI_D_ERROR, "Bus busy cleared after %d clock cycles, status %x, intf %x\n", i, status, MmioRead32(I2CData.i2c_base + I2C_INTERFACE_SELECT)));
		return 0;
	}

  DEBUG((EFI_D_ERROR, "I2CDxe: Bus still busy, status %x, intf %x\n", status, MmioRead32(I2CData.i2c_base + I2C_INTERFACE_SELECT)));
  return -1;
}

INTN
I2CPollBusy()
{
	UINT32 retries = 0;
	while (retries != 200) {
		UINT32 status = MmioRead32(I2CData.i2c_base + I2C_STATUS);

		if (!(status & I2C_STATUS_BUS_ACTIVE)) {
			if (retries){
				DEBUG((EFI_D_INFO | EFI_D_LOAD, "I2CDxe: Warning! Bus was busy (%d)\n", retries));
				// feherneoh: fix by moving return 0 after brackets
			}
      return 0; //end fix
		}
		
		if (retries++ > 100)
			MicroSecondDelay(10);
	}
	
	return ERR_TIMED_OUT;
}

INTN
I2CXfer (
  struct i2c_msg msgs[], 
  int num
)
{
	int ret, ret_wait;

  gClock->ClkEnable(I2CData.clk_nr);
  gInterrupt->EnableInterruptSource(gInterrupt, I2CData.irq_nr);

  ret = I2CPollBusy();

	if (ret) {
		ret = I2cRecoverBusBusy();
		if (ret)
			goto err;
	}

	if (Dev.flush_cnt) {
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "I2CDxe: %d unrequested bytes read\n", Dev.flush_cnt));
	}

	Dev.msg = msgs;
	Dev.rem = num;
	Dev.pos = -1;
	Dev.ret = num;
	Dev.need_flush = FALSE;
	Dev.flush_cnt = 0;
	Dev.cnt = msgs->len;
	I2CInterruptLocked();

	/*
	 * Now that we've setup the xfer, the ISR will transfer the data
	 * and wake us up with Dev.err set if there was an error
	 */
	ret_wait = I2CPollBusy(); /* Read may not have stopped in time */
	
	if (Dev.flush_cnt) {
		DEBUG((EFI_D_INFO | EFI_D_LOAD, "I2CDxe: %d unrequested bytes read\n", Dev.flush_cnt));
	}
	ret = Dev.ret;
	Dev.msg = NULL;
	Dev.rem = 0;
	Dev.pos = 0;
	Dev.ret = 0;
	Dev.flush_cnt = 0;
	Dev.cnt = 0;

	if (ret_wait) {
    DEBUG((EFI_D_ERROR, "I2CDxe: Bus Still busy after xfer completion\n"));
		ret_wait = I2cRecoverBusBusy();
		if (ret_wait)
			goto err;
	}
	if (timeout == ERR_TIMED_OUT) {
    DEBUG((EFI_D_ERROR, "I2CDxe: Transaction timed out\n"));
		ret = ERR_TIMED_OUT;
	}
	if (ret < 0) {
    DEBUG((EFI_D_ERROR, "I2CDxe: Error during data xfer (%d)\n", ret));
		I2cRecoverBusBusy();
	}
err:
  gInterrupt->DisableInterruptSource(gInterrupt, I2CData.irq_nr);
  gClock->ClkDisable(I2CData.clk_nr);
	
	return ret;
}

INTN
I2CWrite (
  int chip, 
  void *buf, 
  UINTN count)
{
	EFI_STATUS Status = EFI_SUCCESS;

	struct i2c_msg msg[] = {
		{.addr = chip,	.flags = 0,		.len = count,	.buf = buf,}
	};
	
	for (int retry = 0; retry <= MSM_I2C_WRITE_RETRY_TIMES; retry++) {
		if (I2CXfer(msg, 1) == 1) {
			Status = 0;
			break;
		}
		MicroSecondDelay(10);
    DEBUG((EFI_D_INFO | EFI_D_LOAD, "I2CDxe: %d i2c write retry\n", retry));
	}

	return Status;
}

INTN 
I2CRead (
  int chip, 
  UINT8 reg, 
  VOID *buf, 
  UINTN count
)
{
	EFI_STATUS Status = EFI_SUCCESS;

	struct i2c_msg msgs[] = {
		{.addr = chip,	.flags = 0,			.len = 1,		.buf = &reg,},
		{.addr = chip,	.flags = I2C_M_RD,	.len = count,	.buf = buf, },
	};
	
	for (int retry = 0; retry <= MSM_I2C_READ_RETRY_TIMES; retry++) {
		if (I2CXfer(msgs, 2) == 2) {
			Status = 0;
			break;
		}
		MicroSecondDelay(10);
	}
	
	return Status;
}

VOID
EFIAPI
ExitBootServicesEvent (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  // Disable I2C
  gInterrupt->DisableInterruptSource(gInterrupt, I2CData.irq_nr);
  gClock->ClkDisable(I2CData.clk_nr);
  I2CData.set_mux_to_i2c(0);
}

/**
 Protocol variable definition
 **/
QSD8250_I2C_PROTOCOL gI2C = {
  I2CWrite,
  I2CRead,
  I2CXfer
};

EFI_STATUS
EFIAPI
I2CDxeInitialize(
	IN EFI_HANDLE         ImageHandle,
	IN EFI_SYSTEM_TABLE   *SystemTable
)
{
  EFI_STATUS  Status = EFI_SUCCESS;
  EFI_HANDLE       Handle;
  int i2c_clk 	= 19200000;
  int target_clk 	= 100000;

  //
  // Make sure the I2C protocol has not been installed in the system yet.
  //
  ASSERT_PROTOCOL_ALREADY_INSTALLED (NULL, &gQSD8250I2CProtocolGuid);

  // Find the interrupt controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gHardwareInterruptProtocolGuid, NULL, (VOID **)&gInterrupt);
  ASSERT_EFI_ERROR (Status);

  // Find the gpio controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gEmbeddedGpioProtocolGuid, NULL, (VOID **)&gGpio);
  ASSERT_EFI_ERROR (Status);

  // Find the clock controller protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gEmbeddedClockProtocolGuid, NULL, (VOID **)&gClock);
  ASSERT_EFI_ERROR (Status);

  Status = gInterrupt->DisableInterruptSource (gInterrupt, I2CData.irq_nr);
  ASSERT_EFI_ERROR (Status);
  
  I2CData.set_mux_to_i2c(0);
  gClock->ClkEnable(I2CData.clk_nr);

  if(I2CData.i2c_clock) {
    if (I2CData.i2c_clock < 100000 || I2CData.i2c_clock > 400000) {
      target_clk = 100000;
    } else 
    {
      target_clk = I2CData.i2c_clock;
    }
  }

  int fs_div = ((i2c_clk / target_clk) / 2) - 3;
  int hs_div = 3;
  int clk_ctl = ((hs_div & 0x7) << 8) | (fs_div & 0xff);
  
  MmioWrite32(I2CData.i2c_base + I2C_CLK_CTL, clk_ctl);
  DEBUG((EFI_D_INFO | EFI_D_LOAD, "I2CDxe: clk_ctl %x, %d Hz\n", clk_ctl, i2c_clk / (2 * ((clk_ctl & 0xff) + 3))));

  gClock->ClkDisable(I2CData.clk_nr);
  // Install interrupt handler
  Status = gInterrupt->RegisterInterruptSource (gInterrupt, I2CData.irq_nr, I2CInterruptHandler);
  ASSERT_EFI_ERROR (Status);

  // Install the I2C Protocol onto a new handle
  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gQSD8250I2CProtocolGuid,
                  &gI2C,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    Status = EFI_OUT_OF_RESOURCES;
  }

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