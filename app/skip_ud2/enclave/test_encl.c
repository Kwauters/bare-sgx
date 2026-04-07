#include "test_encl.h"

const uint64_t encl_secret = 42;

static void set_secret(uint64_t *pt)
{
    asm("ud2");
    asm("ud2");
    *pt = encl_secret;
    asm("ud2");
}

static void ud_handler(struct ssa_frame *frame)
{
    // Increments RIP to skip the faulting instruction (UD2 is 2 bytes)
    frame->sgx_gpr.rip += 2;
}

/*
Registers upon entry:
    RDI - argument
    RSI - host ECALL context
*/
void encl_body(void *rdi, void *rsi)
{
    set_secret(rdi);
}

/*
Registers upon entry:
    RDI - exit_info
    RSI - host ECALL context
    RDX - CSSA
    RCX - TCS
*/
void encl_exception_handler(void *rdi, void *rsi, void *rdx, void *rcx)
{
    (void)rdi;
    (void)rsi;

    uint64_t cssa = (uint64_t)rdx;
    struct sgx_tcs *tcs = (struct sgx_tcs *)rcx;

    struct ssa_frame *frame = (struct ssa_frame *)((uint64_t)tcs + (cssa * 4096));
    if (frame->sgx_gpr.exitinfo.valid == 1)
    {
        ud_handler(frame);
    }
}
