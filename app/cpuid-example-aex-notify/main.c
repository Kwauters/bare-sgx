#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>
#include <inttypes.h>
#include <signal.h>

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0
#define ENCLAVE_AEXNOTIFY 1

/*we do need this handler to be registered, otherwise the OS will halt upon the illegal instruction*/
static void illegal_instruction_handler(int sig, siginfo_t *info, void *context)
{
    printf("\n--- Signal Caught ---\n");
    printf("\tL Signal Number: %d (SIGILL)\n", sig);
    printf("\tL Faulting Address: %p\n", info->si_addr);
    // Don't need to EENTER here, as we do excpetion handling upon ERESUME
}

int main(void)
{

    struct sigaction sa_ill;

    sa_ill.sa_sigaction = illegal_instruction_handler;
    sigemptyset(&sa_ill.sa_mask);
    sa_ill.sa_flags = SA_SIGINFO;

    if (sigaction(SIGILL, &sa_ill, NULL) == -1)
    {
        perror("sigaction illegal_instruction_handler not regestered correctly");
        return 1;
    }

    void *tcs;
    uint64_t rv = 0;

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
    encl pages shoul be in cache already, so only aep's are from faults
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
