// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design internal header
// See Vlx_sys.h for the primary calling header

#ifndef VERILATED_VLX_SYS___024ROOT_H_
#define VERILATED_VLX_SYS___024ROOT_H_  // guard

#include "verilated.h"


class Vlx_sys__Syms;

class alignas(VL_CACHE_LINE_BYTES) Vlx_sys___024root final : public VerilatedModule {
  public:

    // DESIGN SPECIFIC STATE
    VL_IN8(clk,0,0);
    VL_IN8(rst,0,0);
    VL_IN8(cs_i,0,0);
    VL_IN8(we_i,0,0);
    VL_IN8(adr_i,7,0);
    VL_IN8(dat_i,7,0);
    VL_OUT8(dat_o,7,0);
    VL_OUT8(ack_o,0,0);
    VL_IN8(sup_i,0,0);
    VL_IN8(int_ack_i,0,0);
    VL_OUT8(int_o,0,0);
    VL_OUT8(vector_o,7,0);
    VL_OUT8(int_block_o,0,0);
    VL_OUT8(nmi_block_o,0,0);
    CData/*0:0*/ lx_sys__DOT__tmr_sel;
    CData/*0:0*/ lx_sys__DOT__bus_taken;
    CData/*0:0*/ lx_sys__DOT__ack_q;
    CData/*0:0*/ lx_sys__DOT__wr;
    CData/*0:0*/ lx_sys__DOT__rd;
    CData/*5:0*/ lx_sys__DOT__us_pre;
    CData/*7:0*/ lx_sys__DOT__cmp_buf_lo;
    CData/*0:0*/ lx_sys__DOT__window;
    CData/*5:0*/ lx_sys__DOT__win_timer;
    CData/*0:0*/ lx_sys__DOT__armed;
    CData/*0:0*/ lx_sys__DOT__enable;
    CData/*0:0*/ lx_sys__DOT__fired;
    CData/*0:0*/ lx_sys__DOT__due;
    CData/*0:0*/ lx_sys__DOT__due_q;
    CData/*0:0*/ lx_sys__DOT__t_irq;
    CData/*0:0*/ lx_sys__DOT__tmr_wr;
    CData/*0:0*/ lx_sys__DOT__us_tick;
    CData/*7:0*/ lx_sys__DOT__vector;
    CData/*0:0*/ lx_sys__DOT__arb_valid;
    CData/*3:0*/ lx_sys__DOT__arb_channel;
    CData/*0:0*/ lx_sys__DOT__best_valid_q;
    CData/*3:0*/ lx_sys__DOT__best_ch_q;
    CData/*0:0*/ lx_sys__DOT__claim_valid;
    CData/*0:0*/ lx_sys__DOT__pic_command_wr;
    CData/*0:0*/ lx_sys__DOT__claim_rd;
    CData/*7:0*/ lx_sys__DOT__claim_q;
    CData/*0:0*/ lx_sys__DOT____VdfgTmp_h5ec79cb1__0;
    CData/*0:0*/ lx_sys__DOT____VdfgTmp_h2cb3969c__0;
    CData/*0:0*/ __VstlFirstIteration;
    CData/*0:0*/ __VicoFirstIteration;
    CData/*0:0*/ __Vtrigprevexpr___TOP__clk__0;
    CData/*0:0*/ __VactContinue;
    VL_IN16(irq_i,15,0);
    SData/*15:0*/ lx_sys__DOT__rt;
    SData/*15:0*/ lx_sys__DOT__compare;
    SData/*15:0*/ lx_sys__DOT__rt_snap_sup;
    SData/*15:0*/ lx_sys__DOT__rt_snap_usr;
    SData/*14:0*/ lx_sys__DOT__irq_meta;
    SData/*14:0*/ lx_sys__DOT__irq_sync;
    SData/*15:0*/ lx_sys__DOT__irq_prev;
    SData/*15:0*/ lx_sys__DOT__irq_lines;
    SData/*15:0*/ lx_sys__DOT__pending;
    SData/*15:0*/ lx_sys__DOT__repeat_f;
    SData/*15:0*/ lx_sys__DOT__in_service;
    SData/*15:0*/ lx_sys__DOT__enabled;
    SData/*15:0*/ lx_sys__DOT__edge_new;
    SData/*15:0*/ lx_sys__DOT__eligible;
    IData/*31:0*/ __VactIterCount;
    VlUnpacked<CData/*2:0*/, 16> lx_sys__DOT__chan_prio;
    VlTriggerVec<1> __VstlTriggered;
    VlTriggerVec<1> __VicoTriggered;
    VlTriggerVec<1> __VactTriggered;
    VlTriggerVec<1> __VnbaTriggered;

    // INTERNAL VARIABLES
    Vlx_sys__Syms* const vlSymsp;

    // CONSTRUCTORS
    Vlx_sys___024root(Vlx_sys__Syms* symsp, const char* v__name);
    ~Vlx_sys___024root();
    VL_UNCOPYABLE(Vlx_sys___024root);

    // INTERNAL METHODS
    void __Vconfigure(bool first);
};


#endif  // guard
