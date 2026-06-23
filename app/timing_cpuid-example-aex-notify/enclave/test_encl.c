#include "test_encl.h"

#define SGX_EXCEPTION_VECTOR_UD 6 // for others see SDM Vol-3D part-4 Table 38.9.1.2
#define SGX_EXCEPTION_HARDWARE 3
#define CPUID_OPCODE 0xA20F

static void set_secret(uint64_t *pt)
{
    uint32_t result;
    asm volatile("cpuid" : "=a"(result) : "a"(0) : "rbx", "rcx", "rdx");
    *pt = result;
}

/*
simplified example derrived from https://github.com/intel/intel-sgx-ssl/blob/main/Linux/sgx/libsgx_tsgxssl/texceptions.c
leaving out the part where the artificial cpuid table is actually set up.
the first value is set to 0x100, just to show it does work as intended.
*/
uint32_t cpuinfo[8][4] = {{0x100, 0x0, 0x0, 0x0}};
static void ud_handler(struct ssa_frame *frame)
{
    uint16_t ip_opcode = *(uint16_t *)frame->sgx_gpr.rip;
    uint32_t leaf = (uint32_t)frame->sgx_gpr.rax;
    uint32_t sub_leaf = (uint32_t)frame->sgx_gpr.rcx;

    if (ip_opcode == CPUID_OPCODE)
    {
        if (leaf != 0x0 && leaf != 0x1 && (leaf != 0x4 || sub_leaf != 0x0) && (leaf != 0x7 || sub_leaf != 0x0))
        {
            return;
        }

        frame->sgx_gpr.rax = cpuinfo[leaf][0];
        frame->sgx_gpr.rbx = cpuinfo[leaf][1];
        frame->sgx_gpr.rcx = cpuinfo[leaf][2];
        frame->sgx_gpr.rdx = cpuinfo[leaf][3];
        frame->sgx_gpr.rip += 2;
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

    if (frame->sgx_gpr.exitinfo.valid == 1 &&
        frame->sgx_gpr.exitinfo.vector == SGX_EXCEPTION_VECTOR_UD &&
        frame->sgx_gpr.exitinfo.exit_type == SGX_EXCEPTION_HARDWARE)
    {
        ud_handler(frame);
    }

    /* AEX-Notify restartable atomic section */
    if (!(frame->sgx_gpr.rip >= get_atomic_start() && frame->sgx_gpr.rip < get_atomic_end()))
    {
        aex_rip = frame->sgx_gpr.rip;
        aex_rax = frame->sgx_gpr.rax;
        aex_rcx = frame->sgx_gpr.rcx;
        aex_rdx = frame->sgx_gpr.rdx;
        aex_rbx = frame->sgx_gpr.rbx;
    }
    /*TODO: What do we do when the rip, does fall inside this intervall?*/
}
