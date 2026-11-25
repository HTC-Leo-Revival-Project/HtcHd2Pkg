//
//  Copyright (c) 2011-2015, ARM Limited. All rights reserved.
//  Copyright (c) 2019, RUIKAI LIU and MR TUNNEL. All rights reserved.
//
//  This program and the accompanying materials
//  are licensed and made available under the terms and conditions of the BSD License
//  which accompanies this distribution.  The full text of the license may be found at
//  http://opensource.org/licenses/bsd-license.php
//
//  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
//  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.
//
//

#include <AsmMacroLib.h>
#include <Library/PcdLib.h>
#include <Arm/AArch32.h>

.text
.align 3

#define DSB .byte 0x4F, 0xF0, 0x7F, 0xF5
#define ISB .byte 0x6F, 0xF0, 0x7F, 0xF5
#define WSPL_VADDR 0x80000000
#define FD_MEMSIZE 0x00100000

.globl _start
_start:
  b _ModuleEntryPoint

.org 0x40
  .word 0x43454345
  .word (romhdr-_start)+WSPL_VADDR  // virtual address of romhdr
  .word romhdr-_start          // file address of romhdr

.org 0x00000900
romhdr:
  .word 0x2000000                 // dllfirst
  .word 0x2000000                 // dlllast
  .word WSPL_VADDR                // physfirst
  .word WSPL_VADDR+FD_MEMSIZE     // physlast
  .word 0                         // nummods (no TOCentry after ROMHDR)
  .word WSPL_VADDR+FD_MEMSIZE     // ulRAMStart
  .word WSPL_VADDR+FD_MEMSIZE     // ulRAMFree
  .word WSPL_VADDR+FD_MEMSIZE     // ulRAMEnd
  .word 0                         // ulCopyEntries
  .word 0                         // ulCopyOffset
  .word 0                         // ulProfileLen
  .word 0                         // ulProfileOffset
  .word 0                         // numfiles
  .word 0                         // ulKernelFlags
  .word 0x80808080                // ulFSRamPercent
  .word 0                         // ulDrivglobStart
  .word 0                         // ulDrivglobLen
  .hword 0x1C2                    // usCPUType
  .hword 0x2                      // usMiscFlags
  .word 0                         // pExtensions
  .word 0                         // ulTrackingStart
  .word 0                         // ulTrackingLen
.org 0x00001000

GCC_ASM_IMPORT (CEntryPoint)
GCC_ASM_EXPORT (_ModuleEntryPoint)
GCC_ASM_IMPORT (ArmEnableInstructionCache)
GCC_ASM_IMPORT (ArmEnableDataCache)
GCC_ASM_IMPORT (ArmInvalidateTlb)

.global _StackBase 
.global _StackSize

_StackBase:
  .quad FixedPcdGet32(PcdPrePiStackBase)

_StackSize:
  .quad FixedPcdGet32(PcdPrePiStackSize)

_ModuleEntryPoint:
  /* see if we need to relocate */
  ldr r1, = .Laddr
  ldr r0, = _start
  sub r1, r1, r0
  mov r0, pc
  sub r0, r0, r1 //#(.Laddr - _start)
.Laddr:
  ldr r1, =_start
  cmp r0, r1
  beq .Lstack_setup

  /* we need to relocate ourselves to the proper spot */
  ldr r2, =0x00100000 // FixedPcdGet32 (PcdFdSize)

.Lrelocate_loop:
  ldr r3, [r0], #4
  str r3, [r1], #4
  subs r2, r2, #4
  bgt .Lrelocate_loop

  /* we're relocated, jump to the right address */
  ldr r0, =.Lstack_setup
  bx r0

.Lstack_setup:
  /* Clear r0 for function calls below */
  mov r0, #0

  /* First ensure all interrupts are disabled */
  bl ASM_PFX(ArmDisableInterrupts)

  /* Ensure that the MMU and caches are off */
  bl ASM_PFX(ArmDisableCachesAndMmu)
 
  /* Invalide I-Cache */
  bl ASM_PFX(ArmInvalidateInstructionCache)
  
  /* Invalidate TLB */
  bl ASM_PFX(ArmInvalidateTlb)

_SetupPrimaryCoreStack:
  ldr r0, _StackBase     /* Stack base arg0 */
  ldr r1, _StackSize     /* Stack size arg1 */
  
  add r4, r0, r1
  add sp, r4, #0

  /* do some cpu setup */
  // From PrimeG2Pkg
  /*
        3322 2222 2222 1111 1111 1100 0000 0000
        1098 7654 3210 9876 5432 1098 7654 3210
  Clear bits  ---- ---- ---- ---- ?-V- --RS ---- -CAM
  Set bits  ---- ---- ---- ---- ---I ---- ---- ----
  */
  MRC    P15, 0, R0, CR1, CR0, 0    // read SCTLR
  BIC    R0, R0, #0x0000A300
  BIC    R0, R0, #0x00000007
  ORR    R0, R0, #0x00001000
  MCR    P15, 0, R0, CR1, CR0, 0    // write SCTLR

  // Martijn Stolk's code so kernel will not crash. aux control register
  MRC    P15, 0, R0, CR1, CR0, 1    // read ACTLR
  BIC    R0, R0, #0x40
  BIC    R0, R0, #0x200000
  MCR    P15, 0, R0, CR1, CR0, 1    // write ACTLR

  // Disable VFP
  MOV    R0, #0
  // FMXR  FPEXC, R0

  // Invalidate the UTLB
  MOV    R0, #0
  MCR    P15, 0, R0, CR8, CR7, 0

  // Clean and invalidate cache - Ensure pipeline flush
  MOV    R0, #0
  DSB
  ISB

_EnableCache: 
  /*bl ArmInvalidateDataCache*/
  bl ASM_PFX(ArmEnableInstructionCache)
  bl ASM_PFX(ArmEnableDataCache)

_PrepareArguments:
  /* r0 = _StackBase and r1 = _StackSize */
  ldr   r0, _StackBase /* Stack base arg0 */
  ldr   r1, _StackSize /* Stack size arg1 */

  // Move sec startup address into a data register
  // Ensure we're jumping to FV version of the code (not boot remapped alias)
  ldr   r4, =ASM_PFX(CEntryPoint)

  // Jump to PrePiCore C code
  //    r0 = UefiMemoryBase
  //    r1 = StacksBase
  blx  r4

_NeverReturn:
  b _NeverReturn

.align 3
dead:  
  b dead 
