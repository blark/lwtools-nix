; RUN: %lwasm -9 --pragma=cescapes --raw -o %t.bin %s
; RUN: %python -c "from pathlib import Path; assert Path(r'%t.bin').read_bytes() == bytes.fromhex('225c00017f80ff55aa0a0d0908 41224200 001c0000010500000022')"
; LLVM emits C-escaped ASCII, not raw Motorola FCC text. Quote must be 22,
; not the backslash introducer 5c. Last row minimizes real Rust metadata.
        org 0
        .ascii "\"\\\000\001\177\200\377\125\252\n\r\t\b"
        .asciz "A\"B"
        .ascii "\000\034\000\000\001\005\000\000\000\""
