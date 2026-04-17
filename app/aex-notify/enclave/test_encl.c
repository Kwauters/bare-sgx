#include "test_encl.h"

const uint64_t encl_secret = 42;

static void set_ssa_aexnotify(struct sgx_tcs *tcs, uint64_t cssa, uint64_t flag)
{
    /*ssa frames start, the page after the tcs. so ssa[0] is located at *tcs+4096 */
    struct ssa_frame *frame = (struct ssa_frame *)((uint64_t)tcs + 4096 + (cssa * 4096));

    if (flag)
    {
        frame->sgx_gpr.reserved.aex_notify = 1;
    }
    else
    {
        frame->sgx_gpr.reserved.aex_notify = 0;
    }
}

static void set_secret(uint64_t *pt)
{
    if (*pt == 1)
    {
        asm("ud2");
        asm("ud2");

        /*
        //this works fine, the enclave is (timer)interrupted many times over, yet continues
        uint64_t i = 0;
        while (i < 1e6)
        {
            i++;
        }
        */

        // this segfaults: a SEGV_MAPERR at adress `0x10000`
        *pt = *pt + encl_secret;
        return;
    }
    *pt = *pt + encl_secret;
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
    RDX - TCS
*/
void encl_body(void *rdi, void *rsi, void *rdx)
{
    set_ssa_aexnotify(rdx, 0, 1);
    set_secret(rdi);
}

extern uint64_t aex_rip, aex_rax;
extern uint64_t get_atomic_start();
extern uint64_t get_atomic_end();

/*
Registers upon entry:
    RDI - exit_info
    RSI - host ECALL context
    RDX - CSSA
    RCX - TCS

NOTE: SSA[1] is expected to always run without AEX-Notify
        (initialized to zero upon enclave loading)
*/
void encl_exception_handler(void *rdi, void *rsi, void *rdx, void *rcx)
{
    (void)rdi;
    (void)rsi;

    // uint64_t cssa = (uint64_t)rdx;
    struct sgx_tcs *tcs = (struct sgx_tcs *)rcx;

    // ssa frames start, the page after the tcs. so ssa[0] is located at *tcs+4096
    struct ssa_frame *frame = (struct ssa_frame *)((uint64_t)tcs + 4096);
    if (frame->sgx_gpr.exitinfo.valid == 1)
    {
        // 6 = exception vector for "Invalid opcode"
        // for others see SDM Vol-3D part-4 Table 38.9.1.2
        if (frame->sgx_gpr.exitinfo.vector == 6)
        {
            ud_handler(frame);
        }
    }

    /* AEX-Notify restartable atomic section */
    if (!(frame->sgx_gpr.rip >= get_atomic_start() && frame->sgx_gpr.rip < get_atomic_end()))
    {
	aex_rip = frame->sgx_gpr.rip;
	aex_rax = frame->sgx_gpr.rax;
    }
}
