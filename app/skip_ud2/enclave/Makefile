.PHONY: all clean

BARESGX  = ../../../urts/
INCLUDES := -I$(BARESGX)/include/

CFLAGS  += -Wall -Werror -static-pie -nostdlib -ffreestanding -fPIE \
	       -fno-stack-protector -mrdrnd $(INCLUDES)
LDFLAGS := -z noexecstack -Wl,-T,encl.lds,--build-id=none

encl.elf: encl_bootstrap.S encl.c encl_tcs.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f *.elf *.o
