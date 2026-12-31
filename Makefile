MCU     := atmega164p

CXX     ?= g++

# the Homebrew simavr leaves out libelf, which only the unused ELF reader needs
ifeq ($(shell uname),Darwin)
STRIP_UNUSED := -Wl,-dead_strip
endif

SIM_CFLAGS ?= $(shell pkg-config --cflags simavr 2>/dev/null || echo -I/usr/include/simavr)
SIM_LIBS   ?= $(shell pkg-config --libs-only-L simavr 2>/dev/null) -lsimavr $(STRIP_UNUSED)

.PHONY: all test flash clean

all: build/firmware.hex

build:
	mkdir -p build

build/firmware.elf: src/main.c | build
	avr-gcc -mmcu=$(MCU) -std=gnu99 -Os -Wall -Wextra -Werror -o $@ $<
	avr-size $@

build/firmware.hex: build/firmware.elf
	avr-objcopy -O ihex -R .eeprom $< $@

build/test_board: tests/test_board.cpp $(wildcard tests/*.hpp) | build
	$(CXX) -std=c++17 -O2 -Wall -Wextra -o $@ tests/test_board.cpp $(SIM_CFLAGS) $(SIM_LIBS)

test: build/test_board build/firmware.hex
	./build/test_board build/firmware.hex

# no default programmer: a wrong guess fails with a message that does not help
flash: build/firmware.hex
	@test -n "$(PROG)" || { echo "say which programmer you have, such as: make flash PROG=usbasp"; exit 2; }
	avrdude -c $(PROG) -p m164p $(if $(PORT),-P $(PORT)) -U flash:w:$<:i

clean:
	rm -rf build
