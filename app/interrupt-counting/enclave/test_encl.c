#include "test_encl.h"

const uint64_t encl_secret = 42;

/*Limit chosen arbitrarily, as example*/
#define AEX_COUNTER_LIMIT 100
uint64_t aex_counter;

static void reset_aex_counter()
{
    aex_counter = 0;
}

static void aex_counter_mitigation()
{
    aex_counter++;
    if (aex_counter > AEX_COUNTER_LIMIT)
    {
        asm("hlt");
        /*we probably want a better way to halt the enclave than to crash it like this*/
    }
}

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
    /*
     * special cases to trigger exceptions
     * tunable amount of wait time.
     * during testing, `1e8` tended to result in between 60 to 90 interrupts,
     * with `2e8` almost always going >100, thus casuing the halt
     */
    if (*pt == 2)
    {
        uint64_t i = 0;
        while (i < 2e7)
        {
            i++;
        }
    }
    else if (*pt == 3)
    {
        uint64_t i = 0;
        while (i < 2e8)
        {
            i++;
        }
    }
    *pt = *pt + encl_secret;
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
    reset_aex_counter();
    set_secret(rdi);
}

extern uint64_t aex_rip, aex_rax, aex_rcx, aex_rdx, aex_rbx;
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

    /*Interrupt counting*/
    aex_counter_mitigation();

    /* AEX-Notify restartable atomic section */
    if (!(frame->sgx_gpr.rip >= get_atomic_start() && frame->sgx_gpr.rip < get_atomic_end()))
    {
        aex_rip = frame->sgx_gpr.rip;
        aex_rax = frame->sgx_gpr.rax;
        aex_rcx = frame->sgx_gpr.rcx;
        aex_rdx = frame->sgx_gpr.rdx;
        aex_rbx = frame->sgx_gpr.rbx;
    }
}
