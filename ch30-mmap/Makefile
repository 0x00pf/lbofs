BINARIES=mmap1 mmap2 mmap-manip01 mmap-manip02 mmap-manip03 bouncer_inject01 bouncer_inject02

all:$(BINARIES) bouncer.bin bouncer1.bin 

$(BINARIES): %: %.c
		$(CC) -o $@ $<

bouncer.bin: bouncer.asm
	nasm -felf64 -o $@.o $<
	objcopy --dump-section .text=$@ $@.o


bouncer1.bin: bouncer1.asm
	nasm -felf64 -o $@.o $<
	objcopy --dump-section .text=$@ $@.o

clean: 
	rm -f $(BINARIES) bouncer.bin.o bouncer.bin bouncer1.bin.o bouncer1.bin
