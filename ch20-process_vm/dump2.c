#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/uio.h>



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

  int n = process_vm_readv(pid, local1,1, remote,1,0);
    if (n < 0) {
    perror ("readv:");
  }



  write (1, local1[0].iov_base, local1[0].iov_len);
  
  return 0;	    
}
