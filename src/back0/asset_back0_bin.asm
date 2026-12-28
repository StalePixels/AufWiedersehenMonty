; sp.py asset: data/back0.bin
; symbol: back0_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove back0_bin back0
; back0_bin is the first byte of data/back0.bin. No length is stored after the data.

SECTION BANK_37

PUBLIC _back0_bin

_back0_bin:
    BINARY "../../data/back0.bin"
