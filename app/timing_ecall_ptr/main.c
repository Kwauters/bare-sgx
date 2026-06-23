#include <stdio.h>
#include "baresgx/urts.h"
#include "enclave/test_encl.h"

#define ENCLAVE_SGXS "enclave/encl.sgxs"
#define ENCLAVE_SIG "enclave/encl.sig"
#define ENCLAVE_DEBUG 0

#define REPEAT 1000000

#define RDTSC_START()                    \
    __asm__ volatile("CPUID\n\t"         \
                     "RDTSC\n\t"         \
                     "mov %%edx, %0\n\t" \
                     "mov %%eax, %1\n\t" \
                     : "=r"(start_hi), "=r"(start_lo)::"%rax", "%rbx", "%rcx", "%rdx");

#define RDTSC_STOP()                     \
    __asm__ volatile("RDTSCP\n\t"        \
                     "mov %%edx, %0\n\t" \
                     "mov %%eax, %1\n\t" \
                     "CPUID\n\t"         \
                     : "=r"(end_hi), "=r"(end_lo)::"%rax", "%rbx", "%rcx", "%rdx");

int compare_uint64(const void *a, const void *b)
{
    uint64_t va = *(const uint64_t *)a;
    uint64_t vb = *(const uint64_t *)b;
    return (va > vb) - (va < vb);
}

uint64_t elapsed(uint32_t start_hi, uint32_t start_lo,
                 uint32_t end_hi, uint32_t end_lo)
{
    uint64_t start = (((uint64_t)start_hi) << 32) | start_lo;
    uint64_t end = (((uint64_t)end_hi) << 32) | end_lo;
    return end - start;
}

int main(void)
{
    struct encl_op_math arg;
    uint64_t rv = -1;
    void *tcs;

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

    arg.header.type = ENCL_OP_SUB;
    arg.val1 = 1300;
    arg.val2 = 37;
    arg.rv_pt = &rv;
    baresgx_enter_enclave(tcs, (uint64_t)&arg);
    printf("\tL enclave returned %ld - %ld = %ld\n", arg.val1, arg.val2, rv);

    return 0;

    /*Timing experiment*/
    uint32_t start_hi = 0, start_lo = 0;
    uint32_t end_hi = 0, end_lo = 0;
    uint64_t timings[REPEAT];

    for (int i = 0; i < REPEAT; i++)
    {
        RDTSC_START();
        baresgx_enter_enclave(tcs, (uint64_t)&arg);
        RDTSC_STOP();
        timings[i] = elapsed(start_hi, start_lo, end_hi, end_lo);
    }

    qsort(timings, REPEAT, sizeof(uint64_t), compare_uint64);
    uint64_t median_enclave = (REPEAT % 2 == 0) ? (timings[REPEAT / 2 - 1] + timings[REPEAT / 2]) / 2 : timings[REPEAT / 2];
    printf("median: %lu\n", median_enclave);

    baresgx_info("all is well; exiting..");
    return 0;
}
