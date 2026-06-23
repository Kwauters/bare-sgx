#include "baresgx/urts.h"
#include "enclave/test_encl.h"
#include <stdio.h>
#include <inttypes.h>
#include <signal.h>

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

void *tcs;

static void illegal_instruction_handler(int sig, siginfo_t *info, void *context)
{
    /*
    printf("\n--- Signal Caught ---\n");
    printf("Signal Number: %d (SIGILL)\n", sig);
    printf("Faulting Address: %p\n", info->si_addr);

    // Common code for SIGILL: ILL_ILLOPC (illegal opcode)
    if (info->si_code == ILL_ILLOPC)
    {
        printf("Reason: Illegal opcode.\n");
    }
    */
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

    tcs = baresgx_load_sgxs_enclave(ENCLAVE_SGXS, ENCLAVE_SIG, ENCLAVE_DEBUG, /*aexnotify=*/0);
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

    /*Timing experiment*/
    uint32_t start_hi = 0, start_lo = 0;
    uint32_t end_hi = 0, end_lo = 0;
    uint64_t timings[REPEAT];

    for (int i = 0; i < REPEAT; i++)
    {
        RDTSC_START();
        baresgx_enter_enclave(tcs, (uint64_t)&rv);
        RDTSC_STOP();
        timings[i] = elapsed(start_hi, start_lo, end_hi, end_lo);
    }

    qsort(timings, REPEAT, sizeof(uint64_t), compare_uint64);
    uint64_t median_enclave = (REPEAT % 2 == 0) ? (timings[REPEAT / 2 - 1] + timings[REPEAT / 2]) / 2 : timings[REPEAT / 2];
    printf("median: %lu\n", median_enclave);

    baresgx_info("all is well; exiting..");
    return 0;

    return 0;
}
