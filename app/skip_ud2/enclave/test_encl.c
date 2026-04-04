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
*/
void encl_exception_handler(void *rdi, void *rsi, void *rdx)
{
    uint64_t cssa = (uint64_t)rdx;
    uint64_t idx = cssa - 1;

    if (cssa == 0 || idx >= NSSA)
    {
        return;
        /*
        this shouldn't be reachable,
        as a CSSA of 0, should have resulted in a regular_entry
        and idx >= NSSA implicate we're deeper than the possible exception depth
        */
    }

    // deternimes the previous SSA frame,
    struct ssa_frame *frame = (struct ssa_frame *)(encl_ssa_tcs1 + (idx * 4096));

    if (frame->sgx_gpr.exitinfo.valid == 1)
    {
        // additional checks added here if needed

        // perhaps have a switch-case based on exitinfo.vector
        // for different handlers
        // in this example we only have ud exceptions
        ud_handler(frame);
    }
}
