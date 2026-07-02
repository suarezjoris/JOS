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

# minimal X11: Xorg + fbdev (no DRM/mesa needed) + evdev (no udev daemon
# needed) + i3 + xterm. ~30MB total - see ldd closure below. KDE would need
# systemd/dbus/polkit + GB-scale deps, out of scope for this initramfs.
# full ldd closure of the real Xorg ELF (/usr/lib/Xorg, not the /usr/bin/Xorg
# wrapper *script* - ldd on a script silently yields nothing, which is why
# an earlier pass here missed libdrm/libdbus/krb5/etc entirely).
X11_LIBS := libblkid.so.1 libbrotlicommon.so.1 \
  libbrotlidec.so.1 libbz2.so.1.0 libcairo.so.2 libcom_err.so.2 libdatrie.so.1 \
  libdbus-1.so.3 libdrm.so.2 libevdev.so.2 libev.so.4 libexpat.so.1 \
  libffi.so.8 libfontconfig.so.1 libfontenc.so.1 libfreetype.so.6 \
  libfribidi.so.0 libgcc_s.so.1 libgio-2.0.so.0 libglib-2.0.so.0 \
  libgmodule-2.0.so.0 libgobject-2.0.so.0 libgraphite2.so.3 \
  libgssapi_krb5.so.2 libharfbuzz.so.0 libICE.so.6 libk5crypto.so.3 \
  libkeyutils.so.1 libkrb5.so.3 libkrb5support.so.0 liblzma.so.5 \
  libmount.so.1 libm.so.6 libmtdev.so.1 libncursesw.so.6 libnettle.so.9 \
  libpango-1.0.so.0 libpangocairo-1.0.so.0 libpangoft2-1.0.so.0 \
  libpciaccess.so.0 libpcre2-8.so.0 libpixman-1.so.0 libpng16.so.16 \
  libresolv.so.2 libSM.so.6 libstartup-notification-1.so.0 libsystemd.so.0 \
  libthai.so.0 libtirpc.so.3 libudev.so.1 libunwind.so.8 libutempter.so.0 \
  libuuid.so.1 libX11.so.6 libX11-xcb.so.1 libXau.so.6 libXaw.so.7 \
  libxcb-cursor.so.0 libxcb-icccm.so.4 libxcb-image.so.0 libxcb-keysyms.so.1 \
  libxcb-randr.so.0 libxcb-render.so.0 libxcb-render-util.so.0 \
  libxcb-shape.so.0 libxcb-shm.so.0 libxcb.so.1 libxcb-util.so.1 \
  libxcb-xinerama.so.0 libxcb-xkb.so.1 libxcb-xrm.so.0 libxcvt.so.0 \
  libXdmcp.so.6 libXext.so.6 libXfont2.so.2 libXft.so.2 libxkbcommon.so.0 \
  libxkbcommon-x11.so.0 libXmu.so.6 libXmuu.so.1 libXpm.so.4 libXrender.so.1 \
  libxshmfence.so.1 libXt.so.6 libyajl.so.2 libz.so.1 libxkbfile.so.1

initramfs.gz: init forshell fastfetch
	rm -rf irfs && mkdir -p irfs/proc irfs/dev irfs/sys irfs/bin irfs/lib64 \
	  irfs/usr/share/terminfo/l irfs/usr/share/terminfo/d irfs/lib/modules \
	  irfs/persist irfs/etc/ssl/certs irfs/usr/bin irfs/tmp \
	  irfs/usr/share/fonts/TTF irfs/root irfs/usr/lib/xorg irfs/var/log irfs/esp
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
	cp -L /usr/bin/Xorg irfs/usr/bin/Xorg
	mkdir -p irfs/usr/lib
	cp -L /usr/lib/Xorg irfs/usr/lib/Xorg
	cp -L /usr/bin/i3 irfs/usr/bin/i3
	cp -L /usr/bin/xterm irfs/usr/bin/xterm
	cp -L /usr/bin/xinit irfs/usr/bin/xinit
	cp -L /usr/bin/startx irfs/usr/bin/startx
	cp -L /usr/bin/mcookie irfs/usr/bin/mcookie
	cp -L /usr/bin/xauth irfs/usr/bin/xauth
	cp -L /usr/bin/xkbcomp irfs/usr/bin/xkbcomp
	cp -L /usr/bin/feh irfs/usr/bin/feh
	cp -L /usr/lib/libbz2.so.1.0 irfs/lib64/libbz2.so.1.0
	cp -L /usr/lib/libexif.so.12 irfs/lib64/libexif.so.12
	cp -L /usr/lib/libImlib2.so.1 irfs/lib64/libImlib2.so.1
	cp -L /usr/lib/libXinerama.so.1 irfs/lib64/libXinerama.so.1
	cp -L /usr/lib/libjpeg.so.8 irfs/lib64/libjpeg.so.8
	mkdir -p irfs/usr/lib/imlib2
	cp -r /usr/lib/imlib2/loaders irfs/usr/lib/imlib2/loaders
	mkdir -p irfs/usr/share/X11
	cp -r /usr/share/xkeyboard-config-2 irfs/usr/share/xkeyboard-config-2
	ln -sf ../xkeyboard-config-2 irfs/usr/share/X11/xkb
	ln -sf Xorg irfs/usr/bin/X
	for l in $(X11_LIBS); do cp -L /usr/lib/$$l irfs/lib64/$$l 2>/dev/null || true; done
	cp -r /usr/lib/xorg/modules irfs/usr/lib/xorg/modules
	cp -L /usr/share/fonts/TTF/DejaVuSans.ttf irfs/usr/share/fonts/TTF/DejaVuSans.ttf
	mkdir -p irfs/etc/fonts
	printf '<fontconfig><dir>/usr/share/fonts</dir><cachedir>/tmp/fc</cachedir></fontconfig>' > irfs/etc/fonts/fonts.conf
	cp genxorg.sh irfs/root/genxorg.sh
	cp setwall.sh irfs/root/setwall.sh
	cp startgui.sh irfs/bin/startgui
	cp xinitrc irfs/root/.xinitrc
	cp i3config irfs/root/.i3config
	sed -i 's#exec i3#exec i3 -c /root/.i3config#' irfs/root/.xinitrc
	chmod +x irfs/root/.xinitrc irfs/root/genxorg.sh irfs/root/setwall.sh irfs/bin/startgui \
	  irfs/usr/bin/Xorg irfs/usr/lib/Xorg irfs/usr/bin/i3 irfs/usr/bin/xterm irfs/usr/bin/xinit irfs/usr/bin/startx irfs/usr/bin/mcookie irfs/usr/bin/xauth irfs/usr/bin/xkbcomp irfs/usr/bin/feh
	for l in $(PACMAN_LIBS); do cp -L /usr/lib/$$l irfs/lib64/$$l; done
	cp -L /etc/ssl/certs/ca-certificates.crt irfs/etc/ssl/certs/ca-certificates.crt
	cp /etc/resolv.conf irfs/etc/resolv.conf
	printf 'hosts: files dns\n' > irfs/etc/nsswitch.conf
	printf 'jos\n' > irfs/etc/hostname
	printf '[options]\nRootDir = /persist\nDBPath = /persist/var/lib/pacman\nCacheDir = /persist/var/cache/pacman/pkg\nSigLevel = Never\nArchitecture = auto\n\n[core]\nServer = https://geo.mirror.pkgbuild.com/core/os/x86_64\n\n[extra]\nServer = https://geo.mirror.pkgbuild.com/extra/os/x86_64\n' > irfs/etc/pacman.conf
	cp -L $$(command -v busybox) irfs/bin/busybox
	for a in sh ls cat mkdir rm rmdir cp mv touch pwd echo grep sed find head tail \
	         wc sort uniq less more chmod chown ln mount umount df du ps kill \
	         which whoami hostname uname date sleep tar gzip gunzip xargs tee \
	         basename dirname mktemp readlink stat env printenv id free vi \
	         udhcpc ifconfig ip ping route wget nc telnet ftpget nslookup \
	         traceroute insmod rmmod lsmod modprobe depmod \
	         clear reset poweroff halt shutdown reboot timeout; do \
	    ln -sf busybox irfs/bin/$$a; \
	done
	zstd -dc $(KMOD_DIR)/net/core/failover.ko.zst   > irfs/lib/modules/failover.ko
	zstd -dc $(KMOD_DIR)/drivers/net/net_failover.ko.zst > irfs/lib/modules/net_failover.ko
	zstd -dc $(KMOD_DIR)/drivers/net/virtio_net.ko.zst   > irfs/lib/modules/virtio_net.ko
	zstd -dc $(KMOD_DIR)/drivers/usb/storage/usb-storage.ko.zst > irfs/lib/modules/usb-storage.ko
	zstd -dc $(KMOD_DIR)/drivers/usb/storage/uas.ko.zst > irfs/lib/modules/uas.ko
	zstd -dc $(KMOD_DIR)/fs/fat/fat.ko.zst  > irfs/lib/modules/fat.ko
	zstd -dc $(KMOD_DIR)/fs/fat/vfat.ko.zst > irfs/lib/modules/vfat.ko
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
