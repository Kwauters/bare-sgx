#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0

int main(void)
{
    struct encl_op_math arg;
    uint64_t rv = -1;
    void *tcs;
    int aep_counter;

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, /*aexnotify=*/0);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    baresgx_info("calling enclave TCS..");

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter before = %d\n", aep_counter);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_ADD;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld + %ld = %ld\n", arg.val1, arg.val2, rv);

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after 1st add = %d\n", aep_counter);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_SUB;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld - %ld = %ld\n", arg.val1, arg.val2, rv);

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after 1st sub= %d\n", aep_counter);

    // baresgx_info("resetting aep_counter\n");
    // reset_aep_counter();

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_ADD;
    arg.val1 = 789789;
    arg.val2 = 321321;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld + %ld = %ld\n", arg.val1, arg.val2, rv);

    baresgx_info("aep_counter after 2nd add = %d\n", aep_counter);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_SUB;
    arg.val1 = 5678;
    arg.val2 = 1234;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld - %ld = %ld\n", arg.val1, arg.val2, rv);

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after 2nd sub = %d\n", aep_counter);

    return 0;
}

/*
 try flush pages to see if the 3 is consistent

 try let force timer interrupts

*/
