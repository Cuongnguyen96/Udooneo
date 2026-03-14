ENTRY(_start)

SECTIONS
{
    /* Địa chỉ load vào RAM (Trùng với lệnh fatload trong U-Boot) */
    . = 0x80008000;

    .text : {
        start.o(.text)   /* Đặt code khởi động lên đầu tiên */
        *(.text)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
    }
}