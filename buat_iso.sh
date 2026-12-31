#!/bin/sh
# Pakai: sh buat_iso.sh  (butuh PSPSDK dan xorriso)
set -e
make
rm -rf iso
mkdir -p iso/PSP_GAME/SYSDIR
cp garda.prx iso/PSP_GAME/SYSDIR/EBOOT.BIN
cp garda.prx iso/PSP_GAME/SYSDIR/BOOT.BIN
mksfoex -s DISC_ID=HBRW00001 -s DISC_VERSION=1.00 -s CATEGORY=UG \
  -s PSP_SYSTEM_VER=1.00 -d BOOTABLE=1 -d REGION=32768 \
  "Garda Arena" iso/PSP_GAME/PARAM.SFO
printf 'HBRW-00001|0000000000000001|0001|G' > iso/UMD_DATA.BIN
xorriso -as mkisofs -iso-level 4 -sysid "PSP GAME" -V GARDA -o garda.iso iso
echo "Selesai: garda.iso"
