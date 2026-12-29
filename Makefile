# final-fantasy-vii-decomp - matching decompilation of the Final Fantasy VII (USA)
# PlayStation demo discs.
#
#   VERSION=SAMPLER   Interactive Sampler CD             FF7/PSX.EXE
#   VERSION=PREVIEWS  Square Soft on PlayStation Previews FF7.EXE

VERSION    ?= SAMPLER
RETAIL_VERSIONS := USA JP JP_INT PAL PAL_FR PAL_DE PAL_ES PAL_ES_REV1
ifneq ($(filter $(RETAIL_VERSIONS),$(VERSION)),)
include tools/retail.mk
else
BASENAME   := main
export FF7D_VERSION := $(VERSION)

ifeq ($(VERSION),SAMPLER)
DISC_NAME  := Final Fantasy VII (USA) (Interactive Sampler CD)
DISC_EXE   := FF7/PSX.EXE
TARGET_SHA := 56563720fae41d9c87ffa35e13a0ab7820f558c3
else ifeq ($(VERSION),PREVIEWS)
DISC_NAME  := Final Fantasy VII (USA) (Square Soft on PlayStation Previews)
DISC_EXE   := FF7.EXE
TARGET_SHA := a56584cc5580d18c2f4d4a45852b50406ef64c51
else
$(error unknown VERSION '$(VERSION)', use SAMPLER or PREVIEWS)
endif
VERSIONS   := SAMPLER PREVIEWS

ROOT       := $(abspath .)
PY         ?= $(if $(wildcard $(ROOT)/.venv/bin/python),$(ROOT)/.venv/bin/python,python3)
SPLAT_CFG  := configs/$(VERSION)/$(BASENAME).yaml

BUILD      := build/$(VERSION)
ASM_DIR    := asm/$(VERSION)/$(BASENAME)
SRC_DIR    := src/$(VERSION)/$(BASENAME)
LD_SCRIPT  := linkers/$(VERSION)/$(BASENAME).ld
TARGET_BIN := assets/$(VERSION)/$(BASENAME).exe
DISC_BIN   := disc/$(DISC_NAME)/$(DISC_NAME).bin
DISC_DATA  := disc/extracted/$(VERSION)

# Bare-metal binutils (tools/scripts/setup_linker.sh) when present, otherwise
# the Homebrew/Debian Linux-target cross binutils.
CROSS      ?= $(if $(shell command -v mipsel-none-elf-as 2>/dev/null),mipsel-none-elf-,mipsel-linux-gnu-)
AS         := $(CROSS)as
LD         := $(if $(wildcard tools/binutils-2.45/bin/mipsel-none-elf-ld),tools/binutils-2.45/bin/mipsel-none-elf-ld,$(CROSS)ld)
NM         := $(CROSS)nm
OBJCOPY    := $(CROSS)objcopy
OBJDUMP    := $(CROSS)objdump
export FF7D_CROSS := $(CROSS)

ASFLAGS    := -EL -G0 -march=r3000 -mtune=r3000 -32 -no-pad-sections -Iinclude
CC_WRAPPER := tools/scripts/cc.sh
CC_DEPS := $(CC_WRAPPER) tools/scripts/maspsx_gp.py tools/str

ELF        := $(BUILD)/$(BASENAME).elf
OUT_BIN    := $(BUILD)/$(BASENAME).exe

ASM_SRCS = $(shell find $(ASM_DIR) -name '*.s' -not -path '*/matchings/*' -not -path '*/nonmatchings/*' 2>/dev/null)
C_SRCS   = $(shell find $(SRC_DIR) -name '*.c' 2>/dev/null)
ASM_OBJS = $(ASM_SRCS:%.s=$(BUILD)/%.s.o)
C_OBJS   = $(C_SRCS:%=$(BUILD)/%.o)
# The C files of Sony's library are the ones of the releases. splat names them in the linker script.
SDK_OBJS = $(shell grep -o '$(BUILD)/src/retail/[^ ()]*\.c\.o' $(LD_SCRIPT) 2>/dev/null | sort -u)
S_OBJS   = $(patsubst %,$(BUILD)/%.o,$(shell find $(SRC_DIR) -name '*.s' 2>/dev/null))
OBJS     = $(ASM_OBJS) $(C_OBJS) $(S_OBJS) $(SDK_OBJS)

C_DEPS = $(C_OBJS:.o=.o.d) $(SDK_OBJS:.o=.o.d)
-include $(C_DEPS)

UNDEFINED_SYMS   := linkers/$(VERSION)/undefined_syms_auto.$(BASENAME).txt
UNDEFINED_FUNCS  := linkers/$(VERSION)/undefined_funcs_auto.$(BASENAME).txt
UNDEFINED_MANUAL := configs/$(VERSION)/undefined_syms_manual.txt
# Symbols marked absolute:True (functions in overlays called from main) are
# outside every splat segment, so splat leaves them out of its auto files.
ABSOLUTE_SYMS    := linkers/$(VERSION)/absolute_syms.txt
SYM_FILES        := $(wildcard configs/$(VERSION)/sym.*.txt)
# The split extracts these, so it runs again when one of them has another name.
ASSET_LIST       := configs/$(VERSION)/assets.txt

.DELETE_ON_ERROR:

.PHONY: all setup extract split split-if-needed build check verify verify-all \
        check-file clean distclean diff

all: verify

# One-time local toolchain: stock old-gcc cc1 2.7.2 and 2.6.3, maspsx
# and the string preprocessor (tools/str).
setup:
	python3 -m venv .venv
	.venv/bin/pip install -r requirements.txt
	tools/scripts/setup_stock_cc1.sh
	tools/scripts/setup_cc1_263.sh
	tools/scripts/setup_maspsx.sh
	$(MAKE) --no-print-directory tools/str

tools/str: tools/str.c
	cc -O2 -o $@ $<

# Disc image -> disc/extracted/<VERSION> -> retail target executable.
extract: $(TARGET_BIN)
$(TARGET_BIN):
	@test -f "$(DISC_BIN)" || { echo "missing disc image: $(DISC_BIN)"; exit 1; }
	$(PY) -I tools/scripts/extract_iso.py "$(DISC_BIN)" $(DISC_DATA) > disc/$(VERSION).listing.txt
	$(PY) tools/scripts/gen_lba.py $(VERSION)   # include/$(VERSION)/lba.inc (committed)
	@mkdir -p $(dir $@)
	cp "$(DISC_DATA)/$(DISC_EXE)" $@
	@echo "$(TARGET_SHA)  $@" | shasum -c -

split: $(TARGET_BIN)
	rm -rf $(ASM_DIR) $(LD_SCRIPT) $(UNDEFINED_SYMS) $(UNDEFINED_FUNCS)
	@$(PY) -m splat split $(SPLAT_CFG)
	@find $(ASM_DIR) -name '*.data.s' -o -name '*.rodata.s' | xargs $(PY) tools/scripts/collapse_zero_data.py
	@$(PY) tools/scripts/extract_assets.py $(VERSION) main

split-if-needed:
	@if [ ! -f "$(LD_SCRIPT)" ] || [ ! -d "$(SRC_DIR)" ] || [ "$(SPLAT_CFG)" -nt "$(LD_SCRIPT)" ] || \
	    [ "configs/$(VERSION)/sym.main.txt" -nt "$(LD_SCRIPT)" ] || \
	    [ "$(ASSET_LIST)" -nt "$(LD_SCRIPT)" ]; then \
	    $(MAKE) --no-print-directory split; \
	fi

build: split-if-needed
	@$(MAKE) --no-print-directory $(OUT_BIN)

$(BUILD)/asm/%.s.o: asm/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -I$(ASM_DIR) -o $@ $<

# Modules written in assembly.
$(BUILD)/src/%.s.o: src/%.s include/macro.inc
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# C: PSX GCC cc1 -> maspsx -> GNU as (tools/scripts/cc.sh).
$(BUILD)/src/%.c.o: src/%.c $(CC_DEPS)
	@mkdir -p $(dir $@)
	$(CC_WRAPPER) $< $@

$(ABSOLUTE_SYMS): $(SYM_FILES)
	@mkdir -p $(dir $@)
	@cat $(SYM_FILES) | grep 'absolute:True' | sed 's|//.*||' > $@ || true

# Addresses for the symbols only hand-written C names (PROVIDE, see the script).
MAIN_MANUAL_SYMS := linkers/$(VERSION)/manual_syms.main.txt

$(ELF): $(OBJS) $(LD_SCRIPT) $(UNDEFINED_MANUAL) $(ABSOLUTE_SYMS)
	@$(PY) tools/scripts/gen_manual_syms.py $(VERSION) main $(MAIN_MANUAL_SYMS)
	$(LD) -EL -T $(LD_SCRIPT) -T $(UNDEFINED_MANUAL) -T $(ABSOLUTE_SYMS) \
	      -T $(UNDEFINED_SYMS) -T $(UNDEFINED_FUNCS) -T $(MAIN_MANUAL_SYMS) \
	      -Map $(BUILD)/$(BASENAME).map --no-check-sections -o $@

$(OUT_BIN): $(ELF)
	$(OBJCOPY) -O binary --gap-fill 0 --pad-to $$(($$(wc -c < $(TARGET_BIN)))) $< $@

check: build
	@echo "$(TARGET_SHA)  $(OUT_BIN)" | shasum -c -

# One C file against the demo, function by function (add D=-d for instructions).
check-file:
	@test -n "$(FILE)" || { echo "usage: make check-file FILE=src/... [D=-d]"; exit 1; }
	@$(PY) tools/scripts/check_functions.py $(FILE) $(D)

# Main executable and every configured overlay of VERSION.
verify: check
	@$(MAKE) --no-print-directory overlay-check-all

# Every demo executable.
verify-all:
	@for v in $(VERSIONS); do $(MAKE) --no-print-directory VERSION=$$v verify || exit 1; done

diff:
	@test -n "$(FUNC)" || { echo "usage: make diff FUNC=<name> [VERSION=...]"; exit 1; }
	@VERSION=$(VERSION) .venv/bin/asm-differ -mw --no-pager $(FUNC)

# ---------------------------------------------------------------------------
# Overlays (configs/$(VERSION)/overlays.txt). Each is split and linked on its
# own; references into main resolve through main's symbol files and splat's
# auto files. The check compares the decompressed image the game loads.
OVERLAY        ?= field
OVERLAY_DIR    := configs/$(VERSION)/overlays
OVERLAY_NAMES   = $(basename $(notdir $(wildcard $(OVERLAY_DIR)/*.yaml)))
OVERLAY_CFG    := $(OVERLAY_DIR)/$(OVERLAY).yaml
OVERLAY_ORIG   := original/$(VERSION)/overlays/$(OVERLAY).bin
OVERLAY_ASM    := asm/$(VERSION)/overlays/$(OVERLAY)
OVERLAY_SRC     = $(shell sed -n 's/^  src_path: //p' $(OVERLAY_CFG))
OVERLAY_LD     := linkers/$(VERSION)/overlays/$(OVERLAY).ld
OVERLAY_UNDEF   = linkers/$(VERSION)/overlays/undefined_syms_auto.$(OVERLAY).txt \
                  linkers/$(VERSION)/overlays/undefined_funcs_auto.$(OVERLAY).txt
OVERLAY_BUILD  := $(BUILD)/overlays/$(OVERLAY)
OVERLAY_OUT    := $(OVERLAY_BUILD)/$(OVERLAY).bin
OVERLAY_OBJS    = $(shell grep -o '$(BUILD)/[^ ()]*\.o' $(OVERLAY_LD) 2>/dev/null | sort -u)
-include $(patsubst %.c.o,%.c.o.d,$(filter %.c.o,$(OVERLAY_OBJS)))
OVERLAY_SYMS   := $(wildcard $(OVERLAY_DIR)/sym.$(OVERLAY).*txt) $(SYM_FILES)
OVERLAY_JOBS   ?= 8
OVERLAY_MANUAL_SYMS := linkers/$(VERSION)/overlays/manual_syms.$(OVERLAY).txt
OVERLAY_ABS    := linkers/$(VERSION)/overlays/absolute_syms.$(OVERLAY).txt

.PHONY: overlay-configs overlay-split overlay-split-if-needed overlay-build overlay-link \
        overlay-check overlay-check-all overlay-clean

# Decompress every overlay into original/ and write missing splat configs.
overlay-configs:
	$(PY) tools/scripts/gen_overlay_configs.py $(VERSION)

$(OVERLAY_ORIG):
	$(PY) tools/scripts/gen_overlay_configs.py $(VERSION) --only $(OVERLAY)

overlay-split: $(OVERLAY_ORIG)
	@test -f $(OVERLAY_CFG) || { echo "missing overlay config: $(OVERLAY_CFG)"; exit 1; }
	@rm -rf $(OVERLAY_ASM) $(OVERLAY_LD) $(OVERLAY_UNDEF)
	@mkdir -p $(OVERLAY_BUILD)
	@# Main's symbols are outside the overlay's segments; splat says so at length.
	@$(PY) -m splat split $(OVERLAY_CFG) > $(OVERLAY_BUILD)/splat.log 2>&1 || \
	    { cat $(OVERLAY_BUILD)/splat.log; exit 1; }
	@find $(OVERLAY_ASM) -name '*.data.s' -o -name '*.rodata.s' | xargs $(PY) tools/scripts/collapse_zero_data.py
	@$(PY) tools/scripts/extract_assets.py $(VERSION) $(OVERLAY)

overlay-split-if-needed:
	@if [ ! -f "$(OVERLAY_LD)" ] || [ ! -d "$(OVERLAY_SRC)" ] || [ "$(OVERLAY_CFG)" -nt "$(OVERLAY_LD)" ] || \
	    [ -n "$$(find $(OVERLAY_SYMS) $(ASSET_LIST) -newer $(OVERLAY_LD) 2>/dev/null)" ]; then \
	    $(MAKE) --no-print-directory overlay-split; \
	fi

overlay-build: overlay-split-if-needed
	@$(MAKE) --no-print-directory overlay-link

overlay-link: $(OVERLAY_OUT)

$(OVERLAY_ABS): $(OVERLAY_SYMS)
	@mkdir -p $(dir $@)
	@cat $(wildcard $(OVERLAY_DIR)/sym.$(OVERLAY).*txt) /dev/null | grep 'absolute:True' | sed 's|//.*||' > $@ || true


$(OVERLAY_OUT): $(OVERLAY_OBJS) $(OVERLAY_LD) $(UNDEFINED_MANUAL) $(ABSOLUTE_SYMS) $(OVERLAY_ABS)
	@mkdir -p $(dir $@)
	@$(PY) tools/scripts/gen_manual_syms.py $(VERSION) $(OVERLAY) $(OVERLAY_MANUAL_SYMS)
	$(LD) -EL -T $(OVERLAY_LD) $(foreach f,$(OVERLAY_UNDEF),-T $(f)) \
	      -T $(UNDEFINED_MANUAL) -T $(ABSOLUTE_SYMS) -T $(OVERLAY_ABS) \
	      -T $(OVERLAY_MANUAL_SYMS) \
	      -Map $(OVERLAY_BUILD)/$(OVERLAY).map --no-check-sections -o $(OVERLAY_BUILD)/$(OVERLAY).elf
	$(OBJCOPY) -O binary --gap-fill 0 $(OVERLAY_BUILD)/$(OVERLAY).elf $@
	@# The image on the disc holds the overlay's cleared .bss too.
	@$(PY) tools/scripts/fit_image.py $@ $(OVERLAY_ORIG) configs/$(VERSION)/overlays/padding.$(OVERLAY).txt

overlay-check: overlay-build
	@EXPECTED=$$(shasum $(OVERLAY_ORIG) | cut -d' ' -f1); \
	ACTUAL=$$(shasum $(OVERLAY_OUT) | cut -d' ' -f1); \
	if [ "$$EXPECTED" = "$$ACTUAL" ]; then echo "$(VERSION) $(OVERLAY): OK"; \
	else echo "$(VERSION) $(OVERLAY): SHA mismatch (expected $$EXPECTED, got $$ACTUAL)"; exit 1; fi

# Every configured overlay, OVERLAY_JOBS at a time; failures print their log.
overlay-check-all:
	@tools/scripts/overlay_check_all.sh $(VERSION) $(OVERLAY_JOBS) $(OVERLAY_NAMES)

overlay-clean:
	rm -rf asm/$(VERSION)/overlays linkers/$(VERSION)/overlays $(BUILD)/overlays

clean:
	rm -rf $(BUILD)

distclean: clean
	rm -rf $(ASM_DIR) $(LD_SCRIPT) $(UNDEFINED_SYMS) $(UNDEFINED_FUNCS)

endif
# Separate targets allow "make -j4 verify-retail" to build independent versions.
.PHONY: verify-retail $(addprefix verify-retail-,$(RETAIL_VERSIONS))
verify-retail: $(addprefix verify-retail-,$(RETAIL_VERSIONS))
	@$(PY) tools/scripts/retail.py report

$(addprefix verify-retail-,$(RETAIL_VERSIONS)): verify-retail-%:
	@$(MAKE) --no-print-directory VERSION=$* DISC_BIN= verify

# Run the complete gameplay suite on the linked images. Individual
# test scripts also work on subsets and skip unavailable profiles.
.PHONY: test-mechanics
test-mechanics:
	@for demo in SAMPLER PREVIEWS; do \
		test -f build/$$demo/main.exe || { echo "Missing $$demo. Run make verify-all first."; exit 1; }; \
	done
	@for release in $(RETAIL_VERSIONS); do \
		test -f build/$$release/link/main/module.bin || { echo "Run make VERSION=$$release link first."; exit 1; }; \
	done
	@PYTHONPATH=tools/scripts $(PY) -m unittest -v test_mechanics test_battle_rules test_equipment test_turns \
		test_systems test_minigames test_hidden_inputs test_sampler_damage

# Additional programs from the two later discs. The ten full builds remain independent.
.PHONY: verify-extra test-guide test-snova guide-report stage-report compare-discs
verify-extra: tools/str
	@$(PY) tools/scripts/extra_discs.py $(PROFILES)

test-guide: tools/str
	@$(PY) tools/scripts/test_guide.py -v

test-snova: tools/str
	@$(PY) tools/scripts/test_snova.py -v

guide-report:
	@$(PY) tools/scripts/guide_report.py

stage-report:
	@$(PY) tools/scripts/stage_report.py

compare-discs:
	@$(PY) tools/scripts/disc_compare.py $(PROFILES)

# docs/coverage.md, from the results of verify-all and verify-retail.
.PHONY: coverage
coverage:
	@$(PY) tools/scripts/coverage.py

# Style of the sources, for all versions together: docs/STYLE.md.
.PHONY: format format-check lint
# One file with FILE=src/...
format:
	@$(PY) tools/scripts/format.py $(FILE)

format-check:
	@$(PY) tools/scripts/format.py --check $(FILE)

lint:
	@$(PY) tools/scripts/lint.py
	@$(PY) tools/scripts/check_debt.py
	@$(PY) tools/scripts/check_unused.py
	@$(PY) tools/scripts/check_docs.py
	@$(PY) tools/scripts/hasm.py
	@$(PY) tools/scripts/test_hasm.py
	@$(PY) tools/scripts/check_declarations.py -v PREVIEWS -v SAMPLER -v USA

-include local.mk

# MIPS record offsets and effect IDs. Only these checks need clang.
.PHONY: check-layouts
check-layouts:
	@$(PY) tools/scripts/check_layouts.py
	@$(PY) tools/scripts/test_layouts.py

.PHONY: source-index
source-index:
	@$(PY) tools/scripts/source_index.py --html
