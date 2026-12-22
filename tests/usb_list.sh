#!/bin/bash
# The USB list as a whole: a real list of an NBT -> our stand-in for "usb" -> the host program's own find_phone();
# and the controller's own look at the list, adapter(), in dash and in ksh
cd "$(dirname "$0")"; sh build.sh || exit 2; C=${CTL:-../src/controller/wireless.sh}; AL=$(sed -n 's/^ADAPTERS="\(.*\)"$/\1/p' $C); W=$(mktemp -d /tmp/usblist.XXXXXX); mkdir $W/u $W/bin; export LIST=$W/list; printf '#!/bin/sh\ncat $LIST\n' > $W/real; chmod +x $W/real
{ echo '#!/bin/sh'; echo "ADS=' $AL $(sed -n 's/^CDMODE=\([0-9a-f:]*\).*/\1/p' $C) '"; sed -n '/^  cat > $U\/usb.new/,/^X$/p' $C | sed '1d;$d' | sed -e "s#REALUSB#$W/real#g" -e "s#UDIR#$W/u#g"; } > $W/bin/usb; chmod +x $W/bin/usb   # as names() of wireless.sh writes it
blk() { printf '\nDevice Address             : %s\nVendor                     : 0x%s (x)\nProduct                    : 0x%s (y)\nClass                      : 0x%s (z)\n' $1 $2 $3 $4; }
BE() { sed -n '1,/^Protocol/p' usb-list.txt; }; BAD=0
t() { # name, mode, expected, times; the list on stdin
  cat > $LIST; rm -f $W/u/*; for x in $2; do echo $$ > $W/u/$x; done; r=$(PATH=$W/bin:$PATH build/ns -1 $4); case "$r" in $3) echo "  ok   [$2] $1: $r";; *) echo "BAD  [$2] $1: $r (expected $3)"; touch $W/bad;; esac; }   # a file: t runs behind a pipe, a variable would be lost
A=usb-list.txt
cat $A | t "adapter" "" "Android? 2357:011e*" 1; { cat $A; blk 3 05ac 12a8 00; } | t "adapter+iPhone without us" "" "SEVERAL*" 1
for m in hide "hide on"; do
  { cat $A; blk 3 05ac 12a8 00; } | t "adapter+iPhone" "$m" "iPhone on the cable -> iPhone on the cable" 2
  { cat $A; blk 3 18d1 2d00 00; } | t "adapter+Android Auto" "$m" "Android accessory" 1
  { cat $A; blk 3 04e8 6860 00; } | t "adapter+Android phone" "$m" "Android? 04e8:6860" 1
  { cat $A; blk 3 05ac 12a8 00; blk 4 05ac 12a8 00; blk 5 0781 5581 00; } | t "adapter+2 iPhones+USB stick" "$m" "SEVERAL DEVICES" 1
  { BE; blk 3 05ac 12a8 00; } | t "iPhone without the adapter" "$m" "iPhone on the cable" 1; done
cat $A | t "adapter" hide "nothing -> nothing" 2; cat $A | t "adapter" "hide on" "wireless bridge" 1
{ BE; blk 7 2357 011e 00; } | t "adapter at another address" "hide on" "wireless bridge" 1
{ cat $A; blk 5 0781 5581 08; } | t "adapter+USB stick (08)" "hide on" "wireless bridge" 1
{ cat $A; blk 5 0781 5581 00; } | t "adapter+USB stick (00)" "hide on" "Android? 0781:5581 -> nothing*wireless bridge" 13
{ BE; blk 3 05ac 12a8 00; } > $LIST; for m in "" hide; do rm -f $W/u/*; [ -n "$m" ] && echo $$ > $W/u/hide; $W/bin/usb | cmp -s - $LIST && echo "  ok   [$m] without the adapter the list is byte for byte the original" || { echo "BAD  the list was changed [$m]"; BAD=1; }; done
echo 999999 > $W/u/hide; echo 999999 > $W/u/on; cat $A > $LIST; $W/bin/usb | cmp -s - $LIST && echo "  ok   controller dead: the original list" || { echo "BAD  after the controller died"; BAD=1; }
# every adapter of the controller's list (ADAPTERS), and what is none: vendor and product must be of the same device
set -- $AL; NA=$#; [ $NA -ge 26 ] || { echo "BAD  the controller's list has $NA adapters"; BAD=1; }
for s in dash ksh; do command -v $s >/dev/null || { echo "missing: $s"; exit 2; }; done
for i in $AL; do { BE; blk 2 ${i%:*} ${i#*:} 00; } | t "adapter $i" "hide on" "wireless bridge" 1; done
for i in 0bda:0811 2357:0120 7392:b611; do v=${i%:*}; p=${i#*:}; { BE; blk 2 $v $p 00; } | t "adapter $i" "" "Android? $i*" 1
  for m in hide "hide on"; do
    { BE; blk 2 $v $p 00; blk 3 05ac 12a8 00; } | t "$i+iPhone" "$m" "iPhone on the cable -> iPhone on the cable" 2
    { BE; blk 3 05ac 12a8 00; blk 7 $v $p 00; } | t "iPhone+$i" "$m" "iPhone on the cable -> iPhone on the cable" 2
    { BE; blk 2 $v $p 00; blk 3 18d1 2d00 00; } | t "$i+Android Auto" "$m" "Android accessory" 1
    { BE; blk 2 $v $p 00; blk 3 04e8 6860 00; } | t "$i+Android phone" "$m" "Android? 04e8:6860" 1; done; done
{ BE; blk 2 2357 010c 00; } | t "the same maker, another chip" "hide on" "Android? 2357:010c" 1
{ BE; blk 2 0bda 8153 00; } | t "Realtek, but a network adapter for a cable" "hide on" "Android? 0bda:8153" 1
{ BE; blk 2 0bda 1a2b 00; } | t "an adapter that is still a disk, while it is switched" "hide" "nothing" 1
{ BE; blk 2 2357 010c 00; blk 3 0bda 011e 00; } | t "2357 on one device, 011e on the next" "hide on" "SEVERAL DEVICES" 1
# the same in both shells, without the host program: the stand-in's list (with us alive) and the controller's own adapter()
ls_() { BE; for d in $*; do blk ${d//:/ }; done; }   # devices as address:vendor:product:class
hid() { rm -f $W/u/*; echo $$ > $W/u/hide; $s $W/bin/usb | cmp -s - $1; }   # is the stand-in's list the file $1?
ad() { [ "$($s $W/ad.sh < $LIST)" = "$1" ]; }
{ sed -n '/^ADAPTERS=/p' $C; sed -n "/^NL='\$/,/^adapter() {/{p;/^adapter() {/q;}" $C; echo '  plugged "$ADAPTERS" && ADAPTER=$ui; }'; echo 'USBS=$(cat); adapter && echo "yes $ADAPTER" || echo no'; } > $W/ad.sh
{ BE; echo; } > $W/be; { ls_ 3:05ac:12a8:00 5:0781:5581:08; echo; } > $W/ph   # the empty line before the adapter's block stays
{ BE; printf '\nDevice Address             : 5\nVendor                     : 0x0781 (0x2357 Vendor 0x2357)\nProduct                    : 0x5581 (0x011e Product 0x011e)\n'; } > "$W/its numbers in another device's name"
{ BE; printf '\nDevice Address             : 2\nVendor                     : 0x0bda (x)\n'; blk 3 7392 0811 00; } > "$W/a device without a product, then the product"
NO=("" 2:2357:010c:00 2:0bda:8153:00 3:05ac:12a8:00 4:18d1:2d00:00 5:0781:5581:00 "2:2357:010c:00 3:0bda:011e:00" "2:0bda:8153:00 3:7392:0811:00" "2:7392:0001:00 3:0001:a811:00" "2:0001:011e:00 3:2357:0001:00" "3:05ac:12a8:00 4:18d1:2d00:00 5:0781:5581:08")
for s in dash ksh; do n=0; k=0
  for i in $AL; do
    ls_ 2:$i:00 > $LIST; hid $W/be && ad "yes $i" && n=$((n+1)) || { echo "BAD  [$s] $i alone: hidden and found?"; BAD=1; }
    ls_ 3:05ac:12a8:00 5:0781:5581:08 7:$i:00 > $LIST; hid $W/ph && ad "yes $i" && n=$((n+1)) || { echo "BAD  [$s] $i after other devices: hidden and found?"; BAD=1; }; done
  [ $n = $((NA*2)) ] && echo "  ok   [$s] each of the $NA adapters, alone and after other devices: only its block is hidden, adapter() names it"
  for x in "${NO[@]}"; do ls_ $x > $LIST; hid $LIST && ad no && k=$((k+1)) || { echo "BAD  [$s] taken for an adapter: ${x:-no device}"; BAD=1; }; done
  for o in "its numbers in another device's name" "a device without a product, then the product"; do cp "$W/$o" $LIST; hid $LIST && ad no && k=$((k+1)) || { echo "BAD  [$s] taken for an adapter: $o"; BAD=1; }; done
  [ $k = $((${#NO[@]}+2)) ] && echo "  ok   [$s] $k lists without an adapter (another chip, Realtek's other devices, phones, vendor and product on two devices, numbers in a name): nothing hidden, adapter() says no"
  cat $A > $LIST; ad "yes 2357:011e" && echo "  ok   [$s] adapter(): the NBT's real list" || { echo "BAD  [$s] adapter(): the NBT's real list"; BAD=1; }
  blk 1 0bda a811 00 | sed 1d > $LIST; ad "yes 0bda:a811" && : > $LIST && ad no && echo "  ok   [$s] adapter(): a list that begins with the device, an empty list" || { echo "BAD  [$s] adapter(): a list that begins with the device, an empty list"; BAD=1; }; done
[ -f $W/bad ] && BAD=1; rm -rf $W; [ $BAD = 0 ] && echo "USB LIST GOOD" || { echo "USB LIST: ERRORS"; exit 1; }
