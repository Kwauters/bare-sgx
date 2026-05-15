#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>
#include <inttypes.h>
#include <signal.h>

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0
#define ENCLAVE_AEXNOTIFY 1

int main(void)
{
    void *tcs;
    uint64_t rv = 0;

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, ENCLAVE_AEXNOTIFY);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    baresgx_info("aep_counter before first entry = %d\n", get_aep_counter());

    /*
     * first call
     * will load enlave pages to cache for first time
     */
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after fist call = %d\n", get_aep_counter());

    /*
     * second call
     * rv set to trigger the wait-loop, causing timer interrupts,
     * but remaining under the limit
     */
    rv = 2;
    baresgx_info("reseting rv value to %" PRIu64, rv);
    reset_aep_counter();
    baresgx_info("reseting aep_counter");
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after second call = %d\n", get_aep_counter());

    /*
     * third call
     * rv set to trigger the wait-loop, causing mamy timer interrupts
     * if interrupt count exeeds preset limit, enclave is halted.
     */
    rv = 3;
    baresgx_info("reseting rv value to %" PRIu64, rv);
    reset_aep_counter();
    baresgx_info("reseting aep_counter");
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    baresgx_info("aep_counter after third call = %d\n", get_aep_counter());

    baresgx_info("all is well; exiting..");
    return 0;
}
