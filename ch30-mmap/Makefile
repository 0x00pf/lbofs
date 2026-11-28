BINARIES=mmap1 mmap2 mmap-manip01 mmap-manip02 mmap-manip03

all:$(BINARIES)

$(BINARIES): %: %.c
		$(CC) -o $@ $<


clean: 
	rm -f $(BINARIES) 
