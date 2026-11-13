#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/uio.h>

int main (int argc, char *argv[]) {
  pid_t                    pid = atoi(argv[1]);
  uint64_t                 addr = atol(argv[2]);
  int                      val = atoi (argv[3]);
  struct iovec             local1[1], remote[1];
  
  local1[0].iov_base = &val;
  local1[0].iov_len  = sizeof(val);
  remote[0].iov_base = (void*)addr;
  remote[0].iov_len  = sizeof(val);;
  while (1) {
    process_vm_writev(pid, local1,1, remote,1,0);
    usleep (500);
  }
  return 0;	    
}
