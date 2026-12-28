	.section .entry,"ax"
	.globl _start
_start:
	cli
	sp = 0x8ff0
	call main
again:
	goto again
