#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>
#include <inttypes.h>
#include <signal.h>

#include <sys/mman.h>

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0
#define ENCLAVE_AEXNOTIFY 1

void *tcs;
uint64_t rv = 0;

/*we do need this handler to be registered, otherwise the OS will halt upon the illegal instruction*/
static void illegal_instruction_handler(int sig, siginfo_t *info, void *context)
{
    printf("\n--- Signal Caught ---\n");
    printf("\tL Signal Number: %d (SIGILL)\n", sig);
    printf("\tL Faulting Address: %p\n", info->si_addr);

    // Don't need to EENTER here, as we do excpetion handling upon ERESUME
    /*
    printf("\tL Calling into exception handler!\n");
    baresgx_enter_enclave(tcs, 0);
    printf("SHOULDN'T GET HERE!!!\n");
    */
    BARESGX_ASSERT(!mprotect(tcs + 0x1000, 4096, PROT_NONE)); // stack page 1
    BARESGX_ASSERT(!mprotect(tcs + 0x2000, 4096, PROT_NONE)); // stack page 2
}

void *align_to_page_start(void *ptr)
{
    uintptr_t addr = (uintptr_t)ptr;
    addr &= ~(uintptr_t)(4096 - 1);
    return (void *)addr;
}

static void segfault_handler(int sig, siginfo_t *info, void *context)
{
    printf("===Signal Caught : ");
    // printf("Signal Number: %d (SIGSEGV)\n", sig);
    printf("Faulting Address: %p\n", info->si_addr);
    if (info->si_code == SEGV_MAPERR)
    {
        printf("Reason: Address not mapped to object (SEGV_MAPERR).\n");
    }
    else if (info->si_code == SEGV_ACCERR)
    {
        // printf("Reason: Invalid permissions for mapped object (SEGV_ACCERR).\n");

        if ((info->si_addr < (tcs - 0x8000)) || (info->si_addr > (tcs + 0x4000)))
        {
            printf("Exiting safely.\n");
            exit(1);
        }
        else if (info->si_addr == (tcs - 0x6000))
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
        printf("Exiting safely.\n");
        exit(1);
    }
}

int main(void)
{
    struct sigaction sa_ill, sa_segv;

    sa_ill.sa_sigaction = illegal_instruction_handler;
    sigemptyset(&sa_ill.sa_mask);
    sa_ill.sa_flags = SA_SIGINFO;

    if (sigaction(SIGILL, &sa_ill, NULL) == -1)
    {
        perror("sigaction illegal_instruction_handler not regestered correctly");
        return 1;
    }

    sa_segv.sa_sigaction = segfault_handler;
    sigemptyset(&sa_segv.sa_mask);
    sa_segv.sa_flags = SA_SIGINFO;

    if (sigaction(SIGSEGV, &sa_segv, NULL) == -1)
    {
        perror("sigaction segfault_handler not regestered correctly");
        return 1;
    }

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, ENCLAVE_AEXNOTIFY);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    baresgx_info("aep_counter before first entry = %d\n", get_aep_counter());

    /*
    first call
    will load enlave pages to cache for first time
    */
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after fist operation = %d\n", get_aep_counter());

    /*
    second call
    */
    BARESGX_ASSERT(!mprotect(tcs + 0x2000, 4096, PROT_NONE));

    rv = 0;
    baresgx_info("reseting rv value to %" PRIu64, rv);
    reset_aep_counter();
    baresgx_info("reseting aep_counter");
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after second operation = %d\n", get_aep_counter());

    /*
    third call
    triggering illegal-opcode.
    */
    rv = 1;
    baresgx_info("reseting rv value to %" PRIu64, rv);
    reset_aep_counter();
    baresgx_info("reseting aep_counter");
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after second operation = %d\n", get_aep_counter());

    baresgx_info("setting mprotect pages.");
    BARESGX_ASSERT(!mprotect(tcs - 0x6000, 4096, PROT_NONE)); // code page
    BARESGX_ASSERT(!mprotect(tcs - 0x5000, 4096, PROT_NONE)); // some of the data pages
    BARESGX_ASSERT(!mprotect(tcs - 0x3000, 4096, PROT_NONE));
    BARESGX_ASSERT(!mprotect(tcs + 0x1000, 4096, PROT_NONE)); // stack page 1
    BARESGX_ASSERT(!mprotect(tcs + 0x2000, 4096, PROT_NONE)); // stack page 2
    /*
    fourth call
    */
    rv = 0;
    baresgx_info("reseting rv value to %" PRIu64, rv);
    reset_aep_counter();
    baresgx_info("reseting aep_counter");
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after second operation = %d\n", get_aep_counter());

    baresgx_info("all is well; exiting..");
    return 0;
}

/*
sgx step
access bit clear in page tables

sqr mult aexample turorial, page alligend
prefetching all code pages, hardcoded range

see access bits
*/
