VERILATOR ?= verilator

SYS_TOP    := lx_sys
SYS_RTL    := rtl/lx_sys.sv
SYS_TB     := sim/tb_lx_sys.cpp
SYS_MDIR   := obj_dir_lx_sys
SYS_BIN    := $(SYS_MDIR)/V$(SYS_TOP)

VFLAGS := --cc --exe --build \
          -Wall \
          -Wno-DECLFILENAME \
          -Wno-WIDTHEXPAND \
          -Wno-WIDTHTRUNC \
          -Wno-UNUSEDSIGNAL \
          -Wno-PINCONNECTEMPTY \
          -Wno-EOFNEWLINE \
          -Wno-UNDRIVEN \
          -Wno-UNOPTFLAT \
          -Wno-BLKANDNBLK \
          -Wno-CASEINCOMPLETE \
          -Wno-CASEOVERLAP \
          -Wno-CASTCONST \
          -Wno-SYNCASYNCNET \
          -Wno-IMPLICIT \
          --x-assign fast --x-initial fast

.PHONY: all sys run-sys clean

all: $(SYS_BIN)

sys: $(SYS_BIN)
$(SYS_BIN): $(SYS_RTL) $(SYS_TB)
	$(VERILATOR) $(VFLAGS) --Mdir $(SYS_MDIR) --top-module $(SYS_TOP) $(SYS_RTL) $(SYS_TB)

run: $(SYS_BIN)
	./$(SYS_BIN)

clean:
	rm -rf $(SYS_MDIR)
