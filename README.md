# Euclidean Distance Kernel (C and x86-64 Assembly)
### Calibo, Joshua P. & Santos, Eunice Miel P.

## Overview

This project implements a kernel that computes the Euclidean distance between pairs of 2D coordinate points across double-precision floating-point vectors:

<img width="600" alt="mp-formula" src="https://github.com/user-attachments/assets/d07c7515-f6c2-4587-a3c1-ee0189c130a5" />


Two versions of the kernel are implemented and benchmarked against each other:
1. **C Kernel (`distance_c`)**: Standard C implementation using `<math.h>` (`sqrt`).
2. **x86-64 Assembly Kernel (`distance_asm`)**: Written for the Windows x64 ABI using scalar SIMD registers (`xmm0`, `xmm1`) and scalar double-precision SIMD instructions (`movsd`, `subsd`, `mulsd`, `addsd`, `sqrtsd`).

---

## Comparative Execution Time

Each kernel was executed **30 times** per vector size using `QueryPerformanceCounter` to measure kernel-only execution time (excluding memory allocation and array initialization):

| Vector Size (n) | Elements | C Kernel Avg Time (ms) | x86-64 Kernel Avg Time (ms) | Speedup (C / x86-64) |
| :--- | :--- | :---: | :---: | :---: |
| **2²⁰** | 1,048,576 | 21.2558 ms | 1.2595 ms | **16.88x** |
| **2²⁴** | 16,777,216 | 363.5687 ms | 23.7556 ms | **15.30x** |
| **2²⁶** | 67,108,864 | 3996.8677 ms | 1113.6500 ms | **3.59x** |

---

## Performance Analysis

### 1. Overall Speedup
Across all tested input sizes, the handwritten **x86-64 assembly kernel (`distance_asm`) consistently outperforms the C reference kernel (`distance_c`)**, achieving a **16.88x speedup** at n = 2²⁰ (`1.2595 ms` vs. `21.2558 ms`), a **15.30x speedup** at n = 2²⁴ (`23.7556 ms` vs. `363.5687 ms`), and a **3.59x speedup** at n = 2²⁶ (`1113.6500 ms` vs. `3996.8677 ms`).

### 2. Why x86-64 Assembly is Faster
- **Hardware `sqrtsd` vs. C Standard Library `sqrt()`:** In `distance_asm`, the square root is computed directly in hardware using a single scalar SIMD instruction (`sqrtsd xmm0, xmm0`). In contrast, when compiled in Visual Studio's Debug configuration (without `-O2` intrinsic inlining), `distance_c` performs a full `call` to the C runtime `sqrt()` function on every single loop iteration—incurring stack setup, register preservation, and IEEE-754 domain/`errno` validation overhead millions of times.
- **Zero Stack Spills & Register Residency:** `distance_asm` keeps all intermediate values (`dx`, `dx²`, `dy`, `dy²`, sum, and square root) strictly inside `xmm0` and `xmm1`, and maintains pointers and the loop counter in general-purpose registers (`rdx`, `r8`, `r9`, `r10`, `r11`, `rax`). Unoptimized Debug C code repeatedly stores and reloads local variables (`dx`, `dy`, loop index `i`) to and from stack memory on every iteration.
- **Tight Loop & Scaled-Index Addressing:** Using scaled-index addressing (`[reg + rax*8]`), the assembly kernel steps through contiguous 8-byte `double` elements cleanly with minimal loop control overhead (`inc rax`, `cmp rax, rcx`, `jb .loop`).

### 3. Scaling Behavior & Memory Bandwidth Effects
- **Cache Residency vs. DRAM Bottleneck:** At n = 2²⁰ (8 MB per vector; 40 MB total across 4 input + 1 output vectors) and n = 2²⁴ (128 MB per vector; 640 MB total), execution time scales roughly linearly (16x more elements yields an 18.86x increase in assembly runtime from `1.26 ms` to `23.76 ms`), allowing the assembly kernel to maintain a >15x advantage.
- **Sharp Slowdown at n = 2²⁶:** Increasing n by 4x from 2²⁴ to 2²⁶ (512 MB per vector; 2.56 GB total working set) causes the x86-64 assembly runtime to jump by **46.88x** (`23.76 ms` → `1113.65 ms`) and narrows the speedup gap to **3.59x**. At this scale, the working set far exceeds CPU cache capacity and saturates main system memory (DRAM/virtual memory paging), shifting the bottleneck from CPU instruction throughput to memory access latency.

---

## Program Output & Correctness Check

### 1. Sanity Check & Vector Size n = 2²⁰ (C and x86-64)
<img width="500" alt="mp-1" src="https://github.com/user-attachments/assets/cfc2b039-7ffb-4278-8161-5fd6c0e9f9ee" />

### 2. Vector Size n = 2²⁴ (C and x86-64)
<img width="500" alt="mp-2" src="https://github.com/user-attachments/assets/6ada83e4-4c0c-4d90-9075-ca10c0defb00" />

### 3. Vector Size n = 2²⁶ (C and x86-64)
<img width="500" alt="mp-3" src="https://github.com/user-attachments/assets/e05a8537-38e2-4f34-bcb5-cc784fd99bb8" />

---

## Demo Video (5–10 Minutes)
- **Video Link:** `https://drive.google.com/file/d/1Ghm6Z5jGMzFWWJkaM2HqnhUUvlJ96l0x/view?usp=sharing`
