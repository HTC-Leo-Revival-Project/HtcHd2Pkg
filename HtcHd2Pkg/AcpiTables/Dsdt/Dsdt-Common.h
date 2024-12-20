/** @file
*
*  Copyright (c) 2018 Microsoft Corporation. All rights reserved.
*
*  This program and the accompanying materials
*  are licensed and made available under the terms and conditions of the BSD License
*  which accompanies this distribution.  The full text of the license may be found at
*  http://opensource.org/licenses/bsd-license.php
*
*  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
*  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.
*
**/

// Vendor Macro defines for MsftFunctionConfig
#define MSFT_UUID 0x00,0x60,0x44,0xd5,0xf3,0x1f,0x11,0x60,0x4a,0xb8,0xb0,0x9c,0x2d,0x23,0x30,0xdd,0x2f
#define MSFT_FUNCTION_CONFIG 0x8d
#define RESOURCEPRODUCER_EXCLUSIVE 0x00,0x00
#define RESOURCEPRODUCER_SHARED 0x01,0x00
#define RESOURCECONSUMER_EXCLUSIVE 0x10,0x00
#define RESOURCECONSUMER_SHARED 0x11,0x00
#define PULL_DEFAULT 0x0
#define PULL_UP 0x1
#define PULL_DOWN 0x2
#define PULL_NONE 0x3
#define PIN_TABLE_OFFSET 0x12,0x00
#define SB_GPIO 0x5c,0x5f,0x53,0x42,0x2e,0x47,0x50,0x49,0x4f,0x00 // \_SB.GPIO in ASCII
