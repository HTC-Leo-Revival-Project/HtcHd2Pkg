/** @file
  FrameBufferConfigLib - Library to perform configuration of framebuffer format.

**/

/*#include <Uefi/UefiBaseType.h>
#include <Protocol/GraphicsOutput.h>
*/
#include <Library/ArmLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/FrameBufferConfigLib.h>

struct FRAME_BUFFER_CONFIGURATION *Config;


/**
  Configure the format of the framebuffer

  @param BitsPerPixel  Bpp
**/
VOID
FrameBufferConfigLibConfigurePixelFormat (
  IN UINT32 BitsPerPixel,
  IN UINT32 Width
  )
{

  UINT32 DmaCfg = 0;

  if(BitsPerPixel == Config->BitsPerPixel) {
    DEBUG ((DEBUG_ERROR, "FbConfig: FB already configured\n"));
    goto end;
  }
  DEBUG ((DEBUG_INFO, "FbConfig: Bites per pixel: %d\n", BitsPerPixel));

  // Format
  // https://github.com/marc1706/hd2_kernel/blob/f4951cda4525e4cba87a3de83fd00aee61bb2897/drivers/video/msm/mdp_lcdc.c#L152
  DmaCfg |= (DMA_PACK_ALIGN_LSB |
          DMA_PACK_PATTERN_RGB |
          DMA_DITHER_EN);
  
  DmaCfg |= DMA_OUT_SEL_LCDC; // Select the DMA channel for LCDC
  
  // Format
  switch (BitsPerPixel) {
    case 16:
      DmaCfg |= DMA_IBUF_FORMAT_RGB565;
    case 24:
      DmaCfg |= DMA_IBUF_FORMAT_RGB888;
    case 32:
      DmaCfg |= DMA_IBUF_FORMAT_XRGB8888;
  }

  DmaCfg &= ~DMA_DST_BITS_MASK;
  DmaCfg |= DMA_DSTC0G_8BITS|DMA_DSTC1B_8BITS|DMA_DSTC2R_8BITS;

  MmioWrite32(MDP_DMA_P_CONFIG, DmaCfg);

  // Stride
  MmioWrite32(MDP_DMA_P_BUF_Y_STRIDE, (BitsPerPixel / 8) * Width);

  // Ensure all transfers finished
  ArmInstructionSynchronizationBarrier();
  ArmDataMemoryBarrier();
end:
  // Update the bpp var
  Config->BitsPerPixel = BitsPerPixel;

}

EFI_STATUS
EFIAPI
FrameBufferConfigLibConstructor (
  //IN EFI_HANDLE        ImageHandle,
  //IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  // Fill in the current config
  // TODO: Read from MDP registers
  Config->BitsPerPixel = 16;
  Config->Width = 480;

  return RETURN_SUCCESS;
}
