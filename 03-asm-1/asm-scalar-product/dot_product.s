    .intel_syntax noprefix

    .text
    .global dot_product

dot_product:
    vxorps  ymm0, ymm0, ymm0        
    mov     r8, rdi # r8 = n
    shr     r8, 3 # r8 = n / 8
    jz      .vec_done

.vec_loop:
    vmovups ymm1, [rsi] # 8 float A
    vmovups ymm2, [rdx] # 8 float B
    vmulps  ymm1, ymm1, ymm2
    vaddps  ymm0, ymm0, ymm1
    add     rsi, 32
    add     rdx, 32
    dec     r8
    jne     .vec_loop

.vec_done:
    vextractf128 xmm1, ymm0, 1
    vaddps  xmm0, xmm0, xmm1
    vhaddps xmm0, xmm0, xmm0
    vhaddps xmm0, xmm0, xmm0
    mov     r9, rdi
    and     r9, 7 # n % 8
    jz      .end

.scalar_loop:
    vmovss  xmm1, [rsi] # A[i]
    vmovss  xmm2, [rdx] # B[i]
    vmulss  xmm1, xmm1, xmm2
    vaddss  xmm0, xmm0, xmm1
    add     rsi, 4
    add     rdx, 4
    dec     r9
    jne     .scalar_loop

.end:
    ret
