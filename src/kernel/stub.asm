[bits 32]
global _start
extern kmain

%define KERNEL_STACK_TOP 0xC9F00000

section .text
_start:
    mov esi, [esp + 4]
    mov esp, KERNEL_STACK_TOP
   
    ; Disable PAE while using the legacy 32-bit page tables. Preserve other
    ; CR4 settings, then enable FXSAVE/FXRSTOR support when the CPU has FXSR.
    mov eax, cr4
    and eax, ~(1 << 5)    ; Clear CR4.PAE
    mov cr4, eax

    ; Set the CR0 state required for x87 and FXSAVE/FXRSTOR instructions.
    mov eax, cr0
    or eax, 1 << 1        ; CR0.MP
    and eax, ~(1 << 2)    ; Clear CR0.EM
    and eax, ~(1 << 3)    ; Clear CR0.TS
    mov cr0, eax

    ; CPUID leaf 1: EDX.FXSR (bit 24) and EDX.SSE (bit 25).
    mov eax, 1
    xor ecx, ecx
    cpuid
    test edx, 1 << 24
    jz .no_fxsr

    mov eax, cr4
    or eax, 1 << 9        ; CR4.OSFXSR
    test edx, 1 << 25
    jz .write_cr4
    or eax, 1 << 10       ; CR4.OSXMMEXCPT
.write_cr4:
    mov cr4, eax
.no_fxsr:
    mov eax, page_directory
    sub eax, 0xc7F00000
    mov cr3, eax

    ; enable paging
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    ; jump to kernel
    mov esp, KERNEL_STACK_TOP
    push esi
    call kmain

hcf:
    jmp hcf

section .data

align 4096
page_directory:
    %assign i 0
    %rep 8
        dd (identity_pt + (i * 4096) + 0x03 - 0xC7F00000)
        %assign i i+1
    %endrep
    times 792 dd 0x0
    %assign i 0
    %rep 8
        dd (higher_half_pt + (i * 4096) + 0x03 - 0xC7F00000)
        %assign i i+1
    %endrep
    times 216 dd 0x0

align 4096
identity_pt:
    %assign i 0
    %rep 8192
        dd (i * 4096) + 0x03
        %assign i i+1
    %endrep

align 4096
higher_half_pt:
    %assign i 0
    %rep 8192
        dd (0x00100000 + (i * 4096)) + 0x03
        %assign i i+1
    %endrep
