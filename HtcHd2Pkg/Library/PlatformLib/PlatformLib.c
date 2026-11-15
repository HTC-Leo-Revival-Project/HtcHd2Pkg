/** @file
*
*  Copyright (c) 2018, Linaro Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Library/ArmPlatformLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/FrameBufferConfigLib.h>

#include <Ppi/ArmMpCoreInfo.h>

ARM_CORE_INFO mHtcHd2InfoTable[] = {
  {
    // Cluster 0, Core 0
    0x0, 0x0,

    // MP Core MailBox Set/Get/Clear Addresses and Clear Value
    (UINT64)0xFFFFFFFF
  },
};

/**
  Return the current Boot Mode

  This function returns the boot reason on the platform

  @return   Return the current Boot Mode of the platform

**/
EFI_BOOT_MODE
ArmPlatformGetBootMode (
  VOID
  )
{
  return BOOT_WITH_FULL_CONFIGURATION;
}

/***
  Enable cp10, cp11 and VFP
**/
VOID 
EnableCounters(VOID)
{
  /* enable cp10 and cp11 */
  UINT32 val;
  __asm__ volatile("mrc	p15, 0, %0, c1, c0, 2" : "=r" (val));
  val |= (3<<22)|(3<<20);
  __asm__ volatile("mcr	p15, 0, %0, c1, c0, 2" :: "r" (val));

  ArmInstructionSynchronizationBarrier();
  ArmDataMemoryBarrier();

  /* set enable bit in fpexc */
  __asm__ volatile("mrc  p10, 7, %0, c8, c0, 0" : "=r" (val));
  val |= (1<<30);
  __asm__ volatile("mcr  p10, 7, %0, c8, c0, 0" :: "r" (val));

  /* enable the cycle count register */
  UINT32 en;
  __asm__ volatile("mrc	p15, 0, %0, c9, c12, 0" : "=r" (en));
  en &= ~(1<<3); /* cycle count every cycle */
  en |= 1; /* enable all performance counters */
  __asm__ volatile("mcr	p15, 0, %0, c9, c12, 0" :: "r" (en));

  /* enable cycle counter */
  en = (1<<31);
  __asm__ volatile("mcr	p15, 0, %0, c9, c12, 1" :: "r" (en));
}

/**
  Initialize controllers that must setup in the normal world

  This function is called by the ArmPlatformPkg/Pei or ArmPlatformPkg/Pei/PlatformPeim
  in the PEI phase.

**/
RETURN_STATUS
ArmPlatformInitialize (
  IN  UINTN                     MpId
  )
{
  EnableCounters();

  // Ensure transfers completed
  ArmInstructionSynchronizationBarrier();
  ArmDataMemoryBarrier();

  // Reconfigure framebuffer to ARGB8888
  FrameBufferConfigLibConfigurePixelFormat(
    FixedPcdGet32(PcdMipiFrameBufferPixelBpp),
    FixedPcdGet32(PcdMipiFrameBufferWidth)
  );

  // Ensure transfers completed
  ArmInstructionSynchronizationBarrier();
  ArmDataMemoryBarrier();
  return RETURN_SUCCESS;
}

EFI_STATUS
PrePeiCoreGetMpCoreInfo (
  OUT UINTN                   *CoreCount,
  OUT ARM_CORE_INFO           **ArmCoreTable
  )
{
  // Only support one cluster
  *CoreCount    = sizeof(mHtcHd2InfoTable) / sizeof(ARM_CORE_INFO);
  *ArmCoreTable = mHtcHd2InfoTable;
  return EFI_SUCCESS;
}

// Needs to be declared in the file. Otherwise gArmMpCoreInfoPpiGuid is undefined in the contect of PrePeiCore
EFI_GUID mArmMpCoreInfoPpiGuid = ARM_MP_CORE_INFO_PPI_GUID;
ARM_MP_CORE_INFO_PPI mMpCoreInfoPpi = { PrePeiCoreGetMpCoreInfo };

EFI_PEI_PPI_DESCRIPTOR      gPlatformPpiTable[] = {
  {
    EFI_PEI_PPI_DESCRIPTOR_PPI,
    &mArmMpCoreInfoPpiGuid,
    &mMpCoreInfoPpi
  }
};

VOID
ArmPlatformGetPlatformPpiList (
  OUT UINTN                   *PpiListSize,
  OUT EFI_PEI_PPI_DESCRIPTOR  **PpiList
  )
{
  *PpiListSize = sizeof(gPlatformPpiTable);
  *PpiList = gPlatformPpiTable;
}
