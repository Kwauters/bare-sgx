/**
 * This file implements minimal bindings to be compatible with the SGX-Step
 * attack framework. See also <https://github.com/jovanbulck/sgx-step>.
 */
#include "baresgx/urts.h"
// printing is for testing purposes,
// include should not remain, after the print statements are removed.
#include <stdio.h>

extern void baresgx_default_aep(void);
extern void baresgx_aep_resume_assembly(void);
void *baresgx_aep_pointer = baresgx_default_aep;
void *baresgx_tcs = NULL;

int aep_counter = 0;

void* sgx_get_aep(void)
{
    return baresgx_aep_pointer;
}

void sgx_set_aep(void* aep)
{
    baresgx_aep_pointer = aep;
}

void *sgx_get_tcs(void)
{
    return baresgx_tcs;
}

void c_aep_handler(void)
{
    // baresgx_info("--- Asynchronous Exit detected! Running C handler. ---");
    aep_counter++;
    volatile int temp = aep_counter;
    temp = temp;

    //__asm__("mov $3, % rax\n\t" "enclu");
    baresgx_aep_resume_assembly();
}

int get_aep_counter(void)
{
    return aep_counter;
}

void reset_aep_counter(void)
{
    aep_counter = 0;
}
