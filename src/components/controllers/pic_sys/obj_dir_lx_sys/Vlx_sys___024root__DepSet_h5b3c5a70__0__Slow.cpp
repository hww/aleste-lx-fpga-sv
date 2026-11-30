// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vlx_sys.h for the primary calling header

#include "Vlx_sys__pch.h"
#include "Vlx_sys___024root.h"

VL_ATTR_COLD void Vlx_sys___024root___eval_static(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_static\n"); );
}

VL_ATTR_COLD void Vlx_sys___024root___eval_initial__TOP(Vlx_sys___024root* vlSelf);

VL_ATTR_COLD void Vlx_sys___024root___eval_initial(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_initial\n"); );
    // Body
    Vlx_sys___024root___eval_initial__TOP(vlSelf);
    vlSelf->__Vtrigprevexpr___TOP__clk__0 = vlSelf->clk;
}

VL_ATTR_COLD void Vlx_sys___024root___eval_initial__TOP(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_initial__TOP\n"); );
    // Body
    vlSelf->nmi_block_o = 0U;
}

VL_ATTR_COLD void Vlx_sys___024root___eval_final(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_final\n"); );
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__stl(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG
VL_ATTR_COLD bool Vlx_sys___024root___eval_phase__stl(Vlx_sys___024root* vlSelf);

VL_ATTR_COLD void Vlx_sys___024root___eval_settle(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_settle\n"); );
    // Init
    IData/*31:0*/ __VstlIterCount;
    CData/*0:0*/ __VstlContinue;
    // Body
    __VstlIterCount = 0U;
    vlSelf->__VstlFirstIteration = 1U;
    __VstlContinue = 1U;
    while (__VstlContinue) {
        if (VL_UNLIKELY((0x64U < __VstlIterCount))) {
#ifdef VL_DEBUG
            Vlx_sys___024root___dump_triggers__stl(vlSelf);
#endif
            VL_FATAL_MT("rtl/lx_sys.sv", 100, "", "Settle region did not converge.");
        }
        __VstlIterCount = ((IData)(1U) + __VstlIterCount);
        __VstlContinue = 0U;
        if (Vlx_sys___024root___eval_phase__stl(vlSelf)) {
            __VstlContinue = 1U;
        }
        vlSelf->__VstlFirstIteration = 0U;
    }
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__stl(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___dump_triggers__stl\n"); );
    // Body
    if ((1U & (~ (IData)(vlSelf->__VstlTriggered.any())))) {
        VL_DBG_MSGF("         No triggers active\n");
    }
    if ((1ULL & vlSelf->__VstlTriggered.word(0U))) {
        VL_DBG_MSGF("         'stl' region trigger index 0 is active: Internal 'stl' trigger - first iteration\n");
    }
}
#endif  // VL_DEBUG

VL_ATTR_COLD void Vlx_sys___024root___stl_sequent__TOP__0(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___stl_sequent__TOP__0\n"); );
    // Init
    CData/*2:0*/ lx_sys__DOT__arb_priority;
    lx_sys__DOT__arb_priority = 0;
    // Body
    vlSelf->ack_o = vlSelf->lx_sys__DOT__ack_q;
    vlSelf->vector_o = vlSelf->lx_sys__DOT__vector;
    vlSelf->int_block_o = vlSelf->lx_sys__DOT__window;
    vlSelf->lx_sys__DOT__us_tick = (0x35U == (IData)(vlSelf->lx_sys__DOT__us_pre));
    vlSelf->lx_sys__DOT__irq_lines = ((0xff80U & ((IData)(vlSelf->lx_sys__DOT__irq_sync) 
                                                  << 1U)) 
                                      | (((IData)(vlSelf->lx_sys__DOT__t_irq) 
                                          << 6U) | 
                                         (0x3fU & (IData)(vlSelf->lx_sys__DOT__irq_sync))));
    vlSelf->lx_sys__DOT__due = ((~ (1U & (((IData)(vlSelf->lx_sys__DOT__rt) 
                                           - (IData)(vlSelf->lx_sys__DOT__compare)) 
                                          >> 0xfU))) 
                                & (IData)(vlSelf->lx_sys__DOT__armed));
    vlSelf->lx_sys__DOT__tmr_sel = ((0xf4U == (IData)(vlSelf->adr_i)) 
                                    | ((0xf5U == (IData)(vlSelf->adr_i)) 
                                       | (0xf6U == (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0 = (1U 
                                                   & ((~ (IData)(vlSelf->lx_sys__DOT__bus_taken)) 
                                                      & (~ (IData)(vlSelf->lx_sys__DOT__ack_q))));
    vlSelf->lx_sys__DOT__eligible = ((IData)(vlSelf->lx_sys__DOT__pending) 
                                     & ((~ (IData)(vlSelf->lx_sys__DOT__in_service)) 
                                        & (IData)(vlSelf->lx_sys__DOT__enabled)));
    vlSelf->lx_sys__DOT__edge_new = ((~ (IData)(vlSelf->lx_sys__DOT__irq_prev)) 
                                     & (IData)(vlSelf->lx_sys__DOT__irq_lines));
    vlSelf->lx_sys__DOT__rd = ((IData)(vlSelf->cs_i) 
                               & ((~ (IData)(vlSelf->we_i)) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->lx_sys__DOT__wr = ((IData)(vlSelf->cs_i) 
                               & ((IData)(vlSelf->we_i) 
                                  & (IData)(vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0)));
    vlSelf->int_o = (0U != (IData)(vlSelf->lx_sys__DOT__eligible));
    vlSelf->lx_sys__DOT__claim_valid = ((IData)(vlSelf->lx_sys__DOT__best_valid_q) 
                                        & ((IData)(vlSelf->lx_sys__DOT__eligible) 
                                           >> (IData)(vlSelf->lx_sys__DOT__best_ch_q)));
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
    vlSelf->lx_sys__DOT__claim_rd = ((IData)(vlSelf->lx_sys__DOT__rd) 
                                     & (IData)((1U 
                                                == (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT__tmr_wr = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                   & ((IData)(vlSelf->lx_sys__DOT__tmr_sel) 
                                      & (IData)(vlSelf->sup_i)));
    vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0 = ((IData)(vlSelf->lx_sys__DOT__wr) 
                                                   & (0U 
                                                      == 
                                                      (0xe0U 
                                                       & (IData)(vlSelf->adr_i))));
    vlSelf->lx_sys__DOT__pic_command_wr = ((IData)(vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0) 
                                           & ((0U == 
                                               (0x1fU 
                                                & (IData)(vlSelf->adr_i))) 
                                              & (IData)(vlSelf->sup_i)));
}

VL_ATTR_COLD void Vlx_sys___024root___eval_stl(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_stl\n"); );
    // Body
    if ((1ULL & vlSelf->__VstlTriggered.word(0U))) {
        Vlx_sys___024root___stl_sequent__TOP__0(vlSelf);
    }
}

VL_ATTR_COLD void Vlx_sys___024root___eval_triggers__stl(Vlx_sys___024root* vlSelf);

VL_ATTR_COLD bool Vlx_sys___024root___eval_phase__stl(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_phase__stl\n"); );
    // Init
    CData/*0:0*/ __VstlExecute;
    // Body
    Vlx_sys___024root___eval_triggers__stl(vlSelf);
    __VstlExecute = vlSelf->__VstlTriggered.any();
    if (__VstlExecute) {
        Vlx_sys___024root___eval_stl(vlSelf);
    }
    return (__VstlExecute);
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__ico(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___dump_triggers__ico\n"); );
    // Body
    if ((1U & (~ (IData)(vlSelf->__VicoTriggered.any())))) {
        VL_DBG_MSGF("         No triggers active\n");
    }
    if ((1ULL & vlSelf->__VicoTriggered.word(0U))) {
        VL_DBG_MSGF("         'ico' region trigger index 0 is active: Internal 'ico' trigger - first iteration\n");
    }
}
#endif  // VL_DEBUG

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__act(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___dump_triggers__act\n"); );
    // Body
    if ((1U & (~ (IData)(vlSelf->__VactTriggered.any())))) {
        VL_DBG_MSGF("         No triggers active\n");
    }
    if ((1ULL & vlSelf->__VactTriggered.word(0U))) {
        VL_DBG_MSGF("         'act' region trigger index 0 is active: @(posedge clk)\n");
    }
}
#endif  // VL_DEBUG

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__nba(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___dump_triggers__nba\n"); );
    // Body
    if ((1U & (~ (IData)(vlSelf->__VnbaTriggered.any())))) {
        VL_DBG_MSGF("         No triggers active\n");
    }
    if ((1ULL & vlSelf->__VnbaTriggered.word(0U))) {
        VL_DBG_MSGF("         'nba' region trigger index 0 is active: @(posedge clk)\n");
    }
}
#endif  // VL_DEBUG

VL_ATTR_COLD void Vlx_sys___024root___ctor_var_reset(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___ctor_var_reset\n"); );
    // Body
    vlSelf->clk = 0;
    vlSelf->rst = 0;
    vlSelf->cs_i = 0;
    vlSelf->we_i = 0;
    vlSelf->adr_i = 0;
    vlSelf->dat_i = 0;
    vlSelf->dat_o = 0;
    vlSelf->ack_o = 0;
    vlSelf->sup_i = 0;
    vlSelf->irq_i = 0;
    vlSelf->int_ack_i = 0;
    vlSelf->int_o = 0;
    vlSelf->vector_o = 0;
    vlSelf->int_block_o = 0;
    vlSelf->nmi_block_o = 0;
    vlSelf->lx_sys__DOT__tmr_sel = 0;
    vlSelf->lx_sys__DOT__bus_taken = 0;
    vlSelf->lx_sys__DOT__ack_q = 0;
    vlSelf->lx_sys__DOT__wr = 0;
    vlSelf->lx_sys__DOT__rd = 0;
    vlSelf->lx_sys__DOT__rt = 0;
    vlSelf->lx_sys__DOT__us_pre = 0;
    vlSelf->lx_sys__DOT__compare = 0;
    vlSelf->lx_sys__DOT__rt_snap_sup = 0;
    vlSelf->lx_sys__DOT__rt_snap_usr = 0;
    vlSelf->lx_sys__DOT__cmp_buf_lo = 0;
    vlSelf->lx_sys__DOT__window = 0;
    vlSelf->lx_sys__DOT__win_timer = 0;
    vlSelf->lx_sys__DOT__armed = 0;
    vlSelf->lx_sys__DOT__enable = 0;
    vlSelf->lx_sys__DOT__fired = 0;
    vlSelf->lx_sys__DOT__due = 0;
    vlSelf->lx_sys__DOT__due_q = 0;
    vlSelf->lx_sys__DOT__t_irq = 0;
    vlSelf->lx_sys__DOT__tmr_wr = 0;
    vlSelf->lx_sys__DOT__us_tick = 0;
    vlSelf->lx_sys__DOT__irq_meta = 0;
    vlSelf->lx_sys__DOT__irq_sync = 0;
    vlSelf->lx_sys__DOT__irq_prev = 0;
    vlSelf->lx_sys__DOT__irq_lines = 0;
    vlSelf->lx_sys__DOT__pending = 0;
    vlSelf->lx_sys__DOT__repeat_f = 0;
    vlSelf->lx_sys__DOT__in_service = 0;
    vlSelf->lx_sys__DOT__enabled = 0;
    for (int __Vi0 = 0; __Vi0 < 16; ++__Vi0) {
        vlSelf->lx_sys__DOT__chan_prio[__Vi0] = 0;
    }
    vlSelf->lx_sys__DOT__vector = 0;
    vlSelf->lx_sys__DOT__edge_new = 0;
    vlSelf->lx_sys__DOT__eligible = 0;
    vlSelf->lx_sys__DOT__arb_valid = 0;
    vlSelf->lx_sys__DOT__arb_channel = 0;
    vlSelf->lx_sys__DOT__best_valid_q = 0;
    vlSelf->lx_sys__DOT__best_ch_q = 0;
    vlSelf->lx_sys__DOT__claim_valid = 0;
    vlSelf->lx_sys__DOT__pic_command_wr = 0;
    vlSelf->lx_sys__DOT__claim_rd = 0;
    vlSelf->lx_sys__DOT__claim_q = 0;
    vlSelf->lx_sys__DOT____VdfgTmp_h5ec79cb1__0 = 0;
    vlSelf->lx_sys__DOT____VdfgTmp_h2cb3969c__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__clk__0 = 0;
}
