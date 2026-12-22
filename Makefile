.DEFAULT_GOAL := us
.DELETE_ON_ERROR:
.PHONY: setup us pal jpn all extract verify

PYTHON := .venv/bin/python3
IDO_DIR := tools/ido-recomp/linux
CC := $(IDO_DIR)/cc
BUILD_DIR := build
SRC_DIR := src
MATH_DIR := src/math
LIBULTRA_DIR := libultra
TARGET := build/jfg.us
LD_SCRIPT := ver/jfg.us.ld
SYMBOLS := $(addprefix ver/symbols/,undefined_syms.txt undefined_funcs_auto.us.txt \
           undefined_syms_auto.us.txt undefined_syms.us.txt)
TRAPS := ver/symbols/overlay_funcs_to_trap.txt

IDO_URL := https://github.com/decompals/ido-static-recomp/releases/download/v1.2/ido-5.3-recomp-linux.tar.gz
IDO_SHA256 := ab5c741561f80913d58c8b074771f23941a3edd312505a8ebed6d1dfeb65e506

setup: .venv/.requirements $(CC)
	mkdir -p baseroms

.venv/.requirements: requirements.txt
	python3 -m venv .venv
	$(PYTHON) -m pip install -r requirements.txt
	touch $@

# Verify the complete distribution before installing any compiler programs.
$(CC):
	@set -eu; \
	mkdir -p tools/ido-recomp; \
	tmp=$$(mktemp -d tools/ido-recomp/.download-XXXXXXXX); \
	trap 'rm -rf "$$tmp"' EXIT; \
	wget --no-hsts -nv -O "$$tmp/ido.tar.gz" $(IDO_URL); \
	echo "$(IDO_SHA256)  $$tmp/ido.tar.gz" | sha256sum -c -; \
	mkdir -p $(IDO_DIR); \
	tar -xzf "$$tmp/ido.tar.gz" --no-same-owner -C $(IDO_DIR); \
	test -x $@

all:
	$(MAKE) us
	$(MAKE) pal
	$(MAKE) jpn

# Read the US linker script only after Splat has finished writing it.
us: extract
	$(MAKE) -rB --no-print-directory verify

pal jpn:
	$(PYTHON) tools/region_units.py $@

extract:
	$(PYTHON) tools/retail_pixels.py
	$(PYTHON) -m splat split ver/splat/jfg.us.yaml

ifneq ($(wildcard $(LD_SCRIPT)),)
OBJECTS := $(sort $(shell grep -oE 'build/[[:alnum:]_./]+\.o' $(LD_SCRIPT)))
endif

verify: $(TARGET).z64
	cmp $< baseroms/baserom.us.z64
	@echo "$< matches the US cartridge."

$(TARGET).z64: $(TARGET).elf
	mips-linux-gnu-objcopy -O binary --pad-to=0x2000000 --gap-fill=0xFF $< $@

$(TARGET).elf: $(LD_SCRIPT) $(SYMBOLS) $(OBJECTS)
	mips-linux-gnu-ld $(addprefix -T ,$(LD_SCRIPT) $(SYMBOLS)) -Map $(TARGET).map -o $@

INCLUDES := $(addprefix -I , . include include/libc include/PR include/sys assets src libultra \
            libultra/src/gu libultra/src/libc libultra/src/io libultra/src/sc \
            libultra/src/os src/hasm/ido libultra/src/naudio)
DEFINES := -D_FINALROM -DNDEBUG -DTARGET_N64 -DF3DDKR_GBI -DN_MICRO -DVERSION_us \
           -DANTI_TAMPER=1 -D_MIPS_SZLONG=32 -DRAREDIFFS -DJFGDIFFS
LIBULTRA_VERSION_DEFINE := -DBUILD_VERSION=6 -DBUILD_VERSION_STRING=\"2.0I\"
OPT_FLAGS := -O2
MIPSISET := -mips1
CC_WARNINGS := -fullwarn -Xfullwarn -woff 838,649,624,835,516
RETAIL_C_FLAGS = -G 0 -non_shared -Xcpluscomm -nostdinc -Wab,-r4300_mul $(DEFINES) $(INCLUDES) \
                 $(LIBULTRA_VERSION_DEFINE) $(CC_WARNINGS) $(OPT_FLAGS) $(MIPSISET)
ASFLAGS := -march=vr4300 -32 -G0 --defsym ANTI_TAMPER=1 --defsym _MIPS_SIM=1 \
           --defsym mips=1 --defsym VERSION_us=1 $(INCLUDES)

# tools/region_units.py reads the rules from flash through the last SDK override.
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/flash/%.c.o: MIPSISET := -mips1

$(BUILD_DIR)/$(LIBULTRA_DIR)/src/gu/sinf.c.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/gu/sinf.c.o: MIPSISET := -mips2

# IDO lowers the square root intrinsic from MIPS II onward.
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/gu/sqrtf.c.o: MIPSISET := -mips2

$(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/%.c.o: LIBULTRA_VERSION_DEFINE := -DBUILD_VERSION=7
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/%.c.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/%.c.o: OPT_FLAGS := -O2 -g3
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/pimgr.c.o: MIPSISET := -mips1

# Files to be compiled with -O1
IO_OPT_O1_FILES := ai.c.o aigetlen.c.o aisetfreq.c.o aisetnextbuf.c.o \
				contreaddata.c.o controller.c.o crc.c.o dp.c.o dpsetnextbuf.c.o dpsetstat.c.o \
				leointerrupt.c.o pfsdeletefile.c.o sirawdma.c.o sirawread.c.o sirawwrite.c.o si.c.o siacs.c.o \
				sp.c.o spgetstat.c.o sprawdma.c.o spsetpc.c.o spsetstat.c.o sptask.c.o sptaskyield.c.o \
				sptaskyielded.c.o vi.c.o viblack.c.o vigetcurrcontext.c.o vigetcurrframebuf.c.o \
				vigetnextframebuf.c.o visetevent.c.o visetmode.c.o visetspecial.c.o viswapbuf.c.o viswapcontext.c.o
$(addprefix $(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/,$(IO_OPT_O1_FILES)): OPT_FLAGS := -O1

# Files to be compiled just with -O2 and not -g3
IO_OPT_O2_FILES := pimgr.c.o vimgr.c.o
$(addprefix $(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/,$(IO_OPT_O2_FILES)): OPT_FLAGS := -O2

# Files that are matching libultra version 6 diffs
IO_BUILD_VERSION_6_FILES := $(IO_OPT_O1_FILES) $(IO_OPT_O2_FILES)
$(addprefix $(BUILD_DIR)/$(LIBULTRA_DIR)/src/io/,$(IO_BUILD_VERSION_6_FILES)): LIBULTRA_VERSION_DEFINE := -DBUILD_VERSION=6

$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/%.c.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/ll.c.o: MIPSISET := -mips3 -32
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/llcvt.c.o: MIPSISET := -mips3 -32
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/ll.c.o: OPT_FLAGS := -O1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/llcvt.c.o: OPT_FLAGS := -O1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/ldiv.c.o: OPT_FLAGS := -O3
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/xldtob.c.o: OPT_FLAGS := -O3
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/xlitob.c.o: OPT_FLAGS := -O3
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/libc/xprintf.c.o : OPT_FLAGS := -O3

$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/%.c.o: OPT_FLAGS := -O1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/%.c.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/createthread.c.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/initialize.c.o: OPT_FLAGS := -O2 -g3
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/createthread.c.o: MIPSISET := -mips1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/initialize.c.o: LIBULTRA_VERSION_DEFINE := -DBUILD_VERSION=7
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/destroythread.c.o: LIBULTRA_VERSION_DEFINE := -D__GNUC__

# Libultra assembly files
$(BUILD_DIR)/$(LIBULTRA_DIR)/%.s.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(LIBULTRA_DIR)/%.s.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/%.s.o: OPT_FLAGS := -O1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/%.s.o: MIPSISET := -mips1
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/writebackdcache.s.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/invaldcache.s.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/invalicache.s.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/unmaptlball.s.o: MIPSISET := -mips2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/exceptasm.s.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/os/exceptasm.s.o: MIPSISET := -mips3 -32

$(BUILD_DIR)/$(LIBULTRA_DIR)/src/naudio/%.c.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(LIBULTRA_DIR)/src/naudio/%.c.o: MIPSISET := -mips2

# Debug optimization profile for the n_audio objects.
AUDIO_G := alsurround.c.o cents2ratio.c.o n_alsynsetdistort.c.o n_alsynsetlpffreq.c.o \
           n_alsynsetlpfgain.c.o n_auxbus.c.o n_csq.c.o n_cseq.c.o \
           n_cspsetvol.c.o n_alcspchan.c.o n_resample.c.o n_resample2.c.o \
           n_cspgetstate.c.o n_cspgettempo.c.o n_csplayer.c.o n_cspmessage.c.o \
           n_cspplay.c.o n_cspsendmidi.c.o n_cspsetchlvol.c.o n_cspsetpan.c.o \
           n_cspsetseq.c.o n_cspsettempo.c.o n_cspstop.c.o n_drvrNew.c.o \
           n_env.c.o n_event.c.o n_load.c.o n_mainbus.c.o \
           n_reverb.c.o n_save.c.o n_seqplayer.c.o n_sl.c.o \
           n_synaddplayer.c.o n_synallocfx.c.o n_synallocvoice.c.o n_syndelete.c.o \
           n_synfreevoice.c.o n_syngetfxref.c.o n_synremoveplayer.c.o n_synsetfxmix.c.o \
           n_synsetfxparam.c.o n_synsetpan.c.o n_synsetpitch.c.o n_synsetpriority.c.o \
           n_synsetvol.c.o n_synstartvoiceparam.c.o n_synstopvoice.c.o n_synthesizer.c.o \
           sl.c.o slHeap.c.o
$(addprefix $(BUILD_DIR)/$(LIBULTRA_DIR)/src/naudio/,$(AUDIO_G)): OPT_FLAGS := -g

$(BUILD_DIR)/$(SRC_DIR)/gsSnd.c.o: OPT_FLAGS := -g
$(BUILD_DIR)/$(SRC_DIR)/gsSnd.c.o: MIPSISET := -mips2
$(BUILD_DIR)/$(SRC_DIR)/hasm/ido/%.s.o: MIPSISET := -mips3 -32
$(BUILD_DIR)/$(MATH_DIR)/%.c.o: OPT_FLAGS := -g
$(BUILD_DIR)/$(MATH_DIR)/%.c.o: MIPSISET := -mips2
$(BUILD_DIR)/$(MATH_DIR)/math_transform.c.o: OPT_FLAGS := -O3
$(BUILD_DIR)/$(MATH_DIR)/matrix_identity.c.o: OPT_FLAGS := -O2
$(BUILD_DIR)/$(SRC_DIR)/diCpuTraceCurrentStack.c.o: OPT_FLAGS := -dollar
$(BUILD_DIR)/$(LIBULTRA_DIR)/%.c.o: CC_WARNINGS := -w

# Route resident imports to the game's RunLink dispatcher.
route_imports = $(PYTHON) tools/patch_symbols.py $(TRAPS) $@ $@
$(BUILD_DIR)/%.c.o: %.c tools/patch_symbols.py $(TRAPS) tools/patchmips3.py
	@mkdir -p $(@D)
	$(CC) -c $(RETAIL_C_FLAGS) -o $@ $<
	@$(if $(filter -mips3,$(MIPSISET)),$(PYTHON) tools/patchmips3.py $@)
	@$(if $(filter-out src/overlays/% libultra/%,$<),$(route_imports))

define assemble_ido
	@mkdir -p $(@D)
	$(CC) -c $(RETAIL_C_FLAGS) -o $@ $<
	mips-linux-gnu-strip --strip-unneeded $@
	@$(if $(filter -mips3,$(MIPSISET)),$(PYTHON) tools/patchmips3.py $@)
endef

$(BUILD_DIR)/libultra/%.s.o: libultra/%.s tools/patchmips3.py
	$(assemble_ido)

$(BUILD_DIR)/src/hasm/ido/%.s.o: src/hasm/ido/%.s tools/patchmips3.py tools/patch_symbols.py $(TRAPS)
	$(assemble_ido)
	@$(if $(filter refractOutputAssembler.s.o,$(@F)),$(route_imports))

$(BUILD_DIR)/%.s.o: %.s
	@mkdir -p $(@D)
	mips-linux-gnu-as $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/%.bin.o: %.bin
	@mkdir -p $(@D)
	mips-linux-gnu-ld -r -b binary -o $@ $<
