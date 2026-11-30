// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vlx_sys.h for the primary calling header

#include "Vlx_sys__pch.h"
#include "Vlx_sys__Syms.h"
#include "Vlx_sys___024root.h"

#ifdef VL_DEBUG
VL_ATTR_COLD void Vlx_sys___024root___dump_triggers__stl(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG

VL_ATTR_COLD void Vlx_sys___024root___eval_triggers__stl(Vlx_sys___024root* vlSelf) {
    if (false && vlSelf) {}  // Prevent unused
    Vlx_sys__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vlx_sys___024root___eval_triggers__stl\n"); );
    // Body
    vlSelf->__VstlTriggered.set(0U, (IData)(vlSelf->__VstlFirstIteration));
#ifdef VL_DEBUG
    if (VL_UNLIKELY(vlSymsp->_vm_contextp__->debug())) {
        Vlx_sys___024root___dump_triggers__stl(vlSelf);
    }
#endif
}
