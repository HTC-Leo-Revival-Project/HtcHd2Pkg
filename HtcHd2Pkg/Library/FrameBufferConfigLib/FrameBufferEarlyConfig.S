#include <AsmMacroLib.h>
#include <Library/ArmLib.h>
#include <Library/FrameBufferConfigLib.h>
#include <Resources/FbColor.h>

ASM_FUNC(FrameBufferEarlyConfig)
  /* Load framebuffer config based on pcd */
  ldr   r0, =FixedPcdGet32(PcdMipiFrameBufferAddress)
  ldr   r1, =0x0000 // RGB565_BLACK
  ldr   r2, =0x00800000 // =FixedPcdGet32(PcdMipiFrameBufferSize)

fillfb:
  str   r1, [r0], #4 // Write black
  subs  r2, r2, #4   // subs from size
  bne   fillfb

  isb
  dsb

  /* Clear registers */
  mov   r0, #0
  mov   r1, #0
  mov   r2, #0

  /* Reconfig FB to BGRA8888 */
  orr   r0, r0, #DMA_PACK_ALIGN_LSB
  orr   r0, r0, #DMA_PACK_PATTERN_RGB
  orr   r0, r0, #DMA_DITHER_EN
  orr   r0, r0, #DMA_OUT_SEL_LCDC // Select the DMA channel for LCDC

  /* Format (32bpp XRGB8888) */
  orr   r0, r0, #DMA_IBUF_FORMAT_XRGB8888

  /* DmaCfg &= ~DMA_DST_BITS_MASK */
  mvn   r1, #DMA_DST_BITS_MASK // Copy bitwise NOT
  and   r0, r0, r1

  orr   r0, r0, #(DMA_DSTC0G_8BITS|DMA_DSTC1B_8BITS|DMA_DSTC2R_8BITS)

  ldr   r1, =MDP_DMA_P_CONFIG
  str   r0, [r1] // Write config register

  /* Reconfig stride */
  ldr   r0, =0x00000780 // 480 * 4 for 32bpp
  ldr   r1, =MDP_DMA_P_BUF_Y_STRIDE
  str   r0, [r1] // Write stride register

  isb
  dsb

  bx    lr
