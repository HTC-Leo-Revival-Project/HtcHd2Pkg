/*
* HTC HD2 DSDT
*
*  Copyright (c) 2018 Microsoft Corporation. All rights reserved.
*  Copyright (c) 2023-2026 Htc Leo Revival Project.
*
*  This program and the accompanying materials
*  are licensed and made available under the terms and conditions of the BSD License
*  which accompanies this distribution.  The full text of the license may be found at
*  http://opensource.org/licenses/bsd-license.php
*
*  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
*  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.
*
*/

DefinitionBlock ("DSDT.aml", "DSDT", 5, "QCOM", "EDK2", 1)
{
  Scope (\_SB_)
  {
    // CPU
    Device (CPU0)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x0)

      Method (_STA) {
        Return (0xf)
      }
    }

    // GPIO
    Device (GIO0)
    {
      Name (_HID, "QCOM0500")
      Name (_UID, 0x00)
      Method (_CRS, 0, NotSerialized)
      {
        Name (RBUF, ResourceTemplate ()
        {
          Memory32Fixed (ReadWrite,
              0xA9000000,         // Address Base
              0x00200000,         // Address Length (GPIO1 + GPIO2)
              )
          Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
          {
              0x00000049, // INT_GPIO_GROUP1
          }
          Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
          {
              0x0000004A, // INT_GPIO_GROUP2
          }
        })
        Return (RBUF) /* \_SB_.GIO0._CRS.RBUF */
      }
    }

    // SD card
    include("Dsdt-SD.asl")

    // Shared memory
    Device (SMEM)
    {
      Name (_HID, "QCOM0F00")
      Name (_UID, 0x00)
      Method (_CRS, 0, NotSerialized)
      {
        Name (RBUF, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite,
                0x00100000,         // Address Base
                0x00100000,         // Address Length
                )
        })
        Return (RBUF)
      }
    }

  } // \_SB_
}
