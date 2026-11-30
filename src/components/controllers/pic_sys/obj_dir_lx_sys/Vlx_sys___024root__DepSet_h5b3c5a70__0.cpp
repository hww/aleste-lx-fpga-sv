// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vlx_sys.h for the primary calling header

#include "Vlx_sys__pch.h"
#include "Vlx_sys___024root.h"

VL_INLINE_OPT void Vlx_sys___024root___ico_sequent__TOP__0(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___ico_sequent__TOP__0\n"); );
    // Body
    vlSelf->lx_sys__DOT__rd = ((IData)(vlSelf->cs_i) 
                               & ((~ (IData)(vlSelf->we_i)) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->lx_sys__DOT__wr = ((IData)(vlSelf->cs_i) 
                               & ((IData)(vlSelf->we_i) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->lx_sys__DOT__tmr_sel = ((0xf4U == (IData)(vlSelf->adr_i)) 
                                    | ((0xf5U == (IData)(vlSelf->adr_i)) 
                                       | (0xf6U == (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT__claim_rd = ((IData)(vlSelf->lx_sys__DOT__rd) 
                                     & (IData)((1U 
                                                == (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0 = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                                   & (0U 
                                                      == 
                                                      (0xe0U 
                                                       & (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT__tmr_wr = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                   & ((IData)(vlSelf->lx_sys__DOT__tmr_sel) 
                                      & (IData)(vlSelf->sup_i)));
    vlSelf->dat_o = 0xffU;
    if ((0U == (7U & ((IData)(vlSelf->adr_i) >> 5U)))) {
        if ((1U & (~ ((IData)(vlSelf->adr_i) >> 4U)))) {
            if ((8U & (IData)(vlSelf->adr_i))) {
                if ((4U & (IData)(vlSelf->adr_i))) {
                    if ((1U & (~ ((IData)(vlSelf->adr_i) 
                                  >> 1U)))) {
                        if ((1U & (~ (IData)(vlSelf->adr_i)))) {
                            vlSelf->dat_o = (0xffU 
                                             & ((IData)(vlSelf->lx_sys__DOT__eligible) 
                                                >> 8U));
                        }
                    }
                } else {
                    vlSelf->dat_o = (0xffU & ((2U & (IData)(vlSelf->adr_i))
                                               ? ((1U 
                                                   & (IData)(vlSelf->adr_i))
                                                   ? (IData)(vlSelf->lx_sys__DOT__eligible)
                                                   : 
                                                  ((IData)(vlSelf->lx_sys__DOT__enabled) 
                                                   >> 8U))
                                               : ((1U 
                                                   & (IData)(vlSelf->adr_i))
                                                   ? (IData)(vlSelf->lx_sys__DOT__enabled)
                                                   : 
                                                  ((IData)(vlSelf->lx_sys__DOT__in_service) 
                                                   >> 8U))));
                }
            } else if ((4U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = (0xffU & ((2U & (IData)(vlSelf->adr_i))
                                           ? ((1U & (IData)(vlSelf->adr_i))
                                               ? (IData)(vlSelf->lx_sys__DOT__in_service)
                                               : ((IData)(vlSelf->lx_sys__DOT__repeat_f) 
                                                  >> 8U))
                                           : ((1U & (IData)(vlSelf->adr_i))
                                               ? (IData)(vlSelf->lx_sys__DOT__repeat_f)
                                               : ((IData)(vlSelf->lx_sys__DOT__pending) 
                                                  >> 8U))));
            } else if ((2U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = (0xffU & ((1U & (IData)(vlSelf->adr_i))
                                           ? (IData)(vlSelf->lx_sys__DOT__pending)
                                           : (IData)(vlSelf->lx_sys__DOT__vector)));
            } else if ((1U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = vlSelf->lx_sys__DOT__claim_q;
            }
        }
    } else if (vlSelf->lx_sys__DOT__tmr_sel) {
        if ((0xf4U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (0xffU & ((IData)(vlSelf->sup_i)
                                       ? (IData)(vlSelf->lx_sys__DOT__rt_snap_sup)
                                       : (IData)(vlSelf->lx_sys__DOT__rt_snap_usr)));
        } else if ((0xf5U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (0xffU & ((IData)(vlSelf->sup_i)
                                       ? ((IData)(vlSelf->lx_sys__DOT__rt_snap_sup) 
                                          >> 8U) : 
                                      ((IData)(vlSelf->lx_sys__DOT__rt_snap_usr) 
                                       >> 8U)));
        } else if ((0xf6U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (((IData)(vlSelf->lx_sys__DOT__fired) 
                              << 4U) | (((IData)(vlSelf->lx_sys__DOT__due) 
                                         << 3U) | (
                                                   ((IData)(vlSelf->lx_sys__DOT__window) 
                                                    << 2U) 
                                                   | (((IData)(vlSelf->lx_sys__DOT__armed) 
                                                       << 1U) 
                                                      | (IData)(vlSelf->lx_sys__DOT__enable)))));
        }
    }
    vlSelf->lx_sys__DOT__pic_command_wr = ((IData)(vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0) 
                                           & ((0U == 
                                               (0x1fU 
                                                & (IData)(vlSelf->adr_i))) 
                                              & (IData)(vlSelf->sup_i)));
}

void Vlx_sys___024root___eval_ico(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_ico\n"); );
    // Body
    if ((1ULL & vlSelf->__VicoTriggered.word(0U))) {
        Vlx_sys___024root___ico_sequent__TOP__0(vlSelf);
    }
}

void Vlx_sys___024root___eval_triggers__ico(Vlx_sys___024root* vlSelf);

bool Vlx_sys___024root___eval_phase__ico(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_phase__ico\n"); );
    // Init
    CData/*0:0*/ __VicoExecute;
    // Body
    Vlx_sys___024root___eval_triggers__ico(vlSelf);
    __VicoExecute = vlSelf->__VicoTriggered.any();
    if (__VicoExecute) {
        Vlx_sys___024root___eval_ico(vlSelf);
    }
    return (__VicoExecute);
}

void Vlx_sys___024root___eval_act(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_act\n"); );
}

VL_INLINE_OPT void Vlx_sys___024root___nba_sequent__TOP__0(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___nba_sequent__TOP__0\n"); );
    // Init
    CData/*2:0*/ lx_sys__DOT__arb_priority;
    lx_sys__DOT__arb_priority = 0;
    CData/*0:0*/ __Vdly__lx_sys__DOT__bus_taken;
    __Vdly__lx_sys__DOT__bus_taken = 0;
    CData/*0:0*/ __Vdly__lx_sys__DOT__fired;
    __Vdly__lx_sys__DOT__fired = 0;
    CData/*0:0*/ __Vdly__lx_sys__DOT__window;
    __Vdly__lx_sys__DOT__window = 0;
    CData/*5:0*/ __Vdly__lx_sys__DOT__win_timer;
    __Vdly__lx_sys__DOT__win_timer = 0;
    CData/*5:0*/ __Vdly__lx_sys__DOT__us_pre;
    __Vdly__lx_sys__DOT__us_pre = 0;
    SData/*15:0*/ __Vdly__lx_sys__DOT__rt;
    __Vdly__lx_sys__DOT__rt = 0;
    CData/*0:0*/ __Vdlyvset__lx_sys__DOT__chan_prio__v0;
    __Vdlyvset__lx_sys__DOT__chan_prio__v0 = 0;
    CData/*3:0*/ __Vdlyvdim0__lx_sys__DOT__chan_prio__v16;
    __Vdlyvdim0__lx_sys__DOT__chan_prio__v16 = 0;
    CData/*2:0*/ __Vdlyvval__lx_sys__DOT__chan_prio__v16;
    __Vdlyvval__lx_sys__DOT__chan_prio__v16 = 0;
    CData/*0:0*/ __Vdlyvset__lx_sys__DOT__chan_prio__v16;
    __Vdlyvset__lx_sys__DOT__chan_prio__v16 = 0;
    SData/*15:0*/ __Vdly__lx_sys__DOT__pending;
    __Vdly__lx_sys__DOT__pending = 0;
    SData/*15:0*/ __Vdly__lx_sys__DOT__repeat_f;
    __Vdly__lx_sys__DOT__repeat_f = 0;
    // Body
    __Vdly__lx_sys__DOT__us_pre = vlSelf->lx_sys__DOT__us_pre;
    __Vdlyvset__lx_sys__DOT__chan_prio__v0 = 0U;
    __Vdlyvset__lx_sys__DOT__chan_prio__v16 = 0U;
    __Vdly__lx_sys__DOT__win_timer = vlSelf->lx_sys__DOT__win_timer;
    __Vdly__lx_sys__DOT__window = vlSelf->lx_sys__DOT__window;
    __Vdly__lx_sys__DOT__bus_taken = vlSelf->lx_sys__DOT__bus_taken;
    __Vdly__lx_sys__DOT__rt = vlSelf->lx_sys__DOT__rt;
    __Vdly__lx_sys__DOT__repeat_f = vlSelf->lx_sys__DOT__repeat_f;
    __Vdly__lx_sys__DOT__pending = vlSelf->lx_sys__DOT__pending;
    __Vdly__lx_sys__DOT__fired = vlSelf->lx_sys__DOT__fired;
    vlSelf->lx_sys__DOT__best_valid_q = ((1U & (~ (IData)(vlSelf->rst))) 
                                         && (IData)(vlSelf->lx_sys__DOT__arb_valid));
    vlSelf->lx_sys__DOT__t_irq = 0U;
    if (vlSelf->rst) {
        __Vdly__lx_sys__DOT__us_pre = 0U;
        __Vdlyvset__lx_sys__DOT__chan_prio__v0 = 1U;
        __Vdly__lx_sys__DOT__window = 0U;
        __Vdly__lx_sys__DOT__win_timer = 0U;
        vlSelf->lx_sys__DOT__irq_prev = 0U;
        vlSelf->lx_sys__DOT__irq_sync = 0U;
        vlSelf->lx_sys__DOT__vector = 0xffU;
        __Vdly__lx_sys__DOT__bus_taken = 0U;
        vlSelf->lx_sys__DOT__ack_q = 0U;
        vlSelf->lx_sys__DOT__enabled = 0U;
        __Vdly__lx_sys__DOT__rt = 0U;
        vlSelf->lx_sys__DOT__rt_snap_sup = 0U;
        vlSelf->lx_sys__DOT__rt_snap_usr = 0U;
        vlSelf->lx_sys__DOT__compare = 0U;
        vlSelf->lx_sys__DOT__in_service = 0U;
        __Vdly__lx_sys__DOT__pending = 0U;
        __Vdly__lx_sys__DOT__repeat_f = 0U;
        vlSelf->lx_sys__DOT__claim_q = 0U;
        __Vdly__lx_sys__DOT__fired = 0U;
        vlSelf->lx_sys__DOT__t_irq = 0U;
        vlSelf->lx_sys__DOT__irq_meta = 0U;
        vlSelf->lx_sys__DOT__best_ch_q = 0U;
        vlSelf->lx_sys__DOT__cmp_buf_lo = 0U;
        vlSelf->lx_sys__DOT__enable = 0U;
        vlSelf->lx_sys__DOT__armed = 0U;
    } else {
        __Vdly__lx_sys__DOT__us_pre = ((IData)(vlSelf->lx_sys__DOT__us_tick)
                                        ? 0U : (0x3fU 
                                                & ((IData)(1U) 
                                                   + (IData)(vlSelf->lx_sys__DOT__us_pre))));
        if ((0x35U == (IData)(vlSelf->lx_sys__DOT__us_pre))) {
            if (vlSelf->lx_sys__DOT__window) {
                if ((0x1fU == (IData)(vlSelf->lx_sys__DOT__win_timer))) {
                    __Vdly__lx_sys__DOT__window = 0U;
                    __Vdly__lx_sys__DOT__win_timer = 0U;
                } else {
                    __Vdly__lx_sys__DOT__win_timer 
                        = (0x3fU & ((IData)(1U) + (IData)(vlSelf->lx_sys__DOT__win_timer)));
                }
            } else {
                __Vdly__lx_sys__DOT__win_timer = 0U;
            }
            __Vdly__lx_sys__DOT__rt = (0xffffU & ((IData)(1U) 
                                                  + (IData)(vlSelf->lx_sys__DOT__rt)));
        }
        vlSelf->lx_sys__DOT__irq_prev = vlSelf->lx_sys__DOT__irq_lines;
        vlSelf->lx_sys__DOT__irq_sync = vlSelf->lx_sys__DOT__irq_meta;
        if (((IData)(vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0) 
             & ((2U == (0x1fU & (IData)(vlSelf->adr_i))) 
                & (IData)(vlSelf->sup_i)))) {
            vlSelf->lx_sys__DOT__vector = vlSelf->dat_i;
        }
        if (vlSelf->cs_i) {
            if ((1U & (~ (IData)(vlSelf->lx_sys__DOT__bus_taken)))) {
                __Vdly__lx_sys__DOT__bus_taken = 1U;
                vlSelf->lx_sys__DOT__ack_q = 1U;
            }
        } else {
            __Vdly__lx_sys__DOT__bus_taken = 0U;
            vlSelf->lx_sys__DOT__ack_q = 0U;
        }
        if ((((IData)(vlSelf->lx_sys__DOT__rd) & (IData)(vlSelf->lx_sys__DOT__tmr_sel)) 
             & (0xf4U == (IData)(vlSelf->adr_i)))) {
            if (vlSelf->sup_i) {
                vlSelf->lx_sys__DOT__rt_snap_sup = vlSelf->lx_sys__DOT__rt;
            } else {
                vlSelf->lx_sys__DOT__rt_snap_usr = vlSelf->lx_sys__DOT__rt;
            }
        }
        if (vlSelf->lx_sys__DOT__claim_rd) {
            if (vlSelf->lx_sys__DOT__claim_valid) {
                vlSelf->lx_sys__DOT__in_service = ((IData)(vlSelf->lx_sys__DOT__in_service) 
                                                   | (0xffffU 
                                                      & ((IData)(1U) 
                                                         << (IData)(vlSelf->lx_sys__DOT__best_ch_q))));
            }
        }
        __Vdly__lx_sys__DOT__pending = ((IData)(vlSelf->lx_sys__DOT__pending) 
                                        | (IData)(vlSelf->lx_sys__DOT__edge_new));
        __Vdly__lx_sys__DOT__repeat_f = ((IData)(vlSelf->lx_sys__DOT__repeat_f) 
                                         | ((IData)(vlSelf->lx_sys__DOT__pending) 
                                            & (IData)(vlSelf->lx_sys__DOT__edge_new)));
        if (vlSelf->lx_sys__DOT__claim_rd) {
            if (vlSelf->lx_sys__DOT__claim_valid) {
                vlSelf->lx_sys__DOT__claim_q = (0x80U 
                                                | ((0x40U 
                                                    & (((IData)(vlSelf->lx_sys__DOT__repeat_f) 
                                                        >> (IData)(vlSelf->lx_sys__DOT__best_ch_q)) 
                                                       << 6U)) 
                                                   | (IData)(vlSelf->lx_sys__DOT__best_ch_q)));
                __Vdly__lx_sys__DOT__pending = (((~ 
                                                  ((IData)(1U) 
                                                   << (IData)(vlSelf->lx_sys__DOT__best_ch_q))) 
                                                 & (IData)(__Vdly__lx_sys__DOT__pending)) 
                                                | (0xffffU 
                                                   & ((1U 
                                                       & ((IData)(vlSelf->lx_sys__DOT__edge_new) 
                                                          >> (IData)(vlSelf->lx_sys__DOT__best_ch_q))) 
                                                      << (IData)(vlSelf->lx_sys__DOT__best_ch_q))));
                __Vdly__lx_sys__DOT__repeat_f = ((~ 
                                                  ((IData)(1U) 
                                                   << (IData)(vlSelf->lx_sys__DOT__best_ch_q))) 
                                                 & (IData)(__Vdly__lx_sys__DOT__repeat_f));
            } else {
                vlSelf->lx_sys__DOT__claim_q = 0U;
            }
        }
        if (vlSelf->lx_sys__DOT__pic_command_wr) {
            if ((0x80U & (IData)(vlSelf->dat_i))) {
                __Vdlyvval__lx_sys__DOT__chan_prio__v16 
                    = (7U & ((IData)(vlSelf->dat_i) 
                             >> 4U));
                __Vdlyvset__lx_sys__DOT__chan_prio__v16 = 1U;
                __Vdlyvdim0__lx_sys__DOT__chan_prio__v16 
                    = (0xfU & (IData)(vlSelf->dat_i));
            }
            if ((1U & (~ ((IData)(vlSelf->dat_i) >> 7U)))) {
                if ((1U & (~ ((IData)(vlSelf->dat_i) 
                              >> 6U)))) {
                    if ((0x20U & (IData)(vlSelf->dat_i))) {
                        vlSelf->lx_sys__DOT__enabled 
                            = (((~ ((IData)(1U) << 
                                    (0xfU & (IData)(vlSelf->dat_i)))) 
                                & (IData)(vlSelf->lx_sys__DOT__enabled)) 
                               | (0xffffU & ((1U & 
                                              (~ ((IData)(vlSelf->dat_i) 
                                                  >> 4U))) 
                                             << (0xfU 
                                                 & (IData)(vlSelf->dat_i)))));
                    }
                    if ((1U & (~ ((IData)(vlSelf->dat_i) 
                                  >> 5U)))) {
                        if ((0x10U & (IData)(vlSelf->dat_i))) {
                            vlSelf->lx_sys__DOT__in_service 
                                = ((~ ((IData)(1U) 
                                       << (0xfU & (IData)(vlSelf->dat_i)))) 
                                   & (IData)(vlSelf->lx_sys__DOT__in_service));
                        }
                    }
                }
                if ((0x40U & (IData)(vlSelf->dat_i))) {
                    if ((0x20U & (IData)(vlSelf->dat_i))) {
                        if ((1U & (~ ((IData)(vlSelf->dat_i) 
                                      >> 4U)))) {
                            __Vdly__lx_sys__DOT__pending 
                                = (((~ ((IData)(1U) 
                                        << (0xfU & (IData)(vlSelf->dat_i)))) 
                                    & (IData)(__Vdly__lx_sys__DOT__pending)) 
                                   | (0xffffU & ((1U 
                                                  & ((IData)(vlSelf->lx_sys__DOT__edge_new) 
                                                     >> 
                                                     (0xfU 
                                                      & (IData)(vlSelf->dat_i)))) 
                                                 << 
                                                 (0xfU 
                                                  & (IData)(vlSelf->dat_i)))));
                            __Vdly__lx_sys__DOT__repeat_f 
                                = ((~ ((IData)(1U) 
                                       << (0xfU & (IData)(vlSelf->dat_i)))) 
                                   & (IData)(__Vdly__lx_sys__DOT__repeat_f));
                        }
                    } else if ((0x10U & (IData)(vlSelf->dat_i))) {
                        __Vdly__lx_sys__DOT__repeat_f 
                            = (((~ ((IData)(1U) << 
                                    (0xfU & (IData)(vlSelf->dat_i)))) 
                                & (IData)(__Vdly__lx_sys__DOT__repeat_f)) 
                               | (0xffffU & ((1U & 
                                              (((IData)(vlSelf->lx_sys__DOT__pending) 
                                                >> 
                                                (0xfU 
                                                 & (IData)(vlSelf->dat_i))) 
                                               & ((IData)(vlSelf->lx_sys__DOT__edge_new) 
                                                  >> 
                                                  (0xfU 
                                                   & (IData)(vlSelf->dat_i))))) 
                                             << (0xfU 
                                                 & (IData)(vlSelf->dat_i)))));
                    } else {
                        __Vdly__lx_sys__DOT__pending 
                            = (((~ ((IData)(1U) << 
                                    (0xfU & (IData)(vlSelf->dat_i)))) 
                                & (IData)(__Vdly__lx_sys__DOT__pending)) 
                               | (0xffffU & ((1U & 
                                              ((IData)(vlSelf->lx_sys__DOT__edge_new) 
                                               >> (0xfU 
                                                   & (IData)(vlSelf->dat_i)))) 
                                             << (0xfU 
                                                 & (IData)(vlSelf->dat_i)))));
                    }
                }
            }
        }
        if (vlSelf->lx_sys__DOT__tmr_wr) {
            if ((0xf4U == (IData)(vlSelf->adr_i))) {
                __Vdly__lx_sys__DOT__window = 1U;
                __Vdly__lx_sys__DOT__win_timer = 0U;
            } else if ((0xf5U == (IData)(vlSelf->adr_i))) {
                __Vdly__lx_sys__DOT__window = 0U;
                __Vdly__lx_sys__DOT__win_timer = 0U;
            }
            if ((0xf4U != (IData)(vlSelf->adr_i))) {
                if ((0xf5U == (IData)(vlSelf->adr_i))) {
                    vlSelf->lx_sys__DOT__compare = 
                        (((IData)(vlSelf->dat_i) << 8U) 
                         | (IData)(vlSelf->lx_sys__DOT__cmp_buf_lo));
                    __Vdly__lx_sys__DOT__fired = 0U;
                    if ((1U & (~ (1U & (((IData)(vlSelf->lx_sys__DOT__rt) 
                                         - (((IData)(vlSelf->dat_i) 
                                             << 8U) 
                                            | (IData)(vlSelf->lx_sys__DOT__cmp_buf_lo))) 
                                        >> 0xfU))))) {
                        vlSelf->lx_sys__DOT__t_irq = 1U;
                        __Vdly__lx_sys__DOT__fired = 1U;
                    }
                } else if ((0xf6U == (IData)(vlSelf->adr_i))) {
                    if (((((IData)(vlSelf->dat_i) & (IData)(vlSelf->lx_sys__DOT__armed)) 
                          & (IData)(vlSelf->lx_sys__DOT__due)) 
                         & (~ (IData)(vlSelf->lx_sys__DOT__fired)))) {
                        vlSelf->lx_sys__DOT__t_irq = 1U;
                        __Vdly__lx_sys__DOT__fired = 1U;
                    }
                }
            }
        }
        if (((((((IData)(vlSelf->lx_sys__DOT__enable) 
                 & (IData)(vlSelf->lx_sys__DOT__armed)) 
                & (IData)(vlSelf->lx_sys__DOT__due)) 
               & (~ (IData)(vlSelf->lx_sys__DOT__due_q))) 
              & (~ (IData)(vlSelf->lx_sys__DOT__fired))) 
             & (~ ((IData)(vlSelf->lx_sys__DOT__tmr_wr) 
                   & (0xf5U == (IData)(vlSelf->adr_i)))))) {
            vlSelf->lx_sys__DOT__t_irq = 1U;
            __Vdly__lx_sys__DOT__fired = 1U;
        }
        if (vlSelf->lx_sys__DOT__tmr_wr) {
            if ((0xf4U == (IData)(vlSelf->adr_i))) {
                vlSelf->lx_sys__DOT__cmp_buf_lo = vlSelf->dat_i;
            }
            if ((0xf4U != (IData)(vlSelf->adr_i))) {
                if ((0xf5U == (IData)(vlSelf->adr_i))) {
                    vlSelf->lx_sys__DOT__enable = 1U;
                    vlSelf->lx_sys__DOT__armed = 1U;
                } else if ((0xf6U == (IData)(vlSelf->adr_i))) {
                    vlSelf->lx_sys__DOT__enable = (1U 
                                                   & (IData)(vlSelf->dat_i));
                }
            }
        }
        vlSelf->lx_sys__DOT__irq_meta = ((0x7fc0U & 
                                          ((IData)(vlSelf->irq_i) 
                                           >> 1U)) 
                                         | (0x3fU & (IData)(vlSelf->irq_i)));
        vlSelf->lx_sys__DOT__best_ch_q = vlSelf->lx_sys__DOT__arb_channel;
    }
    if (__Vdlyvset__lx_sys__DOT__chan_prio__v0) {
        vlSelf->lx_sys__DOT__chan_prio[0U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[1U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[2U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[3U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[4U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[5U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[6U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[7U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[8U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[9U] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xaU] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xbU] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xcU] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xdU] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xeU] = 0U;
        vlSelf->lx_sys__DOT__chan_prio[0xfU] = 0U;
    }
    if (__Vdlyvset__lx_sys__DOT__chan_prio__v16) {
        vlSelf->lx_sys__DOT__chan_prio[__Vdlyvdim0__lx_sys__DOT__chan_prio__v16] 
            = __Vdlyvval__lx_sys__DOT__chan_prio__v16;
    }
    vlSelf->lx_sys__DOT__win_timer = __Vdly__lx_sys__DOT__win_timer;
    vlSelf->lx_sys__DOT__window = __Vdly__lx_sys__DOT__window;
    vlSelf->lx_sys__DOT__bus_taken = __Vdly__lx_sys__DOT__bus_taken;
    vlSelf->lx_sys__DOT__us_pre = __Vdly__lx_sys__DOT__us_pre;
    vlSelf->lx_sys__DOT__repeat_f = __Vdly__lx_sys__DOT__repeat_f;
    vlSelf->lx_sys__DOT__pending = __Vdly__lx_sys__DOT__pending;
    vlSelf->lx_sys__DOT__fired = __Vdly__lx_sys__DOT__fired;
    vlSelf->lx_sys__DOT__rt = __Vdly__lx_sys__DOT__rt;
    vlSelf->int_block_o = vlSelf->lx_sys__DOT__window;
    vlSelf->vector_o = vlSelf->lx_sys__DOT__vector;
    vlSelf->ack_o = vlSelf->lx_sys__DOT__ack_q;
    vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0 = (1U 
                                                   & ((~ (IData)(vlSelf->lx_sys__DOT__bus_taken)) 
                                                      & (~ (IData)(vlSelf->lx_sys__DOT__ack_q))));
    vlSelf->lx_sys__DOT__us_tick = (0x35U == (IData)(vlSelf->lx_sys__DOT__us_pre));
    vlSelf->lx_sys__DOT__eligible = ((IData)(vlSelf->lx_sys__DOT__pending) 
                                     & ((~ (IData)(vlSelf->lx_sys__DOT__in_service)) 
                                        & (IData)(vlSelf->lx_sys__DOT__enabled)));
    vlSelf->lx_sys__DOT__irq_lines = ((0xff80U & ((IData)(vlSelf->lx_sys__DOT__irq_sync) 
                                                  << 1U)) 
                                      | (((IData)(vlSelf->lx_sys__DOT__t_irq) 
                                          << 6U) | 
                                         (0x3fU & (IData)(vlSelf->lx_sys__DOT__irq_sync))));
    vlSelf->lx_sys__DOT__due_q = ((1U & (~ (IData)(vlSelf->rst))) 
                                  && (IData)(vlSelf->lx_sys__DOT__due));
    vlSelf->lx_sys__DOT__rd = ((IData)(vlSelf->cs_i) 
                               & ((~ (IData)(vlSelf->we_i)) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->lx_sys__DOT__wr = ((IData)(vlSelf->cs_i) 
                               & ((IData)(vlSelf->we_i) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->int_o = (0U != (IData)(vlSelf->lx_sys__DOT__eligible));
    vlSelf->lx_sys__DOT__arb_valid = 0U;
    vlSelf->lx_sys__DOT__arb_channel = 0U;
    lx_sys__DOT__arb_priority = 0U;
    if ((1U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0U];
        }
    }
    if ((2U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [1U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 1U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [1U];
        }
    }
    if ((4U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [2U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 2U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [2U];
        }
    }
    if ((8U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [3U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 3U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [3U];
        }
    }
    if ((0x10U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [4U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 4U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [4U];
        }
    }
    if ((0x20U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [5U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 5U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [5U];
        }
    }
    if ((0x40U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [6U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 6U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [6U];
        }
    }
    if ((0x80U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [7U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 7U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [7U];
        }
    }
    if ((0x100U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [8U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 8U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [8U];
        }
    }
    if ((0x200U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [9U] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 9U;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [9U];
        }
    }
    if ((0x400U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xaU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xaU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xaU];
        }
    }
    if ((0x800U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xbU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xbU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xbU];
        }
    }
    if ((0x1000U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xcU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xcU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xcU];
        }
    }
    if ((0x2000U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xdU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xdU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xdU];
        }
    }
    if ((0x4000U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xeU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xeU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xeU];
        }
    }
    if ((0x8000U & (IData)(vlSelf->lx_sys__DOT__eligible))) {
        if ((1U & ((~ (IData)(vlSelf->lx_sys__DOT__arb_valid)) 
                   | (vlSelf->lx_sys__DOT__chan_prio
                      [0xfU] > (IData)(lx_sys__DOT__arb_priority))))) {
            vlSelf->lx_sys__DOT__arb_valid = 1U;
            vlSelf->lx_sys__DOT__arb_channel = 0xfU;
            lx_sys__DOT__arb_priority = vlSelf->lx_sys__DOT__chan_prio
                [0xfU];
        }
    }
    vlSelf->lx_sys__DOT__edge_new = ((~ (IData)(vlSelf->lx_sys__DOT__irq_prev)) 
                                     & (IData)(vlSelf->lx_sys__DOT__irq_lines));
    vlSelf->lx_sys__DOT__claim_rd = ((IData)(vlSelf->lx_sys__DOT__rd) 
                                     & (IData)((1U 
                                                == (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0 = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                                   & (0U 
                                                      == 
                                                      (0xe0U 
                                                       & (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT__claim_valid = ((IData)(vlSelf->lx_sys__DOT__best_valid_q) 
                                        & ((IData)(vlSelf->lx_sys__DOT__eligible) 
                                           >> (IData)(vlSelf->lx_sys__DOT__best_ch_q)));
    vlSelf->lx_sys__DOT__due = ((~ (1U & (((IData)(vlSelf->lx_sys__DOT__rt) 
                                           - (IData)(vlSelf->lx_sys__DOT__compare)) 
                                          >> 0xfU))) 
                                & (IData)(vlSelf->lx_sys__DOT__armed));
    vlSelf->lx_sys__DOT__pic_command_wr = ((IData)(vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0) 
                                           & ((0U == 
                                               (0x1fU 
                                                & (IData)(vlSelf->adr_i))) 
                                              & (IData)(vlSelf->sup_i)));
}

VL_INLINE_OPT void Vlx_sys___024root___nba_sequent__TOP__1(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___nba_sequent__TOP__1\n"); );
    // Body
    vlSelf->lx_sys__DOT__tmr_wr = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                   & ((IData)(vlSelf->lx_sys__DOT__tmr_sel) 
                                      & (IData)(vlSelf->sup_i)));
    vlSelf->dat_o = 0xffU;
    if ((0U == (7U & ((IData)(vlSelf->adr_i) >> 5U)))) {
        if ((1U & (~ ((IData)(vlSelf->adr_i) >> 4U)))) {
            if ((8U & (IData)(vlSelf->adr_i))) {
                if ((4U & (IData)(vlSelf->adr_i))) {
                    if ((1U & (~ ((IData)(vlSelf->adr_i) 
                                  >> 1U)))) {
                        if ((1U & (~ (IData)(vlSelf->adr_i)))) {
                            vlSelf->dat_o = (0xffU 
                                             & ((IData)(vlSelf->lx_sys__DOT__eligible) 
                                                >> 8U));
                        }
                    }
                } else {
                    vlSelf->dat_o = (0xffU & ((2U & (IData)(vlSelf->adr_i))
                                               ? ((1U 
                                                   & (IData)(vlSelf->adr_i))
                                                   ? (IData)(vlSelf->lx_sys__DOT__eligible)
                                                   : 
                                                  ((IData)(vlSelf->lx_sys__DOT__enabled) 
                                                   >> 8U))
                                               : ((1U 
                                                   & (IData)(vlSelf->adr_i))
                                                   ? (IData)(vlSelf->lx_sys__DOT__enabled)
                                                   : 
                                                  ((IData)(vlSelf->lx_sys__DOT__in_service) 
                                                   >> 8U))));
                }
            } else if ((4U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = (0xffU & ((2U & (IData)(vlSelf->adr_i))
                                           ? ((1U & (IData)(vlSelf->adr_i))
                                               ? (IData)(vlSelf->lx_sys__DOT__in_service)
                                               : ((IData)(vlSelf->lx_sys__DOT__repeat_f) 
                                                  >> 8U))
                                           : ((1U & (IData)(vlSelf->adr_i))
                                               ? (IData)(vlSelf->lx_sys__DOT__repeat_f)
                                               : ((IData)(vlSelf->lx_sys__DOT__pending) 
                                                  >> 8U))));
            } else if ((2U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = (0xffU & ((1U & (IData)(vlSelf->adr_i))
                                           ? (IData)(vlSelf->lx_sys__DOT__pending)
                                           : (IData)(vlSelf->lx_sys__DOT__vector)));
            } else if ((1U & (IData)(vlSelf->adr_i))) {
                vlSelf->dat_o = vlSelf->lx_sys__DOT__claim_q;
            }
        }
    } else if (vlSelf->lx_sys__DOT__tmr_sel) {
        if ((0xf4U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (0xffU & ((IData)(vlSelf->sup_i)
                                       ? (IData)(vlSelf->lx_sys__DOT__rt_snap_sup)
                                       : (IData)(vlSelf->lx_sys__DOT__rt_snap_usr)));
        } else if ((0xf5U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (0xffU & ((IData)(vlSelf->sup_i)
                                       ? ((IData)(vlSelf->lx_sys__DOT__rt_snap_sup) 
                                          >> 8U) : 
                                      ((IData)(vlSelf->lx_sys__DOT__rt_snap_usr) 
                                       >> 8U)));
        } else if ((0xf6U == (IData)(vlSelf->adr_i))) {
            vlSelf->dat_o = (((IData)(vlSelf->lx_sys__DOT__fired) 
                              << 4U) | (((IData)(vlSelf->lx_sys__DOT__due) 
                                         << 3U) | (
                                                   ((IData)(vlSelf->lx_sys__DOT__window) 
                                                    << 2U) 
                                                   | (((IData)(vlSelf->lx_sys__DOT__armed) 
                                                       << 1U) 
                                                      | (IData)(vlSelf->lx_sys__DOT__enable)))));
        }
    }
}

void Vlx_sys___024root___eval_nba(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_nba\n"); );
    // Body
    if ((1ULL & vlSelf->__VnbaTriggered.word(0U))) {
        Vlx_sys___024root___nba_sequent__TOP__0(vlSelf);
        Vlx_sys___024root___nba_sequent__TOP__1(vlSelf);
    }
}

void Vlx_sys___024root___eval_triggers__act(Vlx_sys___024root* vlSelf);

bool Vlx_sys___024root___eval_phase__act(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_phase__act\n"); );
    // Init
    VlTriggerVec<1> __VpreTriggered;
    CData/*0:0*/ __VactExecute;
    // Body
    Vlx_sys___024root___eval_triggers__act(vlSelf);
    __VactExecute = vlSelf->__VactTriggered.any();
    if (__VactExecute) {
        __VpreTriggered.andNot(vlSelf->__VactTriggered, vlSelf->__VnbaTriggered);
        vlSelf->__VnbaTriggered.thisOr(vlSelf->__VactTriggered);
        Vlx_sys___024root___eval_act(vlSelf);
    }
    return (__VactExecute);
}

bool Vlx_sys___024root___eval_phase__nba(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_phase__nba\n"); );
    // Init
    CData/*0:0*/ __VnbaExecute;
    // Body
    __VnbaExecute = vlSelf->__VnbaTriggered.any();
    if (__VnbaExecute) {
        Vlx_sys___024root___eval_nba(vlSelf);
        vlSelf->__VnbaTriggered.clear();
    }
    return (__VnbaExecute);
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__ico(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG
#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__nba(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG
#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__act(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG

void Vlx_sys___024root___eval(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval\n"); );
    // Init
    IData/*31:0*/ __VicoIterCount;
    CData/*0:0*/ __VicoContinue;
    IData/*31:0*/ __VnbaIterCount;
    CData/*0:0*/ __VnbaContinue;
    // Body
    __VicoIterCount = 0U;
    vlSelf->__VicoFirstIteration = 1U;
    __VicoContinue = 1U;
    while (__VicoContinue) {
        if (VL_UNLIKELY((0x64U < __VicoIterCount))) {
#ifdef VL_DEBUG
            Vlx_sys___024root___dump_triggers__ico(vlSelf);
#endif
            VL_FATAL_MT("rtl/lx_sys.sv", 100, "", "Input combinational region did not converge.");
        }
        __VicoIterCount = ((IData)(1U) + __VicoIterCount);
        __VicoContinue = 0U;
        if (Vlx_sys___024root___eval_phase__ico(vlSelf)) {
            __VicoContinue = 1U;
        }
        vlSelf->__VicoFirstIteration = 0U;
    }
    __VnbaIterCount = 0U;
    __VnbaContinue = 1U;
    while (__VnbaContinue) {
        if (VL_UNLIKELY((0x64U < __VnbaIterCount))) {
#ifdef VL_DEBUG
            Vlx_sys___024root___dump_triggers__nba(vlSelf);
#endif
            VL_FATAL_MT("rtl/lx_sys.sv", 100, "", "NBA region did not converge.");
        }
        __VnbaIterCount = ((IData)(1U) + __VnbaIterCount);
        __VnbaContinue = 0U;
        vlSelf->__VactIterCount = 0U;
        vlSelf->__VactContinue = 1U;
        while (vlSelf->__VactContinue) {
            if (VL_UNLIKELY((0x64U < vlSelf->__VactIterCount))) {
#ifdef VL_DEBUG
                Vlx_sys___024root___dump_triggers__act(vlSelf);
#endif
                VL_FATAL_MT("rtl/lx_sys.sv", 100, "", "Active region did not converge.");
            }
            vlSelf->__VactIterCount = ((IData)(1U) 
                                       + vlSelf->__VactIterCount);
            vlSelf->__VactContinue = 0U;
            if (Vlx_sys___024root___eval_phase__act(vlSelf)) {
                vlSelf->__VactContinue = 1U;
            }
        }
        if (Vlx_sys___024root___eval_phase__nba(vlSelf)) {
            __VnbaContinue = 1U;
        }
    }
}

#ifdef VL_DEBUG
void Vlx_sys___024root___eval_debug_assertions(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_debug_assertions\n"); );
    // Body
    if (VL_UNLIKELY((vlSelf->clk & 0xfeU))) {
        Verilated::overWidthError("clk");}
    if (VL_UNLIKELY((vlSelf->rst & 0xfeU))) {
        Verilated::overWidthError("rst");}
    if (VL_UNLIKELY((vlSelf->cs_i & 0xfeU))) {
        Verilated::overWidthError("cs_i");}
    if (VL_UNLIKELY((vlSelf->we_i & 0xfeU))) {
        Verilated::overWidthError("we_i");}
    if (VL_UNLIKELY((vlSelf->sup_i & 0xfeU))) {
        Verilated::overWidthError("sup_i");}
    if (VL_UNLIKELY((vlSelf->int_ack_i & 0xfeU))) {
        Verilated::overWidthError("int_ack_i");}
}
#endif  // VL_DEBUG
