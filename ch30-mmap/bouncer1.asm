	global _start
_start:
	;; Payload is just a hello world
	mov rax, 1
	mov rdi, 1
	lea rsi, [rel msg] ; buf = msg
	mov rdx, 14
	syscall ; (SYS_write = rax(1), fd = rdi (1), buf = rsi (msg), count = rdx (13))
	;;  Restore original code
	mov rsi, 0x1122334455667788 ; mbuf
	mov rdi, 0x1122334455667788 ; addr
	mov rcx, 0x0000000000001000 ; size
	mov rax, 0x1122334455667788 ; Jump into reps movs (payload+pagesize/2 - 8)
	push rax
	mov rax, 0x1122334455667788 ; Jump into munmap
	push rax
	push rsi
	mov rax, 0x1122334455667788 ; Jump into original rip
	push 4096	
	push rax

	ret
msg:
db 'Hello, world!',0x0a

	;; RSI, RDI, RCX set
	;; PUSH munmap
	;; PUSH RDI
	;; PUSH trampoline
trampoline:
	rep movsq

	pop rdi
	pop rsi				
	ret
