# Casino Royal — application NumWorks (.nwa)
#   make          compile output/casino.nwa et vérifie les symboles
#   make sim      simulateur PC (fenêtre SDL2) : build/casino-sim
#   make assets   régénère polices et icône (Pillow)
-include local.mk  # réglages propres à la machine (non versionné)
NWLINK ?= $(firstword $(wildcard tools/node_modules/.bin/nwlink) npx --yes nwlink)
EADK ?= tools/node_modules/nwlink/dist/eadk

SRC := $(wildcard src/*.c)
APP := $(filter-out src/libc_min.c,$(SRC))
ARMFLAGS := -std=c99 -Os -Wall -Wextra -mthumb -mcpu=cortex-m4 -mfloat-abi=hard -mfpu=fpv4-sp-d16 \
  -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-exceptions \
  -fsingle-precision-constant -DPLATFORM_DEVICE=1 -I$(EADK) -Isrc

all: check

output/icon.o: output/icon.png
	$(NWLINK) png-icon-o $< $@

output/casino.nwa: $(SRC) src/casino.h src/gfx.h output/icon.o
	arm-none-eabi-gcc $(ARMFLAGS) -Wl,--relocatable -nostartfiles -nostdlib -o $@ $(SRC) output/icon.o -lgcc

check: output/casino.nwa
	@if arm-none-eabi-nm -u output/casino.nwa | grep -v ' eadk_' | grep .; then \
	  echo "ERREUR : symbole non fourni par la calculatrice"; exit 1; fi
	$(NWLINK) nwa-bin output/casino.nwa build/casino.bin
	@arm-none-eabi-size output/casino.nwa
	@ls -l output/casino.nwa

build/casino-sim: $(APP) sim/sim.c src/casino.h src/gfx.h
	@mkdir -p build
	gcc -std=gnu99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -DPLATFORM_DEVICE=1 -I$(EADK) -Isrc \
	  -c src/main.c -Dmain=casino_main -o build/main.o
	gcc -std=gnu99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -DPLATFORM_DEVICE=1 -I$(EADK) -Isrc \
	  -o $@ build/main.o $(filter-out src/main.c,$(APP)) sim/sim.c $$(pkg-config --cflags --libs sdl2)

sim: build/casino-sim

install: output/casino.nwa
	$(NWLINK) install-nwa output/casino.nwa

assets:
	python3 tools/make_assets.py

clean:
	rm -rf build/* output/casino.nwa output/icon.o

.PHONY: all check sim install assets clean
