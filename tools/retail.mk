# Disc 1, partial retail targets. Shared C sources use initializers from Previews.
PY ?= $(if $(wildcard .venv/bin/python),.venv/bin/python,python3)
CROSS ?= $(if $(shell command -v mipsel-none-elf-as 2>/dev/null),mipsel-none-elf-,mipsel-linux-gnu-)
export FF7D_CROSS := $(CROSS)
export DISC_BIN
RETAIL := $(PY) tools/scripts/retail.py

.PHONY: all extract split discover check verify link clean report
all: verify
extract split:
	@$(RETAIL) $@ $(VERSION)

# Make sure bad or unavailable images are reported before requesting a compiler.
discover check verify: extract tools/str
	@$(RETAIL) $@ $(VERSION)

# Whole modules, from the objects that verify leaves.
link: verify
	@$(PY) tools/scripts/retail_link.py $(VERSION)

report: verify
	@$(RETAIL) report

tools/str: tools/str.c
	cc -O2 -o $@ $<

clean:
	rm -rf build/$(VERSION)
