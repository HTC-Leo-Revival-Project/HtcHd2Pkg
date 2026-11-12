# EDK2 UEFI Firmware For HTC HD2
Initially based on Hikey960Pkg, a lot of the code and structure was taken from msm8909Pkg

## Loading
UEFI can be either chainloaded as a kernel from cLK or flashed as nbh so that it boots directly from HSPL.

## OS support
 - ReactOS partially boots from ramdisk (halext support done by Vali0004)
 - Linux loads

## Firmware support status 

| Function      | Notes                                   | status |
|---------------|-----------------------------------------|--------|
| GPIO          | Based on cLK driver                     |   ✅   |
| Keys          | Based on cLK driver                     |   ✅   |
| SD Card       | Based on cLK driver, only reading works |   ✅   |
| Charging      | Supported in cLK since 1.5.x            |   ❌   |

## Credits
 - Cotulla and DFT for the work on HD2
 - cedesmith for creating the lk port for Leo, kokotas on further work
 - n0d3 for the sdcard driver in cLK
 - imbushuo for creating [PrimeG2Pkg](https://github.com/imbushuo/PrimeG2Pkg)
 - ivoszbg for [Msm8916Pkg](https://github.com/ivoszbg/edk2-msm8916/tree/master)
 - winocm for the [iPhone4Pkg](https://github.com/idaviden/kaikidan/tree/linaro-release)
 - sonic011gamer for [msm8909Pkg](https://github.com/sonic011gamer/msm8909Pkg)
 - J0sh1x for all the work and help on the original [HtcLeoPkg](https://github.com/HTC-Leo-Revival-Project/HtcLeoPkg)
 - feherneoh for pointing out a lot of bugs and usefull things on the original pkg

## License
All code except drivers in `GplDrivers` directory is licensed under BSD 2-Clause. 
GPL Drivers are licensed under GPLv2 license.