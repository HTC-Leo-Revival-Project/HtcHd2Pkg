#!/bin/bash
# based on the instructions from edk2-platform
set -e
rm -rf ImageResources/*.img ImageResources/Tools/*.bin
export PACKAGES_PATH=$PWD/../edk2:$PWD/../edk2-platforms:$PWD
export WORKSPACE=$PWD/workspace
. ../edk2/edksetup.sh

NUM_CPUS=$((`getconf _NPROCESSORS_ONLN` + 2))
# not actually GCC5
GCC5_ARM_PREFIX=arm-linux-gnueabihf- build -n $NUM_CPUS -a ARM -t GCC5 -p HtcHd2Pkg/HtcHd2Pkg.dsc -b DEBUG

chmod +x build_boot_shim.sh
./build_boot_shim.sh

cat BootShim/BootShim.bin workspace/Build/HtcHd2Pkg/DEBUG_GCC5/FV/QSD8250_UEFI.fd >>ImageResources/Tools/lk.bin
mkbootimg --kernel ImageResources/Tools/lk.bin --base 0x11800000 --kernel_offset 0x00008000 -o ImageResources/uefi.img

# NBH creation
if [ ! -f ImageResources/Tools/nbgen ]; then
	gcc -std=c99 ImageResources/Tools/nbgen.c -o ImageResources/Tools/nbgen
fi

cd ImageResources/Tools
./nbgen os.nb
./yang -F LEOIMG.nbh -f logo.nb,os.nb -t 0x600,0x400 -s 64 -d PB8110000 -c 11111111 -v EDK2 -l WWE
cd ../../

