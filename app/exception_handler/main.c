#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>

#include <signal.h>

#define ENCLAVE_PATH "enclave/encl.elf"
#define ENCLAVE_DEBUG 1

void *tcs;
struct encl_op_math arg;

void signal_handler_SIGSEGV(int sig)
{
    const char msg[] = "Caught SIGSEGV\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    _exit(sig);
}

void signal_handler_SIGINT(int sig)
{
    const char msg[] = "Caught SIGINT\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    _exit(sig);
}

void signal_handler_SIGFPE(int sig)
{
    const char msg[] = "Caught SIGFPE\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    //_exit(sig);

    // baresgx_enter_enclave(tcs, 0);
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
}

int main(void)
{
    signal(SIGSEGV, signal_handler_SIGSEGV);
    signal(SIGINT, signal_handler_SIGINT);
    signal(SIGFPE, signal_handler_SIGFPE);

    // struct encl_op_math arg;
    uint64_t val1_ = 24;
    uint64_t val2_ = 0;
    uint64_t rv = -1;
    // void *tcs;
    int aep_counter;

    tcs = baresgx_load_elf_enclave(ENCLAVE_PATH, ENCLAVE_DEBUG);
    baresgx_info("loaded enclave at %p", tcs);

    baresgx_info("reading enclave memory..");
    printf("\tL mem at %p is %lx\n", (void *)tcs, *((uint64_t *)tcs));

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter before first entry = %d\n", aep_counter);

    /*
    baresgx_info("calling enclave TCS..");
    aep_counter = get_aep_counter();
    baresgx_info("aep_counter before first entry = %d\n", aep_counter);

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
    arg.header.type = ENCL_OP_DIV;
    arg.val1 = 361;
    arg.val2 = 5;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld / %ld = %ld\n", arg.val1, arg.val2, rv);

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after div = %d\n", aep_counter);
    */
    baresgx_info("calling enclave TCS..");
    arg.header.type = ENCL_OP_DIV;
    arg.val1 = &val1_;
    arg.val2 = &val2_;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld / %ld = %ld\n", *arg.val1, *arg.val2, rv);

    aep_counter = get_aep_counter();
    baresgx_info("aep_counter after div = %d\n", aep_counter);

    return 0;
}
