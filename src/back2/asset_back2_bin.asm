; sp.py asset: data/back2.bin
; symbol: back2_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove back2_bin back2
; back2_bin is the first byte of data/back2.bin. No length is stored after the data.

SECTION BANK_39

PUBLIC _back2_bin

_back2_bin:
    BINARY "../../data/back2.bin"
