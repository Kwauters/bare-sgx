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
simplified example derived from https://github.com/intel/intel-sgx-ssl/blob/main/Linux/sgx/libsgx_tsgxssl/texceptions.c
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
}
