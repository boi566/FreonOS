ENTRY(_start)
SECTIONS {
	. = 0x80000000;
	.text : {
		boot.o(.text)
		*(.text*)
		}
	.rodata : {
		. = ALIGN(8);
		*(.rodata*) *(.srodata*)
		}
	.data : {
		. = ALIGN(8);
		*(.data*) *(.sdata*)
		}
	.bss : {
		. = ALIGN(8);
		*(.bss*) *(.sbss*) *(COMMON)
		}
	}
