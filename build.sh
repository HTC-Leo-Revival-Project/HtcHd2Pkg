#!/bin/bash
# based on the instructions from edk2-platform
set -e

PATCH1_APPLIED=0
PATCH2_APPLIED=0

function _patch_edk() {
	echo "Patching EDK2 Source"

	file="../edk2/BaseTools/Source/C/GenFw/Elf32Convert.c"
	# Check if R_ARM_PC13 already exists
	if ! grep -q "case R_ARM_PC13:" "${file}"
	then
		# Insert after R_ARM_REL32
		sed -i '/case R_ARM_REL32:/a\        case R_ARM_PC13:' "${file}"
		echo "Inserted 'case R_ARM_PC13:' after 'case R_ARM_REL32:'."
		PATCH1_APPLIED=1
	else
		echo "'case R_ARM_PC13:' already exists. No changes made."
	fi


	file="../edk2/MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/UnicodeCollationEng.c"
	# Use sed to replace only if the "Status;" version exists
	if grep -q "EFI_STATUS  Status;" "${file}"
	then
		sed -i 's/EFI_STATUS  Status;/EFI_STATUS  Status = EFI_SUCCESS;/' "${file}"
		echo "Replaced 'EFI_STATUS  Status;' with 'EFI_STATUS  Status = EFI_SUCCESS;'"
		PATCH2_APPLIED=1
	else
		echo "Pattern not found, no changes made."
	fi

	if [ ${PATCH1_APPLIED} -eq 1 ] && [ ${PATCH2_APPLIED} -eq 1 ]
	then
		echo "Rebuilding BaseTools"
		make clean -C ../edk2/BaseTools
		make -C ../edk2/BaseTools -j$(nproc)
	fi
}

rm -rf ImageResources/*.img \
	ImageResources/Tools/*.bin \
	ImageResources/Tools/*.nbh \
	BootShim/*.bin

export PACKAGES_PATH=$PWD/../edk2:$PWD/../edk2-platforms:$PWD
export WORKSPACE=$PWD/workspace
. ../edk2/edksetup.sh

_patch_edk

NUM_CPUS=$((`getconf _NPROCESSORS_ONLN` + 2))
build -n $NUM_CPUS -a ARM -t CLANGDWARF -p HtcHd2Pkg/HtcHd2Pkg.dsc -b DEBUG

chmod +x build_boot_shim.sh
./build_boot_shim.sh

cat BootShim/BootShim.bin workspace/Build/HtcHd2Pkg/DEBUG_CLANGDWARF/FV/QSD8250_UEFI.fd >>ImageResources/Tools/bootpayload.bin
#mkbootimg --kernel ImageResources/Tools/bootpayload.bin --base 0x11800000 --kernel_offset 0x00008000 -o ImageResources/uefi.img

# NBH creation
if [ ! -f ImageResources/Tools/nbgen ]; then
	gcc -std=c99 ImageResources/Tools/nbgen.c -o ImageResources/Tools/nbgen
	if [ $? -ne 0 ]
	then
		echo "Failed to build nbgen" 1>&2
		return 1
	fi
fi
# We're using a prebuild yang binary for now, since the compiled version doesn't seem to produce a valid NBH for Leo
if [ ! -f ImageResources/Tools/yang ]; then
	gcc ImageResources/Tools/yang_src/nbh.c ImageResources/Tools/yang_src/nbhextract.c ImageResources/Tools/yang_src/yang.c -o ImageResources/Tools/yangbin
	if [ $? -ne 0 ]
	then
		echo "Failed to build yang" 1>&2
		return 1
	fi
fi

cd ImageResources/Tools
./nbgen os.nb
./yangbin -F ../LEOIMG.nbh -f logo.nb,os.nb -t 0x600,0x400 -s 64 -d PB8110000 -c 11111111 -v EDK2 -l WWE
cd ../../

