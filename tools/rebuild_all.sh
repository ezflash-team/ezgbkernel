#!/bin/bash
# Rebuild both language builds with lcc (no make available in this shell).
set -u
cd "$(dirname "$0")" 2>/dev/null || true
ROOT="C:/Users/chenpy/Documents/Work/EZ/GBC_pro/new_kernel_en"
cd "$ROOT" || exit 1

LCC=../SDCC/gbdk/bin/lcc.exe
CFLAGS="-Isource -Wf--include=port_types.h"

EN_C="main ezgb_hw diskio ff ff_1 ff_2 ff_3 ff_4 ffunicode SD_operate GBcard_OP RTC Help UI Bank_fun fill_fast"
ZH_C="main ezgb_hw diskio ff ff_1 ff_2 ff_3 ff_4 ffunicode SD_operate GBcard_OP RTC Help UI Bank_fun ui_zh_home ui_zh asc12x6 list_zh"
ZH_S="ui_zh_fast hzk12_0 hzk12_1 hzk12_2 hzk12_3 hzk12_4 hzk12_5 hzk12_6 hzk12_7 hzk12_8 hzk12_9 hzk12_10 hzk12_11 cp936_0 cp936_1 cp936_2 cp936_3 cp936_4 cp936_5 cp936_6 cp936_7"

mkdir -p build build/zh
rm -f build/*.o build/ezgb.dat build/zh/*.o build/zh/ezgb_zh.dat

ECHO_EN=""; ok=1
for m in $EN_C; do
  if ! $LCC -c -o "build/$m.o" "source/$m.c" $CFLAGS >/tmp/en_$m.log 2>&1; then
    echo "FAIL en $m"; cat /tmp/en_$m.log | head -5; ok=0; break
  fi
  [ -f "build/$m.o" ] || { echo "FAIL en $m (no .o)"; cat /tmp/en_$m.log | head -5; ok=0; break; }
  grep -q "error" /tmp/en_$m.log && { echo "FAIL en $m (error in log)"; head -5 /tmp/en_$m.log; ok=0; break; }
  ECHO_EN="$ECHO_EN build/$m.o"
done
[ $ok -eq 1 ] || exit 1
$LCC -o build/ezgb.dat $ECHO_EN -Wm-yo10 -Wm-yt0x01 -Wm-yn"EZGB" -Wl-b_CODE=0x600 2>/tmp/en_link.log
[ -f build/ezgb.dat ] || { echo "FAIL en link"; head -10 /tmp/en_link.log; exit 1; }

ECHO_ZH=""
for m in $ZH_C; do
  if ! $LCC -c -o "build/zh/$m.o" "source/$m.c" $CFLAGS -DLANG_ZH >/tmp/zh_$m.log 2>&1; then
    echo "FAIL zh $m"; head -5 /tmp/zh_$m.log; ok=0; break
  fi
  [ -f "build/zh/$m.o" ] || { echo "FAIL zh $m (no .o)"; head -5 /tmp/zh_$m.log; ok=0; break; }
  grep -q "error" /tmp/zh_$m.log && { echo "FAIL zh $m (error in log)"; head -5 /tmp/zh_$m.log; ok=0; break; }
  ECHO_ZH="$ECHO_ZH build/zh/$m.o"
done
[ $ok -eq 1 ] || exit 1

for m in $ZH_S; do
  if ! $LCC -c -o "build/zh/$m.o" "source/$m.s" >/tmp/zh_$m.log 2>&1; then
    echo "FAIL zh $m"; head -5 /tmp/zh_$m.log; ok=0; break
  fi
  [ -f "build/zh/$m.o" ] || { echo "FAIL zh $m (no .o)"; head -5 /tmp/zh_$m.log; ok=0; break; }
  ECHO_ZH="$ECHO_ZH build/zh/$m.o"
done
[ $ok -eq 1 ] || exit 1

$LCC -o build/zh/ezgb_zh.dat $ECHO_ZH -Wm-yo30 -Wm-yt0x01 -Wm-yn"EZGB" -Wl-b_CODE=0x600 2>/tmp/zh_link.log
[ -f build/zh/ezgb_zh.dat ] || { echo "FAIL zh link"; head -10 /tmp/zh_link.log; exit 1; }

grep -iE "Multiple write|Possible overflow|Undefined" /tmp/en_link.log /tmp/zh_link.log
md5sum build/ezgb.dat build/zh/ezgb_zh.dat
ls -l build/ezgb.dat build/zh/ezgb_zh.dat
