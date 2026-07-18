#include <stdio.h>
#include "baresgx/urts.h"
#include "enclave/test_encl.h"

#include <stdio.h>
#include <inttypes.h>
#include <signal.h>
#include <sys/mman.h>

#define ENCLAVE_SGXS    "enclave/encl.sgxs"
#define ENCLAVE_SIG     "enclave/encl.sig"
#define ENCLAVE_DEBUG   0
#define ENCLAVE_AEX_NOTIFY   1

extern uint64_t g_encl_base, g_encl_size;

void *tcs;

static void illegal_instruction_handler(int sig, siginfo_t *info, void *context)
{
    printf("\n--- Signal Caught ---\n");
    printf("Signal Number: %d (SIGILL)\n", sig);
    printf("Faulting Address: %p\n", info->si_addr);

    // Common code for SIGILL: ILL_ILLOPC (illegal opcode)
    if (info->si_code == ILL_ILLOPC)
    {
        printf("Reason: Illegal opcode.\n");
    }


    /* Layout enclave memory for this test:
     * as by `sgxs-info summary ./enclave/encl.sgxs`
     *
     *  0- fff (unmapped)
     *  1000-7fff Reg  r-x  (data) meas=all
     *  8000-8fff Reg  rw-  (data) meas=all
     *  9000-9fff (unmapped)
     *  a000-bfff Reg  rw- (empty) meas=all
     *  c000-cfff (unmapped)
     *  d000-dfff Tcs  ---  (data) meas=all [oentry=0x644d, ossa=0xe000, nssa=2]
     *  e000-ffff Reg  rw- (empty) meas=all
     */
    BARESGX_ASSERT(!mprotect(tcs - 0xc000, 7*4096, PROT_NONE));     // text
    BARESGX_ASSERT(!mprotect(tcs - 0x5000, 4096, PROT_NONE));       // data
    BARESGX_ASSERT(!mprotect(tcs - 0x3000, 2*4096, PROT_NONE));     // stack
    BARESGX_ASSERT(!mprotect(tcs + 0x1000, 4096, PROT_NONE));       // ssa
    BARESGX_ASSERT(!mprotect(tcs + 0x2000, 4096, PROT_NONE));       // ssa
}

void *align_to_page_start(void *ptr)
{
    uintptr_t addr = (uintptr_t)ptr;
    addr &= ~(uintptr_t)(4096 - 1);
    return (void *)addr;
}

static void segfault_handler(int sig, siginfo_t *info, void *context)
{
    if (info->si_code == SEGV_ACCERR)
    {
        printf("SEGV_ACCERR: Faulting Address: %p, page %p\n", info->si_addr, align_to_page_start(info->si_addr)-g_encl_base);

        if ((tcs - 0xc000) <= info->si_addr && info->si_addr < (tcs - 0x5000))
        {
            BARESGX_ASSERT(!mprotect(align_to_page_start(info->si_addr), 4096, PROT_READ | PROT_EXEC));
        }
        else
        {
            BARESGX_ASSERT(!mprotect(align_to_page_start(info->si_addr), 4096, PROT_READ | PROT_WRITE));
        }
    }
    else
    {
        printf("Reason: si_code = %d\n", info->si_code);
    }
}

int main(void)
{
    struct sigaction sa_ill;

    sa_ill.sa_sigaction = illegal_instruction_handler;
    sigemptyset(&sa_ill.sa_mask);
    sa_ill.sa_flags = SA_SIGINFO;

    BARESGX_ASSERT(sigaction(SIGILL, &sa_ill, NULL) != -1);

    struct sigaction sa_segv;

    sa_segv.sa_sigaction = segfault_handler;
    sigemptyset(&sa_segv.sa_mask);
    sa_segv.sa_flags = SA_SIGINFO;

    BARESGX_ASSERT(sigaction(SIGSEGV, &sa_segv, NULL) != -1);

    uint64_t encl_base = 0, encl_size = 0;
    struct encl_op_math arg;
    struct encl_op_info info = {
        .header = {.type = ENCL_OP_INFO},
        .base_pt = &encl_base,
        .size_pt = &encl_size,
    };
    uint64_t rv = -1;

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, ENCLAVE_AEX_NOTIFY);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void*) tcs, *((uint64_t*) tcs));

    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t) &info);
    printf("\tL enclave returned base=%#lx; size=%#lx\n", encl_base, encl_size);
    BARESGX_ASSERT(g_encl_base == encl_base);
    BARESGX_ASSERT(g_encl_size == encl_size);

    arg.header.type = ENCL_OP_ADD;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t) &arg);
    printf("\tL enclave returned %ld + %ld = %ld\n", arg.val1, arg.val2, rv);

    arg.header.type = ENCL_OP_SUB;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t) &arg);
    printf("\tL enclave returned %ld - %ld = %ld\n", arg.val1, arg.val2, rv);

    struct encl_op_return return_op = {
        .header = {.type = ENCL_OP_RETURN},
        .rv_pt = &rv,
    };
    baresgx_enter_enclave(tcs, (uint64_t) &return_op);
    printf("\tL enclave returned CPUID result = %ld\n", rv);

    printf("\n--- Test completed successfully ---\n");
    return 0;
}
