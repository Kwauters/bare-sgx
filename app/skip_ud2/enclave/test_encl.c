#include "test_encl.h"

const uint64_t encl_secret = 42;

static void set_secret(uint64_t *pt)
{
    asm("ud2");
    asm("ud2");
    *pt = encl_secret;
    asm("ud2");
}

/*
Registers upon entry:
    RDI - argument
    RSI - host ECALL context
*/
void encl_body(void *rdi, void *rsi)
{
    set_secret(rdi);
}

/*
Registers upon entry:
    RDI - exit_info
    RSI - host ECALL context
    RDX - CSSA
    RCX - TCS
*/
void encl_exception_handler(void *rdi, void *rsi, void *rdx, void *rcx)
{
    (void)rdi;
    (void)rsi;
    (void)rdx;
    (void)rcx;
}
