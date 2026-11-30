// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Model implementation (design independent parts)

#include "Vlx_sys__pch.h"

//============================================================
// Constructors

Vlx_sys::Vlx_sys(VerilatedContext* _vcontextp__, const char* _vcname__)
    : VerilatedModel{*_vcontextp__}
    , vlSymsp{new Vlx_sys__Syms(contextp(), _vcname__, this)}
    , clk{vlSymsp->TOP.clk}
    , rst{vlSymsp->TOP.rst}
    , cs_i{vlSymsp->TOP.cs_i}
    , we_i{vlSymsp->TOP.we_i}
    , adr_i{vlSymsp->TOP.adr_i}
    , dat_i{vlSymsp->TOP.dat_i}
    , dat_o{vlSymsp->TOP.dat_o}
    , ack_o{vlSymsp->TOP.ack_o}
    , sup_i{vlSymsp->TOP.sup_i}
    , int_ack_i{vlSymsp->TOP.int_ack_i}
    , int_o{vlSymsp->TOP.int_o}
    , vector_o{vlSymsp->TOP.vector_o}
    , int_block_o{vlSymsp->TOP.int_block_o}
    , nmi_block_o{vlSymsp->TOP.nmi_block_o}
    , irq_i{vlSymsp->TOP.irq_i}
    , rootp{&(vlSymsp->TOP)}
{
    // Register model with the context
    contextp()->addModel(this);
}

Vlx_sys::Vlx_sys(const char* _vcname__)
    : Vlx_sys(Verilated::threadContextp(), _vcname__)
{
}

//============================================================
// Destructor

Vlx_sys::~Vlx_sys() {
    delete vlSymsp;
}

//============================================================
// Evaluation function

#ifdef VL_DEBUG
void Vlx_sys___024root___eval_debug_assertions(Vlx_sys___024root* vlSelf);
#endif  // VL_DEBUG
void Vlx_sys___024root___eval_static(Vlx_sys___024root* vlSelf);
void Vlx_sys___024root___eval_initial(Vlx_sys___024root* vlSelf);
void Vlx_sys___024root___eval_settle(Vlx_sys___024root* vlSelf);
void Vlx_sys___024root___eval(Vlx_sys___024root* vlSelf);

void Vlx_sys::eval_step() {
    VL_DEBUG_IF(VL_DBG_MSGF("+++++TOP Evaluate Vlx_sys::eval_step\n"); );
#ifdef VL_DEBUG
    // Debug assertions
    Vlx_sys___024root___eval_debug_assertions(&(vlSymsp->TOP));
#endif  // VL_DEBUG
    vlSymsp->__Vm_deleter.deleteAll();
    if (VL_UNLIKELY(!vlSymsp->__Vm_didInit)) {
        vlSymsp->__Vm_didInit = true;
        VL_DEBUG_IF(VL_DBG_MSGF("+ Initial\n"););
        Vlx_sys___024root___eval_static(&(vlSymsp->TOP));
        Vlx_sys___024root___eval_initial(&(vlSymsp->TOP));
        Vlx_sys___024root___eval_settle(&(vlSymsp->TOP));
    }
    VL_DEBUG_IF(VL_DBG_MSGF("+ Eval\n"););
    Vlx_sys___024root___eval(&(vlSymsp->TOP));
    // Evaluate cleanup
    Verilated::endOfEval(vlSymsp->__Vm_evalMsgQp);
}

//============================================================
// Events and timing
bool Vlx_sys::eventsPending() { return false; }

uint64_t Vlx_sys::nextTimeSlot() {
    VL_FATAL_MT(__FILE__, __LINE__, "", "%Error: No delays in the design");
    return 0;
}

//============================================================
// Utilities

const char* Vlx_sys::name() const {
    return vlSymsp->name();
}

//============================================================
// Invoke final blocks

void Vlx_sys___024root___eval_final(Vlx_sys___024root* vlSelf);

VL_ATTR_COLD void Vlx_sys::final() {
    Vlx_sys___024root___eval_final(&(vlSymsp->TOP));
}

//============================================================
// Implementations of abstract methods from VerilatedModel

const char* Vlx_sys::hierName() const { return vlSymsp->name(); }
const char* Vlx_sys::modelName() const { return "Vlx_sys"; }
unsigned Vlx_sys::threads() const { return 1; }
void Vlx_sys::prepareClone() const { contextp()->prepareClone(); }
void Vlx_sys::atClone() const {
    contextp()->threadPoolpOnClone();
}

//============================================================
// Trace configuration

VL_ATTR_COLD void Vlx_sys::trace(VerilatedVcdC* tfp, int levels, int options) {
    vl_fatal(__FILE__, __LINE__, __FILE__,"'Vlx_sys::trace()' called on model that was Verilated without --trace option");
}
