  .intel_syntax noprefix

  .text
  .globl add_scanf

  .section .data
format_string:
  .string "%lld %lld"

  .text
add_scanf:
  push rbp
  mov rbp, rsp
  sub rsp, 32

  lea rdi, [format_string]
  lea rsi, [rsp]
  lea rdx, [rsp + 8]
  mov eax, 0
  call scanf

  mov rax, [rsp]
  add rax, [rsp + 8]

  leave
  ret

