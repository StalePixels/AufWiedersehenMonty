# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := view front back0 back1 back2 rules
SP_BANK_view := 23
SP_BANK_front := 12
SP_BANK_back0 := 37
SP_BANK_back1 := 38
SP_BANK_back2 := 39
SP_BANK_rules := 22
SP_PAGE_NAMES := boot disk
SP_PAGE_boot := 40
SP_PAGE_disk := 41

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_view := 
SP_ASSETS_front := 
SP_ASSETS_back0 := data/back0.bin
SP_ASSETS_back1 := data/back1.bin
SP_ASSETS_back2 := data/back2.bin
SP_ASSETS_rules := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank view: 16K bank 23, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23 --constsegBANK_23 \
		--datasegBANK_23 --bsssegBANK_23 \
		$(SP_SRCS_view) -o$@

# Bank front: 16K bank 12, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_front)),$(TMP_DIR)/bank_front.o)
$(TMP_DIR)/bank_front.o: $(call sp_lst_files,src/front/front.lst) $(SP_ASSETS_front) $(DEPS) | dirs
	$(SAY) "  CC    bank front (src/front/front.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_12 --constsegBANK_12 \
		--datasegBANK_12 --bsssegBANK_12 \
		$(SP_SRCS_front) -o$@

# Bank back0: 16K bank 37, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_back0)),$(TMP_DIR)/bank_back0.o)
$(TMP_DIR)/bank_back0.o: $(call sp_lst_files,src/back0/back0.lst) $(SP_ASSETS_back0) $(DEPS) | dirs
	$(SAY) "  CC    bank back0 (src/back0/back0.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_37 --constsegBANK_37 \
		--datasegBANK_37 --bsssegBANK_37 \
		$(SP_SRCS_back0) -o$@

# Bank back1: 16K bank 38, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_back1)),$(TMP_DIR)/bank_back1.o)
$(TMP_DIR)/bank_back1.o: $(call sp_lst_files,src/back1/back1.lst) $(SP_ASSETS_back1) $(DEPS) | dirs
	$(SAY) "  CC    bank back1 (src/back1/back1.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_38 --constsegBANK_38 \
		--datasegBANK_38 --bsssegBANK_38 \
		$(SP_SRCS_back1) -o$@

# Bank back2: 16K bank 39, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_back2)),$(TMP_DIR)/bank_back2.o)
$(TMP_DIR)/bank_back2.o: $(call sp_lst_files,src/back2/back2.lst) $(SP_ASSETS_back2) $(DEPS) | dirs
	$(SAY) "  CC    bank back2 (src/back2/back2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_39 --constsegBANK_39 \
		--datasegBANK_39 --bsssegBANK_39 \
		$(SP_SRCS_back2) -o$@

# Bank rules: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_rules) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@
