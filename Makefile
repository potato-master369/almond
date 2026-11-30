# almond makefile
# Toolchain definition (Gentoo cross-compiler paths)
CC       = i686-elf-gcc
LD       = i686-elf-ld
OBJCOPY  = i686-elf-objcopy
ASM      = nasm
STRIP    = i686-elf-strip

# Flags
CFLAGS   = -ffreestanding -nostdlib -O2 -Wall -Wextra -march=pentium -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-ident -fshort-enums -fno-pie -fno-pic -std=c99 -pedantic -fno-ident -fomit-frame-pointer -mno-mmx -mno-sse -mno-sse2
ASMFLAGS = -f elf32
CFLAGS_BOOT = -Isrc/boot
CFLAGS_KERNEL = -Isrc/kernel

# Directories & Objects
OBJDIR   = obj/boot
C_SRCS   = src/boot/bl_vga.c src/boot/config.c src/boot/main.c src/boot/drv/keyboard.c src/boot/drv/disk.c src/boot/drv/ide.c src/boot/drv/ext2.c src/boot/shell.c
C_OBJS   = $(patsubst src/boot/%.c,$(OBJDIR)/%.o,$(C_SRCS))
ASM_OBJ  = $(OBJDIR)/stub.o
LDSCRIPT = src/boot/linker.ld

OBJDIRKERN = obj/kernel
KEYMAPS = $(OBJDIRKERN)/keymaps/iso.akm \
          $(OBJDIRKERN)/keymaps/us.akm \
          $(OBJDIRKERN)/keymaps/jis.akm
C_SRCSKERN = src/kernel/main.c src/kernel/messaging/messaging.c src/kernel/messaging/monika.c src/kernel/messaging/drv/com.c src/kernel/messaging/drv/gerr.c src/kernel/messaging/drv/gvt.c src/kernel/mmu/pmm.c src/kernel/mmu/vmm.c src/kernel/mmu/kmalloc.c src/kernel/idt/panic.c src/kernel/idt/pic.c src/kernel/framebuffer/fb.c src/kernel/framebuffer/drv/vbe.c src/kernel/bootsplash.c src/kernel/helpers/terminus.c src/kernel/helpers/memory.c src/kernel/helpers/string.c src/kernel/helpers/datasrct.c src/kernel/framebuffer/bsman.c src/kernel/panic.c src/kernel/disk/disk.c src/kernel/disk/drv/ide.c src/kernel/cmdline.c src/kernel/pci/pci.c src/kernel/mtrr.c src/kernel/cpuid_c.c src/kernel/disk/mbr.c src/kernel/clock/clock.c src/kernel/clock/drv/rtc.c src/kernel/clock/drv/pit.c src/kernel/clock/rng.c src/kernel/disk/part/part.c src/kernel/disk/part/drv/ext2/ext2.c src/kernel/disk/part/drv/ext2/block.c src/kernel/disk/part/drv/ext2/inode.c src/kernel/disk/part/drv/ext2/dir.c src/kernel/disk/part/drv/ext2/file.c src/kernel/cpu/cpu.c src/kernel/input/input.c src/kernel/input/drv/keyboard.c src/kernel/input/drv/8042_kbd.c src/kernel/input/keymaps/keymap.c src/kernel/input/keymaps/us.c src/kernel/tty/vt100.c src/kernel/user/sched.c
C_OBJSKERN = $(patsubst src/kernel/%.c,$(OBJDIRKERN)/%.o,$(C_SRCSKERN))
ASM_OBJKERN = $(OBJDIRKERN)/stub.o $(OBJDIRKERN)/idt/isr.o $(OBJDIRKERN)/gdt.o $(OBJDIRKERN)/user/context.o
LDSCRIPTKERN = src/kernel/linker.ld
ELF_OUTPUTKERN = almond.elf
OUTPUTKERN = almond.bin

OBJDIRTESTS = obj/tests
TEST_C_SRCS_STATIC = src/tests/toolchain.c
TEST_C_OBJ_STATIC = $(OBJDIRTESTS)/toolchain.o

ELF_OUTPUT = stage2.elf
OUTPUT     = stage2.bin

.PHONY: all clean keymaps

all: $(OBJDIR) $(OUTPUT) $(OBJDIRKERN) $(OUTPUTKERN)
test: $(OBJDIRTESTS) $(TEST_C_OBJ_STATIC)
keymaps: $(OBJDIR) $(OBJDIRKERN) $(KEYMAPS)

# Ensure object directory exists
$(OBJDIR):
	@echo "Making objdir"
	mkdir -p $(OBJDIR)
	mkdir -p $(OBJDIR)/drv

$(OBJDIRTESTS):
	@echo "Making objdirtests"
	mkdir -p $(OBJDIRTESTS)

$(OBJDIRKERN):
	mkdir -p $(OBJDIRKERN)
	mkdir -p $(OBJDIRKERN)/messaging
	mkdir -p $(OBJDIRKERN)/messaging/drv
	mkdir -p $(OBJDIRKERN)/framebuffer
	mkdir -p $(OBJDIRKERN)/framebuffer/drv
	mkdir -p $(OBJDIRKERN)/mmu
	mkdir -p $(OBJDIRKERN)/idt
	mkdir -p $(OBJDIRKERN)/helpers
	mkdir -p $(OBJDIRKERN)/disk
	mkdir -p $(OBJDIRKERN)/disk/drv
	mkdir -p $(OBJDIRKERN)/disk/part
	mkdir -p $(OBJDIRKERN)/disk/part/drv/ext2
	mkdir -p $(OBJDIRKERN)/pci
	mkdir -p $(OBJDIRKERN)/clock
	mkdir -p $(OBJDIRKERN)/clock/drv
	mkdir -p $(OBJDIRKERN)/cpu
	mkdir -p $(OBJDIRKERN)/input
	mkdir -p $(OBJDIRKERN)/input/drv
	mkdir -p $(OBJDIRKERN)/input/keymaps
	mkdir -p $(OBJDIRKERN)/tty
	mkdir -p $(OBJDIRKERN)/user
	mkdir -p $(OBJDIRKERN)/keymaps # Copy me to C:/Almond/SYSTEM/keymaps/

# Compile C files into obj/boot/
$(OBJDIR)/%.o: src/boot/%.c
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(CFLAGS_BOOT) -c $< -o $@

# Assemble NASM stub into obj/boot/
$(OBJDIR)/stub.o: src/boot/stub.asm
	@echo "ASM $<"
	@$(ASM) $(ASMFLAGS) $< -o $@

# Link everything into an intermediate ELF file
$(ELF_OUTPUT): $(ASM_OBJ) $(C_OBJS) $(LDSCRIPT)
	@echo "CC L $@"
	@$(CC) -nostdlib -T $(LDSCRIPT) -o $@ $(ASM_OBJ) $(C_OBJS) --entry=_start

# Extract flat binary and pad to exactly 32256 bytes (31.5 KiB)
$(OUTPUT): $(ELF_OUTPUT)
	@echo "OBJCOPY $(OUTPUT)"
	@$(OBJCOPY) -O binary --pad-to 32256 $(ELF_OUTPUT) $(OUTPUT)

$(OBJDIRKERN)/%.o: src/kernel/%.c
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(CFLAGS_KERNEL) -c $< -o $@

$(OBJDIRKERN)/stub.o: src/kernel/stub.asm
	@echo "ASM $<"
	@$(ASM) $(ASMFLAGS) $< -o $@

$(OBJDIRKERN)/user/context.o: src/kernel/user/context.asm
	@echo "ASM $<"
	@$(ASM) $(ASMFLAGS) $< -o $@

$(OBJDIRKERN)/idt/isr.o: src/kernel/idt/isr.asm
	@echo "ASM $<"
	@$(ASM) $(ASMFLAGS) $< -o $@

$(OBJDIRKERN)/keymaps/%.akm: src/kernel/input/keymaps/%.asm
	@echo "ASM $<"
	@$(ASM) -f bin $< -o $@

$(OBJDIRKERN)/gdt.o: src/kernel/gdt.asm
	@echo "ASM $<"
	@$(ASM) $(ASMFLAGS) $< -o $@

$(ELF_OUTPUTKERN): $(ASM_OBJKERN) $(C_OBJSKERN) $(LDSCRIPTKERN)
	@echo "CC L $@"
	@$(CC) -T $(LDSCRIPTKERN) -ffreestanding -nostartfiles -nodefaultlibs -o $@ $(ASM_OBJKERN) $(C_OBJSKERN) -lgcc --entry=_start
	@echo "STRIP $@"
	@$(STRIP) $@

$(OUTPUTKERN): $(ELF_OUTPUTKERN)
	@echo "OBJCOPY $@"
	@$(OBJCOPY) -O binary $(ELF_OUTPUTKERN) $(OUTPUTKERN)

$(OBJDIRTESTS)/%.o: src/tests/%.c
	@echo "TEST $@"
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj $(ELF_OUTPUT) $(OUTPUT) $(ELF_OUTPUTKERN) $(OUTPUTKERN) $(OBJDIR) $(OBJDIRKERN)
