// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vlx_sys.h for the primary calling header

#include "Vlx_sys__pch.h"
#include "Vlx_sys__Syms.h"
#include "Vlx_sys___024root.h"

void Vlx_sys___024root___ctor_var_reset(Vlx_sys___024root* vlSelf);

Vlx_sys___024root::Vlx_sys___024root(Vlx_sys__Syms* symsp, const char* v__name)
    : VerilatedModule{v__name}
    , vlSymsp{symsp}
 {
    // Reset structure values
    Vlx_sys___024root___ctor_var_reset(this);
}

void Vlx_sys___024root::__Vconfigure(bool first) {
    if (false && first) {}  // Prevent unused
}

Vlx_sys___024root::~Vlx_sys___024root() {
}
