#ifndef ENCL_H_INC
#define ENCL_H_INC

#include <stddef.h>
#include <stdint.h>
#include "internal/sgx-defs.h"

/* externs assembly entry procedure in encl_bootstrap.S*/
extern void encl_entry(void);

/* enclave API */
void encl_body(void *rdi, void *rsi, void *rdx);
void encl_exception_handler(void *rdi, void *rsi, void *rdx, void *rcx);

#endif
