# Builds every demos/src/*.8o into demos/build/*.ch8 with the Octo assembler.
#
#   make            build all ROMs (fetches Octo on first run, needs git and node)
#   make run DEMO=selftest IPF=30   build, then run one ROM in the emulator
#   make check DEMO=selftest        run a ROM headless and print its screen
#   make clean      remove built ROMs (keeps the Octo checkout)

OCTO_REPO := https://github.com/JohnEarnest/Octo.git
OCTO_REV  := 76f816c8e36891478e1caf5209d85a95d16a38dc
OCTO_DIR  := .octo
OCTO      := node $(OCTO_DIR)/octo

SRCS := $(wildcard src/*.8o)
ROMS := $(patsubst src/%.8o,build/%.ch8,$(SRCS))

DEMO   ?= selftest
IPF    ?= 12
FRAMES ?= 120

all: $(ROMS)

$(OCTO_DIR)/octo:
	git clone --quiet $(OCTO_REPO) $(OCTO_DIR)
	git -C $(OCTO_DIR) checkout --quiet $(OCTO_REV)

build/%.ch8: src/%.8o | $(OCTO_DIR)/octo
	@mkdir -p build
	$(OCTO) $< $@

build/headless: tools/headless.cpp ../chip8.cpp ../chip8.h
	@mkdir -p build
	$(CXX) -std=c++20 -O2 -Wall -Wextra tools/headless.cpp ../chip8.cpp -o $@

run: build/$(DEMO).ch8
	$(MAKE) -C ..
	../chip8 build/$(DEMO).ch8 --ipf $(IPF)

check: build/$(DEMO).ch8 build/headless
	build/headless build/$(DEMO).ch8 --ipf $(IPF) --frames $(FRAMES)

clean:
	rm -rf build

.PHONY: all run check clean
