all: build_c_files

CSOURCES := $(wildcard */*.c */*/*.c *.c */*/*/*.c */*.S */*/*.S */*/*/*.S *.S)
build_c_files: $(CSOURCES)
	nasm -f elf64 ./geheugen/interrupts/gdt.asm -o ./gdt.o
	nasm -f elf64 ./geheugen/task/taskswitchstub.asm -o ./taskswitchstub.o
	gcc -o ./../../vfsroot/kernel64.sys $(filter-out ./geheugen/task/taskswitchstub.asm, $(CSOURCES)) ./gdt.o ./taskswitchstub.o -Iinclude -m64 -ffreestanding -mgeneral-regs-only -fno-pie -mcmodel=large -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -Werror -ffreestanding -Xlinker -T ./linkerscript.ld -nostdlib -lgcc -ffreestanding -g -no-pie -D ENABLE_GDT -D ENABLE_INTERUPTS -D ENABLE_PAGING -D ENABLE_XHCI -D ENABLE_XHCI_INTERUPTS -D XHCI_XHCI_TREAD -D XHCI_DEBUG -D ENABLE_COM -Xlinker -z -Xlinker noexecstack
	rm ./gdt.o ./taskswitchstub.o