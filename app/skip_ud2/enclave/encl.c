#include "encl.h"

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

void encl_exception_handler(void *rdi, void *rsi)
{
    /*
    what to do here,
    dive into ssa frame below,
    and increment the instruction pointer
    such that illegal instrucion will be skipped upon re-entry
    */
}
