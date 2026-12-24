#!/bin/bash
# A Fedora Rawhide test VM for the release test: Plasma, Discover with the spk backend, spk, no SmechOS packages.
# Run as root on Fedora.  Usage: build-vm.sh DISCOVER_BUILD_DIR SPK_BINARY WORKDIR
set -euo pipefail
[ $# = 3 ] && [ "$(id -u)" = 0 ] || { echo "usage (as root): $0 discover-build spk workdir" >&2; exit 2; }
build=$1 spk=$2 work=$(readlink -m "$3"); root=$work/root
cleanup() { for m in dev/pts dev sys proc; do mountpoint -q "$root/$m" && umount -l "$root/$m"; done; true; }
trap cleanup EXIT
mkdir -p "$root"
echo "== packages"
dnf -q -y --installroot="$root" --use-host-config --releasever=rawhide --setopt=install_weak_deps=False install \
    fedora-release filesystem bash coreutils systemd systemd-udev systemd-pam systemd-networkd dbus-broker polkit \
    kernel-core kernel-modules-core kernel-modules dracut sudo passwd shadow-utils util-linux \
    plasma-workspace plasma-desktop kwin polkit-kde plasma-discover plasma-discover-libs konsole \
    libsolv rpm libglvnd-gles appstream-data NetworkManager mesa-dri-drivers dejavu-sans-fonts google-noto-sans-fonts fedora-repos appstream
echo "== Discover with spk"
DESTDIR=$root cmake --install "$build" > "$work/install.log"
install -m 0755 "$spk" "$root/usr/bin/spk"
mount -t proc proc "$root/proc"; mount --rbind /sys "$root/sys"; mount --make-rslave "$root/sys"
mount --bind /dev "$root/dev"; mount --bind /dev/pts "$root/dev/pts"
rm -f "$root/etc/resolv.conf"; cp /etc/resolv.conf "$root/etc/resolv.conf"
chroot "$root" ldconfig
chroot "$root" spk -y update 2>&1 | tail -4
echo "== user and boot"
chroot "$root" id tester >/dev/null 2>&1 || chroot "$root" useradd -m -G wheel,video,render,input tester
pass=$(head -c 24 /dev/urandom | base64 | tr -dc 'a-z' | head -c 12)
echo "tester:$pass" | chroot "$root" chpasswd; (umask 077; echo "$pass" > "$work/password")
kver=$(ls "$root/usr/lib/modules" | head -1)
chroot "$root" dracut -q --force --no-hostonly --add-drivers "virtio_blk virtio_pci" /boot/initrd-test.img "$kver"
echo '/dev/vda / ext4 defaults 0 1' > "$root/etc/fstab"; echo spktest > "$root/etc/hostname"
printf '[Match]\nName=en*\n[Network]\nDHCP=yes\n' > "$root/etc/systemd/network/20-wired.network"
systemctl --root="$root" enable NetworkManager getty@tty1.service >/dev/null 2>&1
mkdir -p "$root/etc/systemd/system/getty@tty1.service.d"
printf '[Service]\nExecStart=\nExecStart=-/sbin/agetty --autologin tester --noclear %%I $TERM\n' \
    > "$root/etc/systemd/system/getty@tty1.service.d/autologin.conf"
printf '%s\n' 'if [ -z "$WAYLAND_DISPLAY" ] && [ "$(tty)" = /dev/tty1 ]; then exec startplasma-wayland > ~/session.log 2>&1; fi' \
    > "$root/home/tester/.bash_profile"
chroot "$root" chown tester:tester /home/tester/.bash_profile
rm -f "$root/etc/resolv.conf"; printf 'nameserver 10.0.2.3\n' > "$root/etc/resolv.conf"
cp "$root/usr/lib/modules/$kver/vmlinuz" "$work/vmlinuz"; cp "$root/boot/initrd-test.img" "$work/initrd.img"
cleanup
echo "== image"
rm -f "$work/disk.img"; truncate -s 16G "$work/disk.img"; mkfs.ext4 -q -i 8192 -d "$root" "$work/disk.img"
echo "built $work/disk.img"
