# a2pico-dataport: tests and the 6502 programs (the firmware builds with CMake, see README.md)
SLOT ?= 5
all: tools/dpplay2.bin tools/dpup.bin tools/dpplayd.bin tools/dpplaymv.bin
tools/dpplay2.bin: tools/dpplay2.s tools/dpplay.cfg
	cl65 -t none -C tools/dpplay.cfg -D SLOT=$(SLOT) -o $@ $<
tools/dpup.bin: tools/dpup.s tools/dpup.cfg
	cl65 -t none -C tools/dpup.cfg -D SLOT=$(SLOT) -o $@ $<
tools/dpplayd.bin: tools/dpplayd.s tools/mv.cfg
	cl65 -t none -C tools/mv.cfg -D SLOT=$(SLOT) -o $@ $<
tools/dpplaymv.bin: tools/dpplaymv.s tools/mv.cfg
	cl65 -t none -C tools/mv.cfg -D SLOT=$(SLOT) -o $@ $<
test:
	python3 tests/test_a2pc.py
	python3 tests/test_a2pd.py
clean:
	rm -f tools/*.bin tools/*.o
.PHONY: all test clean
