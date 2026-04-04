#include <stdio.h>
#include <signal.h>
#include "baresgx/urts.h"
#include "enclave/test_encl.h"

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0

void *tcs;

void signal_handler_SIGFPE(int sig)
{
    const char msg[] = "Caught SIGFPE\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    //_exit(sig);
    baresgx_enter_enclave(tcs, 0);
}

int main(void)
{
    signal(SIGFPE, signal_handler_SIGFPE);

    struct encl_op_math arg;
    uint64_t rv = -1;

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, /*aexnotify=*/0);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    baresgx_info("calling enclave TCS..");

    arg.header.type = ENCL_OP_ADD;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld + %ld = %ld\n", arg.val1, arg.val2, rv);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_SUB;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld - %ld = %ld\n", arg.val1, arg.val2, rv);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_DIV;
    arg.val1 = 1300;
    arg.val2 = 5;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld / %ld = %ld\n", arg.val1, arg.val2, rv);

    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_DIV;
    arg.val1 = 1300;
    arg.val2 = 0;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld / %ld = %ld\n", arg.val1, arg.val2, rv);

    return 0;
}
