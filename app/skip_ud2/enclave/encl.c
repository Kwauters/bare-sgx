#include "encl.h"

const uint64_t encl_secret = 42;

static void set_secret(uint64_t *pt)
{
    asm("ud2");
    asm("ud2");
    *pt = encl_secret;
    asm("ud2");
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
    RDI - argument
    RSI - host ECALL context
    RDX - CSSA
*/
void encl_exception_handler(void *rdi, void *rsi, void *rdx)
{
    uint64_t cssa = (uint64_t)rdx;

    if (cssa == 0)
    {
        return;
        /*
        this shouldn't be possible,
        as a CSSA of 0, should have resulted in a regular_entry
        */
    }

    uint64_t idx = cssa - 1;

    if (idx >= NSSA)
    {
        return;
        /*
        this shouldn't be reachable either,
        as it would implicate we're deeper than the possible exception depth.
        */
    }

    /*
        deternimes the previous SSA frame,
        Increments RIP to skip the faulting instruction (UD2 is 2 bytes)
    */
    struct ssa_frame *frame = (struct ssa_frame *)(encl_ssa_tcs1 + (idx * 4096));
    frame->sgx_gpr.rip += 2;
}
