section .text
global distance_asm

; Parameters: 
; void distance_asm(size_t n, const double* X1, const double* X2,
;                   const double* Y1, const double* Y2, double* Z)
;
; Windows x64 ABI:
;   rcx        = n
;   rdx        = X1
;   r8         = X2
;   r9         = Y1
;   [rsp + 40] = Y2  (8 byte return addr + 32 byte shadow space)
;   [rsp + 48] = Z

distance_asm:
    test rcx, rcx
    jz .done

    mov r10, [rsp + 40]         ; r10 = Y2
    mov r11, [rsp + 48]         ; r11 = Z
    xor rax, rax                ; i = 0

.loop:
    movsd xmm0, [r8 + rax*8]    ; xmm0 = X2[i]
    subsd xmm0, [rdx + rax*8]   ; xmm0 = X2[i] - X1[i]
    mulsd xmm0, xmm0            ; xmm0 = (X2[i] - X1[i])^2

    movsd xmm1, [r10 + rax*8]   ; xmm1 = Y2[i]
    subsd xmm1, [r9 + rax*8]    ; xmm1 = Y2[i] - Y1[i]
    mulsd xmm1, xmm1            ; xmm1 = (Y2[i] - Y1[i])^2

    addsd xmm0, xmm1            ; xmm0 = (X2[i] - X1[i])^2 + (Y2[i] - Y1[i])^2
    sqrtsd xmm0, xmm0           ; xmm0 = sqrt(...)
    movsd [r11 + rax*8], xmm0   ; Z[i] = xmm0

    inc rax
    cmp rax, rcx
    jb .loop

.done:
    ret
