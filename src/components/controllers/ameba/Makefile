VERILATOR ?= verilator

TOP_MODULE := alex_spi
SV_SRC     := rtl/alex_spi.sv
CPP_SRC    := sim/tb_alex_spi.cpp
SIM_BIN    := obj_dir/V$(TOP_MODULE)

DMA_TOP    := lx_dma_1d
DMA_RTL    := rtl/lx_dma_1d.sv
DMA_TB     := sim/tb_lx_dma_1d.cpp
DMA_MDIR   := obj_dir_dma
DMA_BIN    := $(DMA_MDIR)/V$(DMA_TOP)

SYS_TOP    := lx_sys
SYS_RTL    := rtl/lx_sys.sv
SYS_TB     := sim/tb_lx_sys.cpp
SYS_MDIR   := obj_dir_lx_sys
SYS_BIN    := $(SYS_MDIR)/V$(SYS_TOP)

TOP_TOP    := lx_top
TOP_RTL    := rtl/lx_top.sv rtl/lx_sys.sv rtl/lx_dma_1d.sv rtl/alex_spi.sv
TOP_TB     := sim/tb_lx_top.cpp
TOP_MDIR   := obj_dir_top
TOP_BIN    := $(TOP_MDIR)/V$(TOP_TOP)

I2C_TOP    := lx_i2c
I2C_RTL    := rtl/lx_i2c.sv
I2C_TB     := sim/tb_lx_i2c.cpp
I2C_MDIR   := obj_dir_i2c
I2C_BIN    := $(I2C_MDIR)/V$(I2C_TOP)

# --- audio: SAI, MS2, MS2+SAI ---
SAI_TOP    := lx_ms2_sai
SAI_RTL    := rtl/lx_ms2_sai.sv
SAI_TB     := sim/tb_lx_ms2_sai.cpp
SAI_MDIR   := obj_dir_sai
SAI_BIN    := $(SAI_MDIR)/V$(SAI_TOP)

MS2_TOP    := lx_ms2
MS2_RTL    := rtl/lx_ms2.sv
MS2_TB     := sim/tb_lx_ms2.cpp
MS2_MDIR   := obj_dir_ms2
MS2_BIN    := $(MS2_MDIR)/V$(MS2_TOP)

TOPA_TOP   := lx_ms2_top
TOPA_RTL   := rtl/lx_ms2.sv rtl/lx_ms2_sai.sv rtl/lx_ms2_top.sv
TOPA_TB    := sim/tb_lx_ms2_top.cpp
TOPA_MDIR  := obj_dir_topa
TOPA_BIN   := $(TOPA_MDIR)/V$(TOPA_TOP)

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

.PHONY: all run dma run-dma sys run-sys top run-top clean i2c run-i2c \
        sai run-sai ms2 run-ms2 topa run-topa

all: $(SIM_BIN) $(DMA_BIN) $(SYS_BIN) $(TOP_BIN) $(I2C_BIN) $(SAI_BIN) $(MS2_BIN) $(TOPA_BIN)

$(SIM_BIN): $(SV_SRC) $(CPP_SRC)
	$(VERILATOR) $(VFLAGS) --top-module $(TOP_MODULE) $(SV_SRC) $(CPP_SRC)

run-spi: $(SIM_BIN)
	./$(SIM_BIN)

dma: $(DMA_BIN)
$(DMA_BIN): $(DMA_RTL) $(DMA_TB)
	$(VERILATOR) $(VFLAGS) --Mdir $(DMA_MDIR) --top-module $(DMA_TOP) $(DMA_RTL) $(DMA_TB)
run-dma: $(DMA_BIN)
	./$(DMA_BIN)

sys: $(SYS_BIN)
$(SYS_BIN): $(SYS_RTL) $(SYS_TB)
	$(VERILATOR) $(VFLAGS) --Mdir $(SYS_MDIR) --top-module $(SYS_TOP) $(SYS_RTL) $(SYS_TB)
run-sys: $(SYS_BIN)
	./$(SYS_BIN)

top: $(TOP_BIN)
$(TOP_BIN): $(TOP_RTL) $(TOP_TB)
	$(VERILATOR) $(VFLAGS) --Mdir $(TOP_MDIR) --top-module $(TOP_TOP) $(TOP_RTL) $(TOP_TB)
run-top: $(TOP_BIN)
	./$(TOP_BIN)

i2c: $(I2C_BIN)
$(I2C_BIN): $(I2C_RTL) $(I2C_TB)
	$(VERILATOR) $(VFLAGS) --Mdir $(I2C_MDIR) --top-module $(I2C_TOP) \
	    -GI2C_KHZ=1000000 \
	    $(I2C_RTL) $(I2C_TB)
run-i2c: $(I2C_BIN)
	./$(I2C_BIN)

# --- audio ---
sai: $(SAI_BIN)
$(SAI_BIN): $(SAI_RTL) $(SAI_TB) sim/tb_audio_common.h
	$(VERILATOR) $(VFLAGS) --Mdir $(SAI_MDIR) --top-module $(SAI_TOP) $(SAI_RTL) $(SAI_TB)
run-sai: $(SAI_BIN)
	./$(SAI_BIN)

ms2: $(MS2_BIN)
$(MS2_BIN): $(MS2_RTL) $(MS2_TB) sim/tb_audio_common.h
	$(VERILATOR) $(VFLAGS) --Mdir $(MS2_MDIR) --top-module $(MS2_TOP) $(MS2_RTL) $(MS2_TB)
run-ms2: $(MS2_BIN)
	./$(MS2_BIN) -v

ms2-top: $(TOPA_BIN)
$(TOPA_BIN): $(TOPA_RTL) $(TOPA_TB) sim/tb_audio_common.h
	$(VERILATOR) $(VFLAGS) --Mdir $(TOPA_MDIR) --top-module $(TOPA_TOP) -GLOOPBACK=0 $(TOPA_RTL) $(TOPA_TB)
run-ms2-top: $(TOPA_BIN)
	./$(TOPA_BIN)

clean:
	rm -rf obj_dir $(DMA_MDIR) $(SYS_MDIR) $(TOP_MDIR) $(I2C_MDIR) \
	       $(SAI_MDIR) $(MS2_MDIR) $(TOPA_MDIR)