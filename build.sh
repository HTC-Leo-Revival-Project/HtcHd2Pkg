#!/bin/bash
# based on the instructions from edk2-platform
set -e
export PACKAGES_PATH=$PWD/../edk2:$PWD/../edk2-platforms:$PWD
export WORKSPACE=$PWD/workspace
. ../edk2/edksetup.sh
# not actually GCC5; it's GCC7 on Ubuntu 18.04.
GCC5_ARM_PREFIX=arm-linux-gnueabihf- build -s -n 0 -a ARM -t GCC5 -p HtcHd2Pkg/HtcHd2Pkg.dsc
#GCC5_ARM_PREFIX=arm-none-eabi- build -s -n 0 -a ARM -t GCC5 -p HtcHd2Pkg/HtcHd2Pkg.dsc

#chmod +x build_boot_shim.sh
#./build_boot_shim.sh

cat BootShim/BootShim.bin workspace/Build/HtcHd2Pkg/DEBUG_GCC5/FV/QSD8250_UEFI.fd >>ImageResources/bootpayload.bin

#mkbootimg --kernel ImageResources/bootpayload.bin --base 0x11800000 --kernel_offset 0x00008000 -o ImageResources/uefi.img

#cp ImageResources/bootpayload.bin ImageResources/Tools/lk.bin

#cd ImageResources/Tools
#./nbgen os.nb
#./yang -F LEOIMG.nbh -f os.nb -t 0x400 -s 64 -d PB8110000 -c 11111111 -v EDK2 -l WWE
#cd ../../