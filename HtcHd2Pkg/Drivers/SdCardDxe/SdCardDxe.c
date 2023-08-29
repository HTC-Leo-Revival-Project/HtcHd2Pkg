/** @file
  MMC/SD Card driver for OMAP 35xx (SDIO not supported)

  This driver always produces a BlockIo protocol but it starts off with no Media
  present. A TimerCallBack detects when media is inserted or removed and after
  a media change event a call to BlockIo ReadBlocks/WriteBlocks will cause the
  media to be detected (or removed) and the BlockIo Media structure will get
  updated. No MMC/SD Card harward registers are updated until the first BlockIo
  ReadBlocks/WriteBlocks after media has been insterted (booting with a card
  plugged in counts as an insertion event).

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

#include <Protocol/BlockIo.h>
#include <Protocol/DevicePath.h>
#include <Protocol/EmbeddedGpio.h>

#include <Library/Gpio.h>
#include <Chipset/iomap.h>
#include <Chipset/gpio.h>

EMBEDDED_GPIO *gGpio;

EFI_BLOCK_IO_MEDIA gMMCHSMedia = 
{
	SIGNATURE_32('s', 'd', 'c', 'c'),         // MediaId
	FALSE,                                    // RemovableMedia
	TRUE,                                     // MediaPresent
	FALSE,                                    // LogicalPartition
	FALSE,                                    // ReadOnly
	FALSE,                                    // WriteCaching
	512,                                      // BlockSize
	4,                                        // IoAlign
	0,                                        // Pad
	0                                         // LastBlock
};

typedef struct
{
	VENDOR_DEVICE_PATH  Mmc;
	EFI_DEVICE_PATH     End;
} MMCHS_DEVICE_PATH;

MMCHS_DEVICE_PATH gMmcHsDevicePath =
{
	{
		HARDWARE_DEVICE_PATH,
		HW_VENDOR_DP,
		(UINT8)(sizeof(VENDOR_DEVICE_PATH)),
		(UINT8)((sizeof(VENDOR_DEVICE_PATH)) >> 8),
		0xb615f1f5, 0x5088, 0x43cd, 0x80, 0x9c, 0xa1, 0x6e, 0x52, 0x48, 0x7d, 0x00
	},
	{
		END_DEVICE_PATH_TYPE,
		END_ENTIRE_DEVICE_PATH_SUBTYPE,
		{ 
			sizeof(EFI_DEVICE_PATH_PROTOCOL), 
			0 
		}
	}
};


/**

  Reset the Block Device.

  @param  This                 Indicates a pointer to the calling context.
  @param  ExtendedVerification Driver may perform diagnostics on reset.
  @retval EFI_SUCCESS          The device was reset.
  @retval EFI_DEVICE_ERROR     The device is not functioning properly and could
  not be reset.
  **/
EFI_STATUS
EFIAPI
MMCHSReset(
	IN EFI_BLOCK_IO_PROTOCOL          *This,
	IN BOOLEAN                        ExtendedVerification
)
{
	
	return EFI_SUCCESS;
}

/*
 * Function: MmcReadInternal
 * Arg     : Data address on card, o/p buffer & data length
 * Return  : 0 on Success, non zero on failure
 * Flow    : Read data from the card to out
 */
STATIC UINT32 MmcReadInternal
(
    UINT32 DataAddr, 
    UINT32 *Buf, 
    UINT32 DataLen
)
{
    UINT32 Ret = 0;
    UINT32 BlockSize = gMMCHSMedia.BlockSize;
    UINT32 ReadSize;
    UINT8 *Sptr = (UINT8 *) Buf;

    ASSERT(!(DataAddr % BlockSize));
    ASSERT(!(DataLen % BlockSize));

    WriteBackInvalidateDataCacheRange(Buf, DataLen);

    // Set size 
    ReadSize = BlockSize;

    while (DataLen > ReadSize) 
    {
        Ret = mmc_bread((DataAddr / BlockSize), (ReadSize / BlockSize), (VOID *) Sptr);
        if (Ret == 0)
        {
            DEBUG((EFI_D_ERROR, "Failed Reading block @ %x\n",(UINTN) (DataAddr / BlockSize)));
            return 0;
        }
        Sptr += ReadSize;
        DataAddr += ReadSize;
        DataLen -= ReadSize;
    }

    if (DataLen)
    {
        Ret = mmc_bread((DataAddr / BlockSize), (DataLen / BlockSize), (VOID *) Sptr);
        if (Ret == 0)
        {
            DEBUG((EFI_D_ERROR, "Failed Reading block @ %x\n",(UINTN) (DataAddr / BlockSize)));
            return 1;
        }
    }

    return 1;
}


/**

  Read BufferSize bytes from Lba into Buffer.
  @param  This       Indicates a pointer to the calling context.
  @param  MediaId    Id of the media, changes every time the media is replaced.
  @param  Lba        The starting Logical Block Address to read from
  @param  BufferSize Size of Buffer, must be a multiple of device block size.
  @param  Buffer     A pointer to the destination buffer for the data. The caller is
  responsible for either having implicit or explicit ownership of the buffer.


  @retval EFI_SUCCESS           The data was read correctly from the device.
  @retval EFI_DEVICE_ERROR      The device reported an error while performing the read.
  @retval EFI_NO_MEDIA          There is no media in the device.
  @retval EFI_MEDIA_CHANGED     The MediaId does not matched the current device.
  @retval EFI_BAD_BUFFER_SIZE   The Buffer was not a multiple of the block size of the device.
  @retval EFI_INVALID_PARAMETER The read request contains LBAs that are not valid,

  or the buffer is not on proper alignment.

  EFI_STATUS

  **/
EFI_STATUS
EFIAPI
MMCHSReadBlocks(
	IN EFI_BLOCK_IO_PROTOCOL          *This,
	IN UINT32                         MediaId,
	IN EFI_LBA                        Lba,
	IN UINTN                          BufferSize,
	OUT VOID                          *Buffer
)
{
	EFI_STATUS Status = EFI_SUCCESS;
	UINTN      BlockSize;
	UINTN      ret;

    BlockSize = gMMCHSMedia.BlockSize;

	if (BufferSize % BlockSize != 0) 
    {
		DEBUG((EFI_D_ERROR, "MMCHSReadBlocks: BAD buffer!!!\n"));
    	mdelay(5000);
        return EFI_BAD_BUFFER_SIZE;
    }

	if (Buffer == NULL) 
    {
		DEBUG((EFI_D_ERROR, "MMCHSReadBlocks: Invalid parameter!!!\n"));
    	mdelay(5000);
        return EFI_INVALID_PARAMETER;
    }

	if (BufferSize == 0) 
    {
		DEBUG((EFI_D_ERROR, "MMCHSReadBlocks: BufferSize = 0\n"));
    	mdelay(5000);
        return EFI_SUCCESS;
    }

	ret = MmcReadInternal((UINT64) Lba * 512, Buffer, BufferSize);
	
	if (ret == 1)
    {
        return EFI_SUCCESS;
    }
    else
    {
        DEBUG((EFI_D_ERROR, "MMCHSReadBlocks: Read error!\n"));
        mdelay(5000);
        return EFI_DEVICE_ERROR;
    }
    
	return Status;
}


/**

  Write BufferSize bytes from Lba into Buffer.
  @param  This       Indicates a pointer to the calling context.
  @param  MediaId    The media ID that the write request is for.
  @param  Lba        The starting logical block address to be written. The caller is
  responsible for writing to only legitimate locations.
  @param  BufferSize Size of Buffer, must be a multiple of device block size.
  @param  Buffer     A pointer to the source buffer for the data.

  @retval EFI_SUCCESS           The data was written correctly to the device.
  @retval EFI_WRITE_PROTECTED   The device can not be written to.
  @retval EFI_DEVICE_ERROR      The device reported an error while performing the write.
  @retval EFI_NO_MEDIA          There is no media in the device.
  @retval EFI_MEDIA_CHNAGED     The MediaId does not matched the current device.
  @retval EFI_BAD_BUFFER_SIZE   The Buffer was not a multiple of the block size of the device.
  @retval EFI_INVALID_PARAMETER The write request contains LBAs that are not valid,
  or the buffer is not on proper alignment.

  **/
EFI_STATUS
EFIAPI
MMCHSWriteBlocks(
	IN EFI_BLOCK_IO_PROTOCOL          *This,
	IN UINT32                         MediaId,
	IN EFI_LBA                        Lba,
	IN UINTN                          BufferSize,
	IN VOID                           *Buffer
)
{
	EFI_STATUS Status = EFI_SUCCESS;
	EFI_TPL    OldTpl;
	INT32      ret;

	/* TBD */
	
	return Status;
}


/**

  Flush the Block Device.
  @param  This              Indicates a pointer to the calling context.
  @retval EFI_SUCCESS       All outstanding data was written to the device
  @retval EFI_DEVICE_ERROR  The device reported an error while writting back the data
  @retval EFI_NO_MEDIA      There is no media in the device.

  **/
EFI_STATUS
EFIAPI
MMCHSFlushBlocks(
	IN EFI_BLOCK_IO_PROTOCOL  *This
)
{
	return EFI_SUCCESS;
}


EFI_BLOCK_IO_PROTOCOL gBlockIo = {
	EFI_BLOCK_IO_INTERFACE_REVISION,   // Revision
	&gMMCHSMedia,                      // *Media
	MMCHSReset,                        // Reset
	MMCHSReadBlocks,                   // ReadBlocks
	MMCHSWriteBlocks,                  // WriteBlocks
	MMCHSFlushBlocks                   // FlushBlocks
};

static unsigned mmc_sdc_base[] =
{ 
	MSM_SDC1_BASE, 
	MSM_SDC2_BASE, 
	MSM_SDC3_BASE, 
	MSM_SDC4_BASE 
};

*
 * Initialize the specified SD card controller.
 */
static int SDCn_init(uint32_t instance)
{
	// Initialize SD structure based on the controller instance.
	sdcn.instance = instance;
	switch(instance) {
		case 1:
			sdcn.base 				= SDC1_BASE;
			sdcn.ns_addr 			= SDC1_NS_REG;
			sdcn.md_addr 			= SDC1_MD_REG;
			sdcn.row_reset_mask 	= ROW_RESET__SDC1___M;
			sdcn.glbl_clk_ena_mask	= GLBL_CLK_ENA__SDC1_H_CLK_ENA___M;
			sdcn.adm_crci_num 		= ADM_CRCI_SDC1;
			break;
		case 2:
			sdcn.base 				= SDC2_BASE;
			sdcn.ns_addr 			= SDC2_NS_REG;
			sdcn.md_addr 			= SDC2_MD_REG;
			sdcn.row_reset_mask 	= ROW_RESET__SDC2___M;
			sdcn.glbl_clk_ena_mask 	= GLBL_CLK_ENA__SDC2_H_CLK_ENA___M;
			sdcn.adm_crci_num 		= ADM_CRCI_SDC2;
			break;
		case 3:
			sdcn.base 				= SDC3_BASE;
			sdcn.ns_addr 			= SDC3_NS_REG;
			sdcn.md_addr 			= SDC3_MD_REG;
			sdcn.row_reset_mask 	= ROW_RESET__SDC3___M;
			sdcn.glbl_clk_ena_mask 	= GLBL_CLK_ENA__SDC3_H_CLK_ENA___M;
			sdcn.adm_crci_num 		= ADM_CRCI_SDC3;
			break;
		case 4:
			sdcn.base 				= SDC4_BASE;
			sdcn.ns_addr		 	= SDC4_NS_REG;
			sdcn.md_addr 			= SDC4_MD_REG;
			sdcn.row_reset_mask 	= ROW_RESET__SDC4___M;
			sdcn.glbl_clk_ena_mask 	= GLBL_CLK_ENA__SDC4_H_CLK_ENA___M;
			sdcn.adm_crci_num		= ADM_CRCI_SDC4;
			break;
		default:
			return(0); // Error: incorrect instance number
   }

	// Set the appropriate bit in GLBL_CLK_ENA to start the HCLK
	// Save the initial value of the bit for restoring later
	sdcn.glbl_clk_ena_initial = (sdcn.glbl_clk_ena_mask & readl(GLBL_CLK_ENA));
	//printf("BEFORE:: GLBL_CLK_ENA=0x%08x\n",readl(GLBL_CLK_ENA));
	//printf("sdcn.glbl_clk_ena_initial = %d\n", sdcn.glbl_clk_ena_initial);
	if (sdcn.glbl_clk_ena_initial == 0)
		writel(readl(GLBL_CLK_ENA) | sdcn.glbl_clk_ena_mask, GLBL_CLK_ENA);

	//printf("AFTER_ENABLE:: GLBL_CLK_ENA=0x%08x\n",readl(GLBL_CLK_ENA));

	// Set SD MCLK to 400KHz for card detection
	SD_MCLK_set(MCLK_400KHz);

//#ifdef USE_DM
	// Remember the initial value for restore
	sdcn.adm_ch8_rslt_conf_initial = readl(ADM_REG_CH8_RSLT_CONF);
//#endif

	// Configure GPIOs using proc_comm
	sdcard_gpio_config(sdcn.instance);
	// Clear all status bits
	writel(0x07FFFFFF, sdcn.base + MCI_CLEAR);

	// Disable all interrupts sources
	writel(0x0, sdcn.base + MCI_INT_MASK0);
	writel(0x0, sdcn.base + MCI_INT_MASK1);

	// Power control to the card, enable MCICLK with power save mode
	// disabled, otherwise the initialization clock cycles will be
	// shut off and the card will not initialize.
	writel(MCI_POWER__CONTROL__POWERON, sdcn.base + MCI_POWER);
	writel((MCI_CLK__SELECT_IN__ON_THE_FALLING_EDGE_OF_MCICLOCK << MCI_CLK__SELECT_IN___S) |MCI_CLK__ENABLE___M,
			sdcn.base + MCI_CLK);

	// Delay
	udelay(1000);

	return(1);
}

static int mmc_send_cmd(uint16_t cmd, uint32_t arg, uint32_t response[])
{
	uint8_t cmd_timeout = 0, cmd_crc_fail = 0, cmd_response_end = 0, n;
	uint8_t cmd_index = cmd & MCI_CMD__CMD_INDEX___M;
	uint32_t mci_status;

	// Program command argument before programming command register
	writel(arg, sdcn.base + MCI_ARGUMENT);

	// Program command index and command control bits
	writel(cmd, sdcn.base + MCI_CMD);

	// Check response if enabled
	if (cmd & MCI_CMD__RESPONSE___M) {
      // This condition has to be there because CmdCrcFail flag
      // sometimes gets set before CmdRespEnd gets set
      // Wait till one of the CMD flags is set
		while(!(cmd_crc_fail || cmd_timeout || cmd_response_end ||
              ((cmd_index == CMD5 || cmd_index == ACMD41 || cmd_index == CMD1) && cmd_crc_fail)))
		{
			mci_status = readl(sdcn.base + MCI_STATUS);
			// command crc failed if flag is set
			cmd_crc_fail = (mci_status & MCI_STATUS__CMD_CRC_FAIL___M) >> MCI_STATUS__CMD_CRC_FAIL___S;
			// command response received w/o error
			cmd_response_end = (mci_status & MCI_STATUS__CMD_RESPONSE_END___M) >> MCI_STATUS__CMD_RESPONSE_END___S;
			// if CPSM intr disabled ==> timeout enabled
			if (!(cmd & MCI_CMD__INTERRUPT___M)) {
				// command timed out flag is set
				cmd_timeout = (mci_status & MCI_STATUS__CMD_TIMEOUT___M) >>	MCI_STATUS__CMD_TIMEOUT___S;
			}
		}

		// clear 'CmdRespEnd' status bit
		writel(MCI_CLEAR__CMD_RESP_END_CLT___M, sdcn.base + MCI_CLEAR);

		// Wait till CMD_RESP_END flag is cleared to handle slow 'mclks'
		while ((readl(sdcn.base + MCI_STATUS) & MCI_STATUS__CMD_RESPONSE_END___M));

		// Clear both just in case
		writel(MCI_CLEAR__CMD_TIMOUT_CLR___M, sdcn.base + MCI_CLEAR);
		writel(MCI_CLEAR__CMD_CRC_FAIL_CLR___M, sdcn.base + MCI_CLEAR);

		// Read the contents of 4 response registers (irrespective of
		// long/short response)
		for(n = 0; n < 4; n++) {
			response[n] = readl(sdcn.base + MCI_RESPn(n));
		}
		if ((cmd_response_end == 1)
		|| ((cmd_crc_fail == 1) && (cmd_index == CMD5 || cmd_index == ACMD41 || cmd_index == CMD1)))
		{
			return(1);
		} else
		// Assuming argument (or RCA) value of 0x0 will be used for CMD5 and
		// CMD55 before card identification/initialization
		if ((cmd_index == CMD5  && arg == 0 && cmd_timeout == 1)
		|| (cmd_index == CMD55 && arg == 0 && cmd_timeout == 1))
		{
			return(1);
		} else {	
			return(0);
		}
	} else /* No response is required */ {
		// Wait for 'CmdSent' flag to be set in status register
		while(!(readl(sdcn.base + MCI_STATUS) & MCI_STATUS__CMD_SENT___M));

		// clear 'CmdSent' status bit
		writel(MCI_CLEAR__CMD_SENT_CLR___M, sdcn.base + MCI_CLEAR);

		// Wait till CMD_SENT flag is cleared. To handle slow 'mclks'
		while(readl(sdcn.base + MCI_STATUS) & MCI_STATUS__CMD_SENT___M);

		return(1);
	}
}

int card_identification_selection(uint32_t cid[], uint16_t* rca, uint8_t* num_of_io_func)
{
	uint32_t i;
	uint16_t cmd;
	uint32_t response[4] = {0};
	uint32_t arg;
	uint32_t hc_support = 0;

	DEBUG((EFI_D_ERROR, "CMD0 - put the card in the idle state\n"));
	cmd = CMD0 | MCI_CMD__ENABLE___M;
	if (!mmc_send_cmd(cmd, 0x00000000, response))
		return(0);

	DEBUG((EFI_D_ERROR, "CMD8 - send interface condition\n"));
	// CMD8 - send interface condition
	// Attempt to init SD v2.0 features
	// voltage range 2.7-3.6V, check pattern AA
	arg = 0x000001AA;
	cmd = CMD8 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, arg, response))
	{
		hc_support = 0;          // no response, not high capacity
		DEBUG((EFI_D_ERROR, "Not HC\n"));
	}
	else
	{
		hc_support = (1 << 30);  // HCS bit for ACMD41
		DEBUG((EFI_D_ERROR, "HC\n"));
	}
	udelay(1000);
	
	// CMD55
	// Send before any application specific command
	// Use RCA address = 0 during initialization
	cmd = CMD55 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, 0x00000000, response))
		return(0);

	// ACMD41
	// Reads OCR register contents
	arg = 0x00FF8000 | hc_support;
	cmd = ACMD41 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, arg, response))
		return(0);

	// If stuck in an infinite loop after CMD55 or ACMD41 -
	// the card might have gone into inactive state w/o accepting vdd range
	// sent with ACMD41
	// Loop till power up status (busy) bit is set
	while (!(response[0] & 0x80000000))	{
		// A short delay here after the ACMD41 will prevent the next
		// command from failing with a CRC error when I-cache is enabled.
		udelay(1000);

		cmd = CMD55 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
		if (!mmc_send_cmd(cmd, 0x00000000, response))
			return(0);

		cmd = ACMD41 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
		if (!mmc_send_cmd(cmd, arg, response))
			return(0);
	}

	// Check to see if this is a high capacity SD (SDHC) card.
	if ((response[0] & hc_support) != 0)
		high_capacity = 1;

	// A short delay here after the ACMD41 will prevent the next
	// command from failing with a CRC error when I-cache is enabled.
	udelay(1000);

	// CMD2
	// Reads CID register contents - long response R2
	cmd = CMD2 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M | MCI_CMD__LONGRSP___M;
	if (!mmc_send_cmd(cmd, 0x00000000, response))
		return(0);
	for (i = 0; i < 4; i++)
		cid[i] = response[i];

	// CMD3
	cmd = CMD3 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, 0x00000000, response))
		return(0);
	*rca = response[0] >> 16;

	return(1);
}

static int card_transfer_init(uint16_t rca, uint32_t csd[], uint32_t cid[])
{
	uint16_t cmd, i;
	uint32_t response[4] = {0};

	// CMD9    SEND_CSD
	cmd = CMD9 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M | MCI_CMD__LONGRSP___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
		return(0);
	for (i=0; i<4; i++)
		csd[i] = response[i];

	// CMD10   SEND_CID
	cmd = CMD10 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M | MCI_CMD__LONGRSP___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
		return(0);
	for (i=0; i<4; i++)
		cid[i] = response[i];

	// CMD7    SELECT (RCA!=0)
	cmd = CMD7 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
		return(0);

	// Card is now in Transfer State

	if (!read_SCR_register(rca))
		return(0);

    //4 bit mode
	// CMD55   APP_CMD follows
	cmd = CMD55 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
		return(0);

	// ACMD6   SET_BUS_WIDTH
	cmd = ACMD6 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, 2, response)) // 4 bit bus
		return(0);

	// CMD13   SEND_STATUS
	cmd = CMD13 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
      return(0);

	return(1);
}

static int card_set_block_size(uint32_t size)
{
	uint16_t cmd;
	uint32_t response[4];

	cmd = CMD16 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, size, response))
		return(0);
	else
		return(1);
}

static int check_clear_read_status(void)
{
	uint32_t mci_status;
	uint8_t  data_block_end;

	// Check status
	do {
		mci_status = readl(sdcn.base + MCI_STATUS);
		data_block_end = (mci_status & MCI_STATUS__DATA_BLK_END___M) >> MCI_STATUS__DATA_BLK_END___S;
		
		//data_crc_fail
		if ((mci_status & MCI_STATUS__DATA_CRC_FAIL___M) >> MCI_STATUS__DATA_CRC_FAIL___S)
			return(0);
			
		//data_timeout
		if ((mci_status & MCI_STATUS__DATA_TIMEOUT___M) >> MCI_STATUS__DATA_TIMEOUT___S)
			return(0);
			
		//rx_overrun
		if ((mci_status & MCI_STATUS__RX_OVERRUN___M) >> MCI_STATUS__RX_OVERRUN___S)
			return(0);
			
		//start_bit_err
		if ((mci_status & MCI_STATUS__START_BIT_ERR___M) >> MCI_STATUS__START_BIT_ERR___S)
			return(0);
	}while(!data_block_end);

	// Clear
	writel(MCI_CLEAR__DATA_BLK_END_CLR___M, sdcn.base + MCI_CLEAR);

	writel(MCI_CLEAR__DATA_CRC_FAIL_CLR___M | MCI_CLEAR__DATA_TIMEOUT_CLR___M | MCI_CLEAR__RX_OVERRUN_CLR___M | MCI_CLEAR__START_BIT_ERR_CLR___M,
			sdcn.base + MCI_CLEAR);

	while(!(readl(sdcn.base + MCI_STATUS) & MCI_STATUS__DATAEND___M));
	writel(MCI_CLEAR__DATA_END_CLR___M, sdcn.base + MCI_CLEAR);

	while(readl(sdcn.base + MCI_STATUS) & MCI_STATUS__DATAEND___M);
	writel(MCI_CLEAR__DATA_BLK_END_CLR___M, sdcn.base + MCI_CLEAR);

	return(1);
}

static int read_SD_status(uint16_t rca)
{
	uint16_t cmd;
	uint32_t response[4] = {0};
	uint32_t mci_status;
	uint32_t data[16];
	uint32_t i;

	writel(RD_DATA_TIMEOUT, sdcn.base + MCI_DATA_TIMER);
	writel(64, sdcn.base + MCI_DATA_LENGTH);  // size of SD status

	// Set card block length to 64
	if (!card_set_block_size(64))
		return(0);

	// Write data control register
	writel(MCI_DATA_CTL__ENABLE___M | MCI_DATA_CTL__DIRECTION___M | (64 << MCI_DATA_CTL__BLOCKSIZE___S),
			sdcn.base + MCI_DATA_CTL);

	// CMD55   APP_CMD follows
	cmd = CMD55 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, (rca << 16), response))
		return(0);

	// ACMD13  SD_STATUS
	cmd = ACMD13 | MCI_CMD__ENABLE___M | MCI_CMD__RESPONSE___M;
	if (!mmc_send_cmd(cmd, 0, response))
		return(0);

	i = 0;
	while(i < 16) {
		mci_status = readl(sdcn.base + MCI_STATUS);

		if ((mci_status & MCI_STATUS__RXDATA_AVLBL___M) != 0) {
			data[i] =readl(sdcn.base + MCI_FIFO);
			i++;
		} else
		if ((mci_status & MCI_STATUS__RXACTIVE___M) == 0) {
			// Unexpected status on SD status read.
			return(0);
		}
	}

	if (!check_clear_read_status()) {
		return(0);
	}

	// Byte swap the status dwords
	for (i=0; i<16; i++) {
		data[i] = Byte_swap32(data[i]);
	}

	return(1);
}

int mmc_legacy_init()
{
    uint32_t cid[4] = {0};
    uint32_t csd[4] = {0};
    uint16_t rca;
    uint8_t  dummy;
    uint32_t buffer[128];
    uint32_t temp32;

    // SD Init
    if (!SDCn_init(SDC_INSTANCE)) {
		DEBUG((EFI_D_ERROR,"SD - error initializing (SDCn_init)\n"));
		
		return EFI_D_ERROR;
    }
	DEBUG((EFI_D_ERROR,"Controller inited\n"));

    // Run card ID sequence
    if (!card_identification_selection(cid, &rca, &dummy)) {
		DEBUG((EFI_D_ERROR,"SD - error initializing (card_identification_selection)\n"));
       
		return EFI_D_ERROR;
    }

    // Change SD clock configuration, set PWRSAVE and FLOW_ENA
    writel(readl(sdcn.base + MCI_CLK) |	MCI_CLK__PWRSAVE___M | MCI_CLK__FLOW_ENA___M,
			sdcn.base + MCI_CLK);

    if (!card_transfer_init(rca, csd, cid)) {
		DEBUG((EFI_D_ERROR,"SD - error initializing (card_transfer_init)\n"));
		return EFI_D_ERROR;
    }

    // Card is now in four bit mode, do the same with the clock
    temp32 = readl(sdcn.base + MCI_CLK);
    temp32 &= ~MCI_CLK__WIDEBUS___M;
    writel(temp32 | (MCI_CLK__WIDEBUS__4_BIT_MODE << MCI_CLK__WIDEBUS___S), sdcn.base + MCI_CLK);

    if (!read_SD_status(rca)) {
		DEBUG((EFI_D_ERROR,"SD - error reading SD status\n\r"));
		return EFI_D_ERROR;
    }
	
    // The card is now in data transfer mode, standby state.
    // Increase MCLK to 25MHz
    SD_MCLK_set(MCLK_25MHz);

    // Put card in high-speed mode and increase the SD MCLK if supported.
    if (switch_mode(rca) == 1) {
       udelay(1000);
       // Increase MCLK to 48MHz
       SD_MCLK_set(MCLK_48MHz);
       /* Card is in high speed mode, use feedback clock. */
       temp32 = readl(sdcn.base + MCI_CLK);
       temp32 &= ~(MCI_CLK__SELECT_IN___M);
       temp32 |= (MCI_CLK__SELECT_IN__USING_FEEDBACK_CLOCK << MCI_CLK__SELECT_IN___S);
       writel(temp32, sdcn.base + MCI_CLK);
       udelay(1000);
    }

    if (!card_set_block_size(BLOCK_SIZE)) {
		DEBUG((EFI_D_ERROR, "SD - Error setting block size\n\r"));
		return EFI_D_ERROR;
    }

    // Valid SD card found
	return 0;
}

EFI_STATUS
EFIAPI
SdCardInitialize(
	IN EFI_HANDLE         ImageHandle,
	IN EFI_SYSTEM_TABLE   *SystemTable
)
{
	EFI_STATUS  Status;
    UINTN       IsSdPresent = 0;

    // Find the gpio controller protocol.  ASSERT if not found.
    Status = gBS->LocateProtocol (&gEmbeddedGpioProtocolGuid, NULL, (VOID **)&gGpio);
    ASSERT_EFI_ERROR (Status);

	Status = gGpio->Get(gGpio, HTCLEO_GPIO_SD_STATUS, &IsSdPresent);

    if (!IsSdPresent)
    {
        // Enable SD
        DEBUG((EFI_D_ERROR, "SD Card inserted!\n"));
    }
    else {
        // Defer installing protocol until card is found
        DEBUG((EFI_D_ERROR, "SD Card NOT inserted!\n"));
        for (;;) {};
    }

	return Status;
}