#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/uio.h>


int
show_diffs (uint8_t *addr, uint8_t *new, uint8_t *old, ssize_t len) {
  int flag = 0;
  for (int i = 0; i < len; i++) {
    if (new[i] != old[i]) {
      if (flag == 0) {printf ("\n0x%p : ", addr + i);flag = 1;}
      if (isalpha(new[i])) printf ("%c", new[i]); else printf ("0x%02x ", new[i]);
    } else flag = 0;
  }
  printf ("\n");
}

int
print_bin (uint8_t *addr, uint8_t *new, uint8_t *old, ssize_t len) {
  int flag = 0;
  for (int i = 0; i < len; i++) {
    if (new[i] != old[i]) {
      if (flag == 0) {write (1, "\0", 1); flag = 1;}
      write (1, new+i, 1);
    } else flag = 0;
  }
  printf ("\n");
}


int main (int argc, char *argv[]) {
  //struct user_regs_struct  regs, old_regs;
  //int                      status;
  pid_t                    pid = atoi(argv[1]);
  uint64_t                 addr = atol(argv[2]);
  ssize_t                  size = atol(argv[3]);
  struct iovec             local1[1], remote[1];
  //uint64_t                 v, pagesize = sysconf (_SC_PAGESIZE);
  
  // Find code cave
  local1[0].iov_base = malloc (size);
  local1[0].iov_len  = size;
  remote[0].iov_base = (void*)addr;
  remote[0].iov_len  = size;
  uint8_t *p, *old = malloc (size);
  process_vm_readv(pid, local1,1, remote,1,0);
  memcpy (old, local1[0].iov_base, size);
  
  while (1) {
    process_vm_readv(pid, local1,1, remote,1,0);
    //show_diffs ((uint8_t*)addr, local1[0].iov_base, old, size);
    print_bin ((uint8_t*)addr, local1[0].iov_base, old, size);
    memcpy (old, local1[0].iov_base, size);
    printf ("Press any key....\n");
    getchar ();
  }
  return 0;	    
}
