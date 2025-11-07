  .text
  .global longest_inc_subseq

longest_inc_subseq:
  mov x3, #0 // i = 0
  mov x4, #0 // lengt = 0

.loop_start:
  cmp x3, x2
  b.ge .loop_end
  ldr x12, [x0, x3, lsl #3] // curr = array[i]
  mov x9, #1 // dp[i] = 1
  mov x10, #0 // j = 0

.loop_2:
  cmp x10, x3
  b.ge .loop_2_done

  ldr x11, [x0, x10, lsl #3]
  cmp x11, x12
  b.ge .next_j

  ldr x13, [x1, x10, lsl #3]
  add x14, x13, #1
  cmp x14, x9
  b.le .next_j
  mov x9, x14

.next_j:
  add x10, x10, #1
  b .loop_2

.loop_2_done:
  str x9, [x1, x3, lsl #3] // help_array[i]
  cmp x9, x4
  b.le .skip_len_update
  mov x4, x9

.skip_len_update:
  add x3, x3, #1
  b .loop_start

.loop_end:
  mov x0, x4
  ret
