; JOS - boots and prints a message via BIOS
; Assemble: nasm -f bin boot.asm -o jos.img
; Run:      qemu-system-x86_64 -drive format=raw,file=jos.img

bits 16          ; BIOS starts CPU in 16-bit real mode
org 0x7c00       ; BIOS loads the boot sector here

start:
    mov si, msg
.print:
    lodsb            ; AL = [SI], SI++
    test al, al      ; AL == 0 ? end of string
    jz .hang
    mov ah, 0x0e     ; BIOS teletype output
    mov bh, 0x00     ; page 0
    int 0x10         ; print AL
    jmp .print
.hang:
    hlt
    jmp .hang        ; halt forever

msg db "Hello OS by Jo", 0

times 510-($-$$) db 0   ; pad to 510 bytes
dw 0xaa55               ; boot signature (bytes 511-512)
