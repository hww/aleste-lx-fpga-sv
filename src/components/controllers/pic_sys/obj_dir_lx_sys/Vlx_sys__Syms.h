// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Symbol table internal header
//
// Internal details; most calling programs do not need this header,
// unless using verilator public meta comments.

#ifndef VERILATED_VLX_SYS__SYMS_H_
#define VERILATED_VLX_SYS__SYMS_H_  // guard

#include "verilated.h"

// INCLUDE MODEL CLASS

#include "Vlx_sys.h"

// INCLUDE MODULE CLASSES
#include "Vlx_sys___024root.h"

// SYMS CLASS (contains all model state)
class alignas(VL_CACHE_LINE_BYTES)Vlx_sys__Syms final : public VerilatedSyms {
  public:
    // INTERNAL STATE
    Vlx_sys* const __Vm_modelp;
    VlDeleter __Vm_deleter;
    bool __Vm_didInit = false;

    // MODULE INSTANCE STATE
    Vlx_sys___024root              TOP;

    // CONSTRUCTORS
    Vlx_sys__Syms(VerilatedContext* contextp, const char* namep, Vlx_sys* modelp);
    ~Vlx_sys__Syms();

    // METHODS
    const char* name() { return TOP.name(); }
};

#endif  // guard
