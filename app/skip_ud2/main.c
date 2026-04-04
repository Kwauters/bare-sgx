#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>
#include <inttypes.h>

#include <signal.h>

#define ENCLAVE_PATH "enclave/encl.elf"
#define ENCLAVE_DEBUG 1

void *tcs;

static void illegal_instruction_handler(int sig, siginfo_t *info, void *context)
{
    printf("\n--- Signal Caught ---\n");
    printf("Signal Number: %d (SIGILL)\n", sig);

    // info->si_addr contains the address of the instruction that caused the fault
    printf("Faulting Address: %p\n", info->si_addr);

    // Common code for SIGILL: ILL_ILLOPC (illegal opcode)
    if (info->si_code == ILL_ILLOPC)
    {
        printf("Reason: Illegal opcode.\n");
    }

    // IMPORTANT: SIGILL is a synchronous error.
    // Returning from this handler will just re-execute the same instruction,
    // creating an infinite loop. We must exit or longjmp.
    // printf("Exiting safely to prevent infinite loop.\n");
    // exit(1);

    baresgx_enter_enclave(tcs, 0);
}

static void segfault_handler(int sig, siginfo_t *info, void *context)
{
    printf("\n--- Signal Caught ---\n");
    printf("Signal Number: %d (SIGSEGV)\n", sig);

    /* Faulting address */
    printf("Faulting Address: %p\n", info->si_addr);

    /* si_code can be SEGV_MAPERR or SEGV_ACCERR */
    if (info->si_code == SEGV_MAPERR)
    {
        printf("Reason: Address not mapped to object (SEGV_MAPERR).\n");
    }
    else if (info->si_code == SEGV_ACCERR)
    {
        printf("Reason: Invalid permissions for mapped object (SEGV_ACCERR).\n");
    }
    else
    {
        printf("Reason: si_code = %d\n", info->si_code);
    }

    printf("Exiting safely.\n");
    exit(1);
}

int main(void)
{
    struct sigaction sa_ill, sa_segv;

    // sa_ill.sa_handler = SIG_DFL;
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

    int aep_counter;
    uint64_t rv = 0;

    tcs = baresgx_load_elf_enclave(ENCLAVE_PATH, ENCLAVE_DEBUG);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter before first entry = %d\n", aep_counter);

    /*
    first call
    will load enlave pages
    */
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after fist operation = %d\n", aep_counter);

    /*
    second call
    encl pages shoul be in cache already, so only aep's are from faults
    */
    rv = 0;
    baresgx_info("reseting rv value to %" PRIu64 "\n", rv);
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after fist operation = %d\n", aep_counter);

    return 0;
}
