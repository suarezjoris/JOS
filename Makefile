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

# --- Real UNIX payload: Unified Kernel Image (kernel+initrd+cmdline in one PE)
#     that JOS's `boot` command chainloads. ---
KERNEL ?= /boot/vmlinuz-linux
STUB   ?= /usr/lib/systemd/boot/efi/linuxx64.efi.stub

# static, libc-free PID 1
init: init.c
	gcc -static -nostdlib -ffreestanding -fno-stack-protector -O2 -o init init.c

# Real Forshell (github.com/suarezjoris/Forshell), dynamically linked against
# the host's readline/ncursesw since there's no static .a for them; rpath
# points at /lib64 where initramfs.gz below stages the matching .so's.
FORSHELL_SRC ?= /home/joris/Projects/github-audit/repos/Forshell
forshell: $(FORSHELL_SRC)/main.c
	gcc -O2 -Wl,-rpath=/lib64,--disable-new-dtags -o forshell $(FORSHELL_SRC)/main.c -lreadline

# real fastfetch: plain dynamic binary, no special libs beyond libc (already bundled)
fastfetch: fastfetch.c
	gcc -O2 -Wl,-rpath=/lib64,--disable-new-dtags -o fastfetch fastfetch.c

# initramfs: our init as PID 1, execve's into real Forshell (real fork/exec/
# pipes/signals/libc). Falls back to init's built-in rescue shell if the
# Forshell binary is missing or exec fails.
# kernel modules bundled for the QEMU networking demo (virtio-net's own
# dependency chain). Real hardware needs whatever module matches its NIC
# instead - see README/chat for how to swap this.
KMOD_DIR := /usr/lib/modules/$(shell uname -r)/kernel

# real pacman + full dependency closure (see ldd /usr/bin/pacman). No static
# .a for any of this, so bundled the same way as nano/readline: real .so's
# staged at /lib64, CA bundle + resolv.conf/nsswitch for DNS+TLS.
PACMAN_LIBS := libalpm.so.16 libarchive.so.13 libcrypto.so.3 libcurl.so.4 \
  libseccomp.so.2 libgpgme.so.45 libacl.so.1 libzstd.so.1 liblz4.so.1 \
  libbz2.so.1.0 libz.so.1 liblzma.so.5 libxml2.so.16 libbrotlienc.so.1 \
  libbrotlidec.so.1 libnghttp3.so.9 libngtcp2_crypto_ossl.so.0 libngtcp2.so.16 \
  libnghttp2.so.14 libidn2.so.0 libssh2.so.1 libpsl.so.5 libssl.so.3 \
  libgssapi_krb5.so.2 libassuan.so.9 libgpg-error.so.0 libm.so.6 libicuuc.so.78 \
  libbrotlicommon.so.1 libunistring.so.5 libkrb5.so.3 libk5crypto.so.3 \
  libcom_err.so.2 libkrb5support.so.0 libkeyutils.so.1 libresolv.so.2 \
  libicudata.so.78 libstdc++.so.6 libgcc_s.so.1 libnss_dns.so.2

initramfs.gz: init forshell fastfetch
	rm -rf irfs && mkdir -p irfs/proc irfs/dev irfs/sys irfs/bin irfs/lib64 \
	  irfs/usr/share/terminfo/l irfs/usr/share/terminfo/d irfs/lib/modules \
	  irfs/persist irfs/etc/ssl/certs
	cp init irfs/init
	cp forshell irfs/bin/forshell
	cp fastfetch irfs/bin/fastfetch
	cp -L /usr/lib64/ld-linux-x86-64.so.2 irfs/lib64/ 2>/dev/null || cp -L /lib64/ld-linux-x86-64.so.2 irfs/lib64/
	cp -L /usr/lib/libc.so.6 irfs/lib64/libc.so.6
	cp -L /usr/lib/libreadline.so.8 irfs/lib64/libreadline.so.8
	cp -L /usr/lib/libncursesw.so.6 irfs/lib64/libncursesw.so.6
	cp -L /usr/lib/libmagic.so.1 irfs/lib64/libmagic.so.1
	cp -L /usr/lib/libzstd.so.1 irfs/lib64/libzstd.so.1
	cp -L /usr/lib/liblzma.so.5 irfs/lib64/liblzma.so.5
	cp -L /usr/lib/libbz2.so.1.0 irfs/lib64/libbz2.so.1.0
	cp -L /usr/lib/libz.so.1 irfs/lib64/libz.so.1
	cp /usr/share/terminfo/l/linux irfs/usr/share/terminfo/l/linux
	cp /usr/share/terminfo/d/dumb irfs/usr/share/terminfo/d/dumb
	cp -L /usr/bin/nano irfs/bin/nano
	cp -L /usr/bin/pacman irfs/bin/pacman
	for l in $(PACMAN_LIBS); do cp -L /usr/lib/$$l irfs/lib64/$$l; done
	cp -L /etc/ssl/certs/ca-certificates.crt irfs/etc/ssl/certs/ca-certificates.crt
	cp /etc/resolv.conf irfs/etc/resolv.conf
	printf 'hosts: files dns\n' > irfs/etc/nsswitch.conf
	printf '[options]\nRootDir = /persist\nDBPath = /persist/var/lib/pacman\nCacheDir = /persist/var/cache/pacman/pkg\nSigLevel = Never\nArchitecture = auto\n\n[core]\nServer = https://geo.mirror.pkgbuild.com/core/os/x86_64\n\n[extra]\nServer = https://geo.mirror.pkgbuild.com/extra/os/x86_64\n' > irfs/etc/pacman.conf
	cp -L $$(command -v busybox) irfs/bin/busybox
	for a in sh ls cat mkdir rm rmdir cp mv touch pwd echo grep sed find head tail \
	         wc sort uniq less more chmod chown ln mount umount df du ps kill \
	         which whoami hostname uname date sleep tar gzip gunzip xargs tee \
	         basename dirname mktemp readlink stat env printenv id free vi \
	         udhcpc ifconfig ip ping route wget nc telnet ftpget nslookup \
	         traceroute insmod rmmod lsmod modprobe depmod \
	         clear reset poweroff halt shutdown reboot; do \
	    ln -sf busybox irfs/bin/$$a; \
	done
	zstd -dc $(KMOD_DIR)/net/core/failover.ko.zst   > irfs/lib/modules/failover.ko
	zstd -dc $(KMOD_DIR)/drivers/net/net_failover.ko.zst > irfs/lib/modules/net_failover.ko
	zstd -dc $(KMOD_DIR)/drivers/net/virtio_net.ko.zst   > irfs/lib/modules/virtio_net.ko
	zstd -dc $(KMOD_DIR)/drivers/usb/storage/usb-storage.ko.zst > irfs/lib/modules/usb-storage.ko
	zstd -dc $(KMOD_DIR)/drivers/usb/storage/uas.ko.zst > irfs/lib/modules/uas.ko
	mkdir -p irfs/etc
	printf '#!/bin/sh\ncase "$$1" in\nbound|renew)\n  ifconfig $$interface $$ip netmask $$subnet up\n  [ -n "$$router" ] && route add default gw $$router\n  ;;\nesac\n' > irfs/etc/udhcpc.script
	chmod +x irfs/etc/udhcpc.script
	chmod +x irfs/init irfs/bin/forshell irfs/bin/fastfetch
	( cd irfs && find . | cpio -o -H newc 2>/dev/null | gzip ) > initramfs.gz
	rm -rf irfs

# ponytail: section VMAs are hardcoded for this systemd stub's image base
# (0x14df92000). If the stub is rebuilt with a different base, use `ukify`.
linux.efi: initramfs.gz
	printf 'console=tty0 quiet' > cmdline.txt
	objcopy \
	  --add-section .osrel=/etc/os-release     --change-section-vma .osrel=0x14dfb5000 \
	  --add-section .cmdline=cmdline.txt        --change-section-vma .cmdline=0x14dfb6000 \
	  --add-section .linux=$(KERNEL)            --change-section-vma .linux=0x14e000000 \
	  --add-section .initrd=initramfs.gz        --change-section-vma .initrd=0x150000000 \
	  $(STUB) linux.efi
	rm -f cmdline.txt

# Persistent root for pacman (RootDir=/persist in pacman.conf above).
# ext4, populated at creation time via mke2fs -d - no mount/root needed.
# 3GiB: fits a 3.7GB key alongside the 64MiB ESP with headroom.
PERSIST_MB := 256
persist.img:
	rm -rf persist_root
	mkdir -p persist_root/var/lib/pacman/sync persist_root/var/lib/pacman/local \
	  persist_root/var/cache/pacman/pkg
	mke2fs -q -t ext4 -d persist_root persist.img $(PERSIST_MB)M
	rm -rf persist_root

# Bootable GPT disk image: ESP (JOS + kernel UKI) + ext4 persist partition
# (needed by picky firmware like MSI Click BIOS, which won't boot a raw-FAT
# "superfloppy" USB either, hence GPT for the ESP too).
usb.img: BOOTX64.EFI linux.efi persist.img
	dd if=/dev/zero of=part.img bs=1M count=64 status=none
	mkfs.vfat -F 32 part.img >/dev/null
	mmd -i part.img ::/EFI ::/EFI/BOOT
	mcopy -i part.img BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
	mcopy -i part.img linux.efi ::/linux.efi
	printf 'JOS by Jo\r\nA UEFI shell, no kernel.\r\ncat works!\r\n' > jos.txt
	mcopy -i part.img jos.txt ::/jos.txt
	mcopy -i part.img test.jpg ::/test.jpg
	mcopy -i part.img test.asm ::/test.asm
	rm -f jos.txt
	dd if=/dev/zero of=usb.img bs=1M count=$$((64 + $(PERSIST_MB) + 4)) status=none
	parted -s usb.img mklabel gpt
	parted -s usb.img mkpart ESP fat32 1MiB 65MiB
	parted -s usb.img set 1 esp on
	parted -s usb.img mkpart persist ext4 65MiB $$((65 + $(PERSIST_MB)))MiB
	dd if=part.img of=usb.img bs=512 seek=2048 conv=notrunc status=none
	dd if=persist.img of=usb.img bs=512 seek=133120 conv=notrunc status=none
	rm -f part.img

# test in QEMU using OVMF UEFI firmware (set OVMF=/path if autodetect fails)
OVMF ?= /usr/share/edk2/x64/OVMF.4m.fd
run-uefi: usb.img
	qemu-system-x86_64 -drive if=pflash,format=raw,file=$(OVMF) \
	  -drive format=raw,file=usb.img

clean:
	rm -f jos.img BOOTX64.EFI esp.img usb.img part.img persist.img init forshell fastfetch initramfs.gz linux.efi cmdline.txt
	rm -rf irfs persist_root
