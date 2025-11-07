  .text
  .global add_scanf

  .macro push Xn
    sub sp, sp, 16
    str \Xn, [sp]
  .endm

  .macro pop Xn
    ldr \Xn, [sp]
    add sp, sp, 16
  .endm

add_scanf:

  push x29
  push x30
  mov x29, sp
  sub sp, sp, 16

  adr x0, scanf_format_string
  add x1, sp, 0
  add x2, sp, 8
  bl scanf

  ldr x0, [sp]
  ldr x1, [sp, 8]
  add x0, x0, x1

  add sp, sp, 16
  pop x30
  pop x29
  ret

  .section .rodata

scanf_format_string:
  .string "%lld %lld"
