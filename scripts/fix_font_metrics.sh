#!/bin/sh
set -eu

font=$1

read_number() {
    od -An -t u1 -j "$1" -N "$2" "$font" |
        awk -v count="$2" 'BEGIN { factor=1 } {
            for (i=1; i<=NF; ++i) { value += $i*factor; factor *= 256; ++bytes }
        } END { if (bytes != count) exit 1; printf "%.0f", value }'
}

has_magic() {
    [ "$(dd if="$font" bs=1 skip="$1" count=4 2>/dev/null)" = "$2" ]
}

has_magic 0 CFNT
[ "$(read_number 4 2)" -eq 65279 ]
finf=$(read_number 6 2)
has_magic "$finf" FINF
replacement=$(read_number "$((finf + 10))" 2)
widths=$(read_number "$((finf + 20))" 4)
while [ "$widths" -ge 8 ]; do
    block=$((widths - 8))
    has_magic "$block" CWDH
    first=$(read_number "$widths" 2)
    last=$(read_number "$((widths + 2))" 2)
    if [ "$replacement" -ge "$first" ] && [ "$replacement" -le "$last" ]; then
        start=$((widths + 8 + 3 * (replacement - first)))
        size=$(read_number "$((block + 4))" 4)
        [ "$((start + 3))" -le "$((block + size))" ]
        # mkbcfnt may leave FINF.defaultWidth uninitialized.
        dd if="$font" bs=1 skip="$start" count=3 2>/dev/null |
            dd of="$font" bs=1 seek="$((finf + 12))" count=3 conv=notrunc 2>/dev/null
        exit
    fi
    next=$(read_number "$((widths + 4))" 4)
    [ "$next" -gt "$widths" ] || break
    widths=$next
done

echo "Missing BCFNT replacement glyph metrics" >&2
exit 1
