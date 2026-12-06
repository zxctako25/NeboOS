CC = gcc
AS = nasm
LD = ld
BUILD = build

CFLAGS = -m32 -O2 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-builtin -fno-tree-loop-distribute-patterns -mno-sse -mno-sse2 -mno-mmx -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld

C_SRCS = $(shell find src -name '*.c')
ASM_SRCS = $(shell find src -name '*.asm')

OBJ = $(patsubst src/%.c,$(BUILD)/%.o,$(C_SRCS)) $(patsubst src/%.asm,$(BUILD)/%.o,$(ASM_SRCS))

all: $(BUILD)/myos.bin

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) -f elf32 $< -o $@

$(BUILD)/myos.bin: $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

iso: $(BUILD)/myos.bin
	mkdir -p $(BUILD)/isodir/boot/grub
	cp $(BUILD)/myos.bin $(BUILD)/isodir/boot/myos.bin
	echo 'set timeout=0' > $(BUILD)/isodir/boot/grub/grub.cfg
	echo 'set default=0' >> $(BUILD)/isodir/boot/grub/grub.cfg
	echo 'menuentry "NeboOS" {' >> $(BUILD)/isodir/boot/grub/grub.cfg
	echo '  multiboot /boot/myos.bin' >> $(BUILD)/isodir/boot/grub/grub.cfg
	echo '  boot' >> $(BUILD)/isodir/boot/grub/grub.cfg
	echo '}' >> $(BUILD)/isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(BUILD)/myos.iso $(BUILD)/isodir 2>/dev/null

run: iso
	qemu-system-i386 -machine pc -cdrom $(BUILD)/myos.iso -display sdl -vga std

clean:
	rm -rf $(BUILD)

.PHONY: all run iso clean
