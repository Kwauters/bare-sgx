#include "baresgx/urts.h"
#include "enclave/encl.h"
#include <stdio.h>

#include <inttypes.h>

#define ENCLAVE_PATH "enclave/encl.elf"
#define ENCLAVE_DEBUG 1

int main(void)
{
    int aep_counter;
    uint64_t rv = 0;

    void *tcs;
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
    baresgx_info("calling enclave TCS..");
    baresgx_enter_enclave(tcs, (uint64_t)&rv);
    printf("\tL enclave returned %" PRIu64 "\n", rv);
    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after fist operation = %d\n", aep_counter);

    return 0;
}
