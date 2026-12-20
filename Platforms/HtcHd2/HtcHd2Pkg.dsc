#
#  Copyright (c) 2018, Linaro Limited. All rights reserved.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = HtcHd2
  PLATFORM_GUID                  = bd1a557e-4423-466a-a462-38439588fd37
  PLATFORM_VERSION               = 0.2
  DSC_SPECIFICATION              = 0x00010019
  OUTPUT_DIRECTORY               = Build/$(PLATFORM_NAME)
  SUPPORTED_ARCHITECTURES        = ARM
  BUILD_TARGETS                  = DEBUG|RELEASE
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = Platforms/$(PLATFORM_NAME)/$(PLATFORM_NAME)Pkg.fdf

DEFINE USE_SCREEN_FOR_SERIAL_OUTPUT = TRUE

!include QSD8250Pkg/QSD8250Pkg.dsc.inc
!include QSD8250Pkg/QSD8250Pkg.dsc

[PcdsFixedAtBuild.common]
  # System Memory (576MB)
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x11800000
  gArmTokenSpaceGuid.PcdSystemMemorySize|0x1E800000

  # UEFI Stack 
  gEmbeddedTokenSpaceGuid.PcdPrePiStackBase|0x02600000
  gEmbeddedTokenSpaceGuid.PcdPrePiStackSize|0x00040000      # 256K stack
  gArmTokenSpaceGuid.PcdCpuVectorBaseAddress|0x02640000

  # UEFI memory
  gQSD8250TokenSpaceGuid.PcdUefiMemPoolBase|0x3200000
  gQSD8250TokenSpaceGuid.PcdUefiMemPoolSize|0x00E00000

  # Simple FrameBuffer
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferAddress|0x02A00000
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferWidth|480
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferHeight|800
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferPixelBpp|32
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferSize|0x00800000
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferVisibleWidth|480
  gQSD8250TokenSpaceGuid.PcdMipiFrameBufferVisibleHeight|800

[PcdsDynamicDefault.common]
  gEfiMdeModulePkgTokenSpaceGuid.PcdVideoHorizontalResolution|480
  gEfiMdeModulePkgTokenSpaceGuid.PcdVideoVerticalResolution|800
  gEfiMdeModulePkgTokenSpaceGuid.PcdSetupVideoHorizontalResolution|480
  gEfiMdeModulePkgTokenSpaceGuid.PcdSetupVideoVerticalResolution|800
  gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutRow|42
  gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutColumn|60
  gEfiMdeModulePkgTokenSpaceGuid.PcdConOutRow|42
  gEfiMdeModulePkgTokenSpaceGuid.PcdConOutColumn|60

[PcdsFixedAtBuild]
  gQSD8250TokenSpaceGuid.PcdSystemProductName|L"HTC HD2"

[LibraryClasses.common]
  DS2746Lib|QSD8250Pkg/Library/DS2746Lib/DS2746Lib.inf

[Components.common]
  Platforms/HtcHd2/GplDrivers/ChargingDxe/ChargingDxe.inf