#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/uio.h>
#include <sys/mman.h>


unsigned char payload_bin[] = {
  0xb8, 0x01, 0x00, 0x00, 0x00,                               // 0x00 : mov eax, 1
  0xbf, 0x01, 0x00, 0x00, 0x00,                               // 0x05 : mov edi, 1
  0x48, 0x8d, 0x35, 0x48, 0x00, 0x00, 0x00,                   // 0x0a : lea rsi,[rel msg]
  0xba, 0x0e, 0x00, 0x00, 0x00,                               // 0x11 : mov edx, 0x0e
  0x0f, 0x05,                                                 // 0x16 : syscall
  0x48, 0xbe, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // 0x18 : mov rsi, VAL
  0x48, 0xbf, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // 0x22 : mov rdi, VAL
  0xb9, 0xf8, 0x01, 0x00, 0x00,                               // 0x2c : mov ecx, pagesize
  0x48, 0xb8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // 0x31 : mov rax, VAL
  0x50,                                                       // 0c3b : push rax
  0x48, 0xb8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // 0x3c : mov rax, VAL
  0x50,                                                       // 0x46 : push rax
  0x56,                                                       // 0x47 : push rsi
  0x48, 0xb8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // 0x48 : mov rax, VAL
  0x68, 0x00, 0x10, 0x00, 0x00,                               // 0x53 : push 0x1000  
  0x50,                                                       // 0x52 : push rax
  0xc3,                                                       // 0x58: ret
  // msg:
  0x48, 0x65, 0x6c, 0x6c, 0x6f, 0x2c, 0x20, 0x77, 0x6f, 0x72, 0x6c, 0x64,
  0x21, 0x0a
};

unsigned int payload_bin_len = 0x58 + 15;

#define DIE(s) {perror(s); exit(1);}

int inject_syscall (pid_t pid, struct user_regs_struct *regs, uint64_t syscall,
		    uint64_t p1, uint64_t p2, uint64_t p3, uint64_t p4,
		    uint64_t p5, uint64_t p6) {
  int status;
  
  regs->rax = syscall;
  regs->rdi = p1;
  regs->rsi = p2;
  regs->rdx = p3;
  regs->r10 = p4;
  regs->r8  = p5;
  regs->r9  = p6;

  if (ptrace (PTRACE_SETREGS,pid,0,regs) < 0)  DIE ("PTRACE_SETREGS:");
  if (ptrace (PTRACE_SINGLESTEP,pid,0,0) < 0)  DIE ("PTRACE_SINGLESTEP:");
  wait (&status);

  return status;
}


int main (int argc, char *argv[]) {
  struct user_regs_struct  regs, old_regs;
  int                      status;
  pid_t                    pid = atoi(argv[1]);
  uint64_t                 addr = atol(argv[2]);
  uint64_t                 size = atol(argv[3]);
  uint64_t                 func = atol(argv[4]);
  uint64_t                 umap = atol(argv[5]);
  uint64_t                 payload;
  struct iovec             local1[2], remote[2];
  uint64_t                 v, pagesize = sysconf (_SC_PAGESIZE);
  uint8_t                  buf[4096];

  // --------------------------------------
  // Prepare to use process_vm_writev
  if (ptrace (PTRACE_SEIZE,     pid, 0, 0) < 0) DIE("PTRACE_SEIZE:");
  if (ptrace (PTRACE_INTERRUPT, pid, 0, 0) < 0) DIE ("PTRACE_INTERRUPT:");
  wait (&status);
  if (ptrace (PTRACE_GETREGS,   pid, 0, &old_regs) < 0)  DIE ("PTRACE_GETREGS:");
  memcpy (&regs, &old_regs, sizeof(regs));

  printf ("Patching at : %lx\n", addr);
  // We need to poke the syscall to change memory permissions at target
  if ((v = ptrace (PTRACE_PEEKTEXT, pid, regs.rip, 0)) < 0)  DIE ("PTRACE_PEEKTEXT:");
  if (ptrace (PTRACE_POKETEXT, pid, regs.rip, 0x000000000000050f) < 0)  DIE ("PTRACE_POKETEXT:");
  inject_syscall (pid, &regs, 10, // mprotect
		  addr, size, PROT_WRITE | PROT_READ | PROT_EXEC, 0, 0,0);
  inject_syscall (pid, &regs, 9, // mmap
		  0, pagesize, PROT_WRITE | PROT_READ | PROT_EXEC, MAP_ANON | MAP_PRIVATE, 0, 0);
  if (ptrace (PTRACE_GETREGS,   pid, 0, &regs) < 0)  DIE ("PTRACE_GETREGS:");
  payload = regs.rax;
  // ----------------------------
  printf ("%lx %d\n", regs.rax, regs.orig_rax);

  regs.rsi = addr;
  regs.rdi = payload;
  regs.rcx = (pagesize)/8 - 1; // Last word is for specialinstruction
  regs.rip = old_regs.rip;
  // in-place instruction execution
  if (ptrace (PTRACE_POKETEXT,   pid, regs.rip, 0x00000000cca548f3) < 0)  DIE ("PTRACE_POKETEXT:");
  if (ptrace (PTRACE_SETREGS,    pid, 0,        &regs) < 0)  DIE ("PTRACE_SETREGS:");
  if (ptrace (PTRACE_CONT, pid, 0,        0) < 0)  DIE ("PTRACE_SINGLESTEP:");
  wait (&status);
  // Inject rep movsq instruction in the allocated block to restore original code later
  if (ptrace (PTRACE_POKETEXT,   pid, payload + pagesize - 8, 0x0000c35f5ea548f3) < 0)
    DIE ("PTRACE_POKETEXT:");

  // Original code copied. We can write payload at main code/ specific function
  // Patch payload
  *((uint64_t*)(payload_bin + 0x18 + 2))  = payload; // Source
  *((uint64_t*)(payload_bin + 0x22 + 2))  = addr; // Source
  *((uint64_t*)(payload_bin + 0x31 + 2))  = func; // Finally return into patched func  
  *((uint64_t*)(payload_bin + 0x3c + 2))  = umap; // movsq + ret
  *((uint64_t*)(payload_bin + 0x48 + 2))  = payload + pagesize - 8; // movsq + ret

  local1[0].iov_base = payload_bin;
  local1[0].iov_len  = payload_bin_len;

  remote[0].iov_base = (void*)func;
  remote[0].iov_len  = payload_bin_len;

  for (int i = 0; i < 128; i++) {
    if (i % 16 == 0) printf ("\n");
    printf ("%02x ", payload_bin[i]);
  }
   
  if ((process_vm_writev (pid, local1, 1, remote, 1,0)) < 0) DIE ("process_vm_writev:");
  
  // Patch payload to call trampoline and copy original code back
  // process_vm_writev  copy payload at selected target
  // copy code back from trampoline
  getchar ();
 
  // Insert payload + restore code
  // Patch

  // -----------------------------------
  // Let program run
  if (ptrace (PTRACE_POKETEXT, pid, old_regs.rip, v) < 0)  DIE ("PTRACE_POKETEXT:");
  if (ptrace (PTRACE_SETREGS, pid, 0, &old_regs) < 0)  DIE ("PTRACE_SETREGS1:");

  // Let the tracee continue
  if (ptrace (PTRACE_DETACH,   pid,        0,         0) < 0) DIE ("PTRACE_DETACH:");
  return 0;	    
}
