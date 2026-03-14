/* start.S - Robust Version */
.arm
.global _start

_start:
    /* 1. Tắt ngắt */
    cpsid if

    /* 2. Vô hiệu hóa Cache và MMU */
    mrc p15, 0, r0, c1, c0, 0
    bic r0, r0, #(1 << 12)      /* Tắt I-Cache */
    bic r0, r0, #(1 << 2)       /* Tắt D-Cache */
    bic r0, r0, #(1 << 11)      /* Tắt Branch Prediction (Nên tắt thêm cái này) */
    bic r0, r0, #(1 << 0)       /* Tắt MMU */
    mcr p15, 0, r0, c1, c0, 0
    
    /* QUAN TRỌNG: Đợi lệnh trên hoàn tất */
    dsb
    isb

    /* 3. Invalidate TLB và I-Cache (Dọn dẹp) */
    mov r0, #0
    mcr p15, 0, r0, c8, c7, 0   /* Invalidate TLB */
    mcr p15, 0, r0, c7, c5, 0   /* Invalidate I-Cache */
    
    /* Đợi dọn dẹp xong */
    dsb
    isb

    /* 4. Setup Stack */
    ldr sp, =0x80900000

    /* 5. Jump main */
    bl main

hang:
    b hang
    