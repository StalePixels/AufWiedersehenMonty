; sp.py asset: data/back1.bin
; symbol: back1_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove back1_bin back1
; back1_bin is the first byte of data/back1.bin. No length is stored after the data.

SECTION BANK_38

PUBLIC _back1_bin

_back1_bin:
    BINARY "../../data/back1.bin"
