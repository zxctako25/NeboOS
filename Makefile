CC = gcc
AS = nasm
LD = ld
BUILD = build

CFLAGS = -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld

SRC = src
OBJ = $(BUILD)/boot.o $(BUILD)/kernel.o

all: $(BUILD)/myos.bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/boot.o: $(SRC)/boot.asm | $(BUILD)
	$(AS) -f elf32 $< -o $@

$(BUILD)/kernel.o: $(SRC)/kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/myos.bin: $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

run: $(BUILD)/myos.bin
	qemu-system-i386 -kernel $(BUILD)/myos.bin

clean:
	rm -rf $(BUILD)

.PHONY: all run clean
