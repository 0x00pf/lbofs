#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/mman.h>

int debugged = 1;

#define DIE(s) {perror(s); exit(1);}

__attribute__((noinline))
void payload () {
  //__asm__ volatile ("int3");
  printf ("Payload1\n");
  asm volatile (
		"pop %rbp\nret\n"
		".rept 2048\n"
		"nop\n"
		".endr\n"
		);
}


int main (int argc, char *argv[]) {
  pid_t muninn = atol(argv[1]);
  pid_t huginn;

  printf ("Muninn : %ld\n", muninn);
  if ((huginn = fork()) == 0) {
    // Change permissions
    payload ();
    mprotect ((void*)((uint64_t)payload & ~(4095)), 4096,  PROT_WRITE | PROT_READ | PROT_EXEC);
    *((uint8_t*)payload) = 0xcc;
    printf ("CHILD : Waiting to get activated. Press any key...\n");
    getchar ();
    payload ();
  } else {
    int status;
    
    printf ("PARENT: Huginn : %ld\n", huginn);
    printf ("PARENT: Attaching to Huginn\n");
    if ((ptrace (PTRACE_SEIZE, huginn, NULL, NULL)) < 0) DIE ("ptrace_attach:");
    wait (&status);

    // Child hit breakpoint
    printf ("PARENT: Huginn hitted breakpoint\n");
    struct user_regs_struct  regs;
    if (ptrace (PTRACE_GETREGS, huginn, 0, &regs) < 0)  DIE ("PTRACE_GETREGS:");
    
    // Shared memory to pass information to Muninn
    struct duoc_t {
      uint64_t    pid;
      uint64_t    addr;
    } duoc;
    duoc.pid  = huginn;
    duoc.addr = (uint64_t) payload;
    
    union sigval val;
    val.sival_ptr = (void *)&duoc;

    sigqueue(muninn, SIGUSR1, val);
    printf ("PARENT: Muninn signaled. Waiting for update\n");
    sleep (1);
    printf ("PARENT: Patched Huginn continunuing\n");
    regs.rip = (uint64_t)payload;
    if (ptrace (PTRACE_SETREGS, huginn, 0, &regs) < 0)  DIE ("PTRACE_SETREGS1:");
    if ((ptrace (PTRACE_DETACH, huginn, NULL, NULL)) < 0) DIE ("ptrace_detach:");
  }
  while (1) usleep (5000);

  return 0;
}
