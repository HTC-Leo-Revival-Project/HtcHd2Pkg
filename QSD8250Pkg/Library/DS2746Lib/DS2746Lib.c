/*
 * Copyright (c) 2011, Shantanu Gupta <shans95g@gmail.com>
 */

#include <PiDxe.h>
#include <Chipset/i2c.h>
//#include <Library/UefiLib.h>
//#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/DS2746Lib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/I2C.h>

// Cached copy of the I2C protocol instance
QSD8250_I2C_PROTOCOL *mI2C = NULL;

UINT32 DS2746Voltage (
    UINT8 Addr
) 
{
	UINT32 Voltage;
	UINT8 s0, s1;

	mI2C->Read(Addr, DS2746_VOLTAGE_MSB, &s0, 1);
	mI2C->Read(Addr, DS2746_VOLTAGE_LSB, &s1, 1);

	Voltage = s0 << 8;
	Voltage |= s1;

	return ((Voltage >> 4) * DS2746_VOLTAGE_RES) / 1000;
}

/*
  //min,	max
	7150,	15500,	// Sony 1300mAh (Formosa)	7.1k ~ 15k
	27500,	49500,	// Sony 1300mAh (HTE)		28k  ~ 49.5k
	15500,	27500,	// Sanyo 1300mAh (HTE)		16k  ~ 27k
	100,	7150,	// Samsung 1230mAh			0.1k ~ 7k
	0,		100,	// HTC Extended 2300mAh		0k   ~ 0.1k
*/
/*
// The resistances in mOHM
const uint16_t rsns[] = {
	25,			// 25 mOHM
	20,			// 20 mOHM
	15,			// 15 mOHM
	10,			// 10 mOHM
	5,			// 5 mOHM
};
*/
UINT16 
DS2746Current (
    UINT8 Addr, 
    UINT16 Resistance
)
{
	UINT16 Current;
	UINT8 s0, s1;

	mI2C->Read(Addr, DS2746_CURRENT_MSB, &s0, 1);
	mI2C->Read(Addr, DS2746_CURRENT_LSB, &s1, 1);

	Current = s0 << 8;
	Current |= s1;
	
	return (((Current >> 2) * DS2746_CURRENT_ACCUM_RES) / Resistance);
}

UINT16 DS2746Temperature (
    UINT8 Addr
) 
{
	UINT16 Temperature;
	UINT8 s0, s1;

	mI2C->Read(Addr, DS2745_TEMPERATURE_MSB, &s0, 1);
	mI2C->Read(Addr, DS2745_TEMPERATURE_LSB, &s1, 1);

	Temperature = s0 << 8;
	Temperature |= s1;
	
	return ((Temperature >> 5) * DS2745_TEMPERATURE_RES);
}

RETURN_STATUS
EFIAPI
DS2746LibConstructor (
  VOID
  )
{
  EFI_STATUS Status = EFI_SUCCESS;

  // Find the i2c protocol.  ASSERT if not found.
  Status = gBS->LocateProtocol (&gQSD8250I2CProtocolGuid, NULL, (VOID **)&mI2C);
  ASSERT_EFI_ERROR (Status);

  return Status;
}
