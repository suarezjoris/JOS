# Legacy BIOS boot sector (old, kept for reference)
jos.img: boot.asm
	nasm -f bin boot.asm -o jos.img

run: jos.img
	qemu-system-x86_64 -drive format=raw,file=jos.img

# --- UEFI (runs on modern machines, no firmware changes) ---

all: BOOTX64.EFI usb.img

BOOTX64.EFI: efi.c stb_image.h fake_libc/stdlib.h
	clang -target x86_64-unknown-windows -ffreestanding -fshort-wchar \
	  -mno-red-zone -nostdlib -I./fake_libc \
	  -Wl,-subsystem:efi_application -Wl,-entry:efi_main -fuse-ld=lld-link \
	  -o BOOTX64.EFI efi.c

# FAT32 image with the EFI app at the fallback path EFI/BOOT/BOOTX64.EFI
esp.img: BOOTX64.EFI
	dd if=/dev/zero of=esp.img bs=1M count=48
	mkfs.vfat -F 32 esp.img
	mmd -i esp.img ::/EFI ::/EFI/BOOT
	mcopy -i esp.img BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI

# Bootable GPT disk image with an ESP partition (needed by picky firmware
# like MSI Click BIOS, which won't boot a raw-FAT "superfloppy" USB).
usb.img: BOOTX64.EFI
	dd if=/dev/zero of=part.img bs=1M count=64 status=none
	mkfs.vfat -F 32 part.img >/dev/null
	mmd -i part.img ::/EFI ::/EFI/BOOT
	mcopy -i part.img BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
	printf 'JOS by Jo\r\nA UEFI shell, no kernel.\r\ncat works!\r\n' > jos.txt
	mcopy -i part.img jos.txt ::/jos.txt
	mcopy -i part.img test.jpg ::/test.jpg
	mcopy -i part.img test.asm ::/test.asm
	rm -f jos.txt
	dd if=/dev/zero of=usb.img bs=1M count=66 status=none
	parted -s usb.img mklabel gpt
	parted -s usb.img mkpart ESP fat32 1MiB 65MiB
	parted -s usb.img set 1 esp on
	dd if=part.img of=usb.img bs=512 seek=2048 conv=notrunc status=none
	rm -f part.img

# test in QEMU using OVMF UEFI firmware (set OVMF=/path if autodetect fails)
OVMF ?= /usr/share/edk2/x64/OVMF.4m.fd
run-uefi: usb.img
	qemu-system-x86_64 -drive if=pflash,format=raw,file=$(OVMF) \
	  -drive format=raw,file=usb.img

clean:
	rm -f jos.img BOOTX64.EFI esp.img usb.img part.img
