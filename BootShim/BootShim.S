#define WSPL_VADDR 0x80000000

.text
.globl _start
_start:
	B		_relocate

//if EDK2 is loaded by wince spl add romhdr
.org 0x40
	.word	0x43454345
	.word	(romhdr-_start)+WSPL_VADDR	// virtual address of romhdr
	.word	romhdr-_start				// file address of romhdr

.org 0x00000900
romhdr:
	.word	0x02000000					// dllfirst
	.word	0x02000000					// dlllast
	.word	WSPL_VADDR					// physfirst
	.word	WSPL_VADDR+0x000F0000		// physlast (using hardoded FV size, fix later?)
	.word	0							// nummods (no TOCentry after ROMHDR)
	.word	WSPL_VADDR+0x000F0000		// ulRAMStart
	.word	WSPL_VADDR+0x000F0000		// ulRAMFree
	.word	WSPL_VADDR+0x001F0000		// ulRAMEnd
	.word	0							// ulCopyEntries
	.word	0							// ulCopyOffset
	.word	0							// ulProfileLen
	.word	0							// ulProfileOffset
	.word	0							// numfiles
	.word	0							// ulKernelFlags
	.word	0x80808080					// ulFSRamPercent
	.word	0							// ulDrivglobStart
	.word	0							// ulDrivglobLen
	.hword	0x01C2						// usCPUType
	.hword	0x0002						// usMiscFlags
	.word	0							// pExtensions
	.word	0							// ulTrackingStart
	.word	0							// ulTrackingLen
.org 0x00001000

_relocate:
	/* see if we need to relocate */
	ADR		R0, _payload 	// load the payload adress into r0

	LDR		R1, uefibase 	// load the expected payload base into r1
	CMP		R0, R1		 	// compare the adresses
	BEQ		_entry			// jump to entry if the adress is the same
	LDR		R2, uefisize

_copyloop:
	/* memcpy */
	LDR		R3, [R0], #4
	STR		R3, [R1], #4
	SUBS	R2, R2, #4	// substract the size that got copied from fd size
	BGT		_copyloop		// branch if greater than zero

	/* we're relocated, jump to the right address */

_entry:
	LDR		R5, uefibase
	BX		R5

uefibase:
	.word	UEFI_BASE

uefisize:
	.word	UEFI_SIZE

.ltorg

.text
.align 4
_payload:
