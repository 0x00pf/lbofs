#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <dlfcn.h>

#include <sys/mman.h>
#include <gnu/lib-names.h>

#define DIE(s) {perror(s); exit(1);}

unsigned char hello_bin[] = {
  0xb8, 0x01, 0x00, 0x00, 0x00, 0xbf, 0x01, 0x00, 0x00, 0x00, 0x48, 0x8d,
  0x35, 0x13, 0x00, 0x00, 0x00, 0xba, 0x0e, 0x00, 0x00, 0x00, 0x0f, 0x05,
  0xb8, 0x3c, 0x00, 0x00, 0x00, 0xbf, 0x00, 0x00, 0x00, 0x00, 0xc3, 0x00,
  0x48, 0x65, 0x6c, 0x6c, 0x6f, 0x2c, 0x20, 0x77, 0x6f, 0x72, 0x6c, 0x64,
  0x21, 0x0a
};
unsigned int hello_bin_len = 50;


int main (int argc, char *argv[]) {
  void   *h;
  int    (*cos)();
  pid_t  pid;
  int    pagesize = sysconf (_SC_PAGESIZE);


  printf ("PID: %ld\n", (pid = getpid()));
  h = dlopen (LIBM_SO, RTLD_LAZY);
  cos = dlsym (h, "cos");
  printf ("cos: %p (%p)\n", cos, h);
  getchar ();
  mprotect ((void*)((uint64_t)cos & ~(pagesize - 1)), pagesize, PROT_WRITE | PROT_READ);
  memcpy (cos, hello_bin, hello_bin_len);
  mprotect ((void*)((uint64_t)cos & ~(pagesize - 1)), pagesize, PROT_EXEC | PROT_READ);
  getchar  ();
  cos ();
  dlclose (h);
  return 0;
}
