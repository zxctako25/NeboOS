CC = gcc
AS = nasm
LD = ld
BUILD = build

CFLAGS = -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld

C_SRCS = $(shell find src -name '*.c')
ASM_SRCS = $(shell find src -name '*.asm')

OBJ = $(patsubst src/%.c,$(BUILD)/%.o,$(C_SRCS)) \
      $(patsubst src/%.asm,$(BUILD)/%.o,$(ASM_SRCS))

all: $(BUILD)/myos.bin

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) -f elf32 $< -o $@

$(BUILD)/myos.bin: $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

run: $(BUILD)/myos.bin
	qemu-system-i386 -kernel $(BUILD)/myos.bin

clean:
	rm -rf $(BUILD)

.PHONY: all run clean
