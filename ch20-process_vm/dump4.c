#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/uio.h>


//char *special_chars = "!@#$%^&*(){}[]-_?";
char *valid_chars = "!@#$%^&*(){}[]-_?abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";

int main (int argc, char *argv[]) {
  pid_t                    pid = atoi(argv[1]);
  uint64_t                 addr = atol(argv[2]);
  ssize_t                  size = atol(argv[3]);
  struct iovec             local1[1], remote[1];
  char                     buf[1024];
  
  // Find code cave
  local1[0].iov_base = malloc (size);
  local1[0].iov_len  = size;
  remote[0].iov_base = (void*)addr;
  remote[0].iov_len  = size;

  process_vm_readv(pid, local1,1, remote,1,0);

  int      k, cnt = 0;
  uint8_t *p = local1[0].iov_base;
  uint8_t *q = NULL;
  uint8_t f[3] = {0};
  char    *r;
  
  for (int i = 0; i < size; i++, p++) {
    if (*p && (r = strchr(valid_chars, *p))) {
      cnt++;
      k = r - valid_chars;
      if (cnt > 15) f[0] = 1;
      if (k > 69)   f[1] = 1;
      if (k <= 16)  f[2] = 1;
      if (!q) q = p;
    } else {
      if (f[0] + f[1] + f[2] == 3) {
	write (1, q, cnt);
	printf ("\n");
      }

      f[0] = f[1] = f[2] = 0;
      cnt = 0;
      q = NULL;
    }
  }
  
  return 0;	    
}
