  .intel_syntax noprefix

  .text
  .global my_memcpy

my_memcpy:
  mov rax, rdi
  mov r8d, edx
  mov ecx, edx
  shr ecx, 3
  and r8d, 7

  test ecx, ecx
  jz .cpy_last

.cpy_loop:
  mov rax, [rsi]
  mov [rdi], rax
  add rsi, 8
  add rdi, 8
  dec ecx
  jnz .cpy_loop

.cpy_last:
  test r8d, r8d
  jz .done

.cpy_bytes:
  mov dl, byte ptr [rsi]
  mov byte ptr [rdi], dl
  inc rsi
  inc rdi
  dec r8d
  jnz .cpy_bytes

.done:
  ret
