.section .text
.global _start

# ---- Memory-mapped hardware ----
.equ FB_BASE,   0x87FFF400   # framebuffer: 64x48, one byte per pixel (nonzero = white)
.equ UART_BASE, 0x10000000   # low byte = packed key bitmask
.equ WIDTH,     64
.equ HEIGHT,    48
.equ SIZE,      4            # sprite is a SIZE x SIZE block
.equ DELAY,     30000        # busy-wait between moves (~1 move per frame)

# Key bitmask (see get_keys_pressed in rv32i.c):
#   bit7 W  bit6 S  bit5 A  bit4 D   (arrows in low nibble)

_start:
    li   s0, FB_BASE
    li   s1, UART_BASE

    # ---- clear the framebuffer (malloc'd memory may hold garbage) ----
    mv   t3, s0
    li   t4, WIDTH * HEIGHT
clear:
    sb   zero, 0(t3)
    addi t3, t3, 1
    addi t4, t4, -1
    bne  t4, zero, clear

    li   t0, 30              # x (start near center)
    li   t1, 22              # y

game_loop:
    # ---- erase the block at the current position ----
    li   a0, 0
    jal  ra, draw_block

    # ---- read keys and update position ----
    lbu  t2, 0(s1)

    andi t4, t2, 0x80        # W -> up
    beq  t4, zero, no_up
    addi t1, t1, -1
no_up:
    andi t4, t2, 0x40        # S -> down
    beq  t4, zero, no_down
    addi t1, t1, 1
no_down:
    andi t4, t2, 0x20        # A -> left
    beq  t4, zero, no_left
    addi t0, t0, -1
no_left:
    andi t4, t2, 0x10        # D -> right
    beq  t4, zero, no_right
    addi t0, t0, 1
no_right:

    # ---- clamp x to [0, WIDTH-SIZE] ----
    bge  t0, zero, x_lo_ok
    li   t0, 0
x_lo_ok:
    li   t4, WIDTH - SIZE
    ble  t0, t4, x_hi_ok
    mv   t0, t4
x_hi_ok:
    # ---- clamp y to [0, HEIGHT-SIZE] ----
    bge  t1, zero, y_lo_ok
    li   t1, 0
y_lo_ok:
    li   t4, HEIGHT - SIZE
    ble  t1, t4, y_hi_ok
    mv   t1, t4
y_hi_ok:

    # ---- draw the block at the new position ----
    li   a0, 255
    jal  ra, draw_block

    # ---- delay to keep movement playable ----
    li   t6, DELAY
delay:
    addi t6, t6, -1
    bne  t6, zero, delay

    j    game_loop

# ---- draw_block: fill a SIZE x SIZE block at (t0, t1) with the byte in a0 ----
# leaf routine (no stack): clobbers t3, t4, t5, a1, a2
draw_block:
    li   a1, SIZE            # rows remaining
    mv   t5, t1             # current row = y
db_row:
    li   a2, SIZE            # cols remaining
    mv   t4, t0             # current col = x
db_col:
    slli t3, t5, 6          # row * 64
    add  t3, t3, t4         # + col
    add  t3, t3, s0         # + FB_BASE
    sb   a0, 0(t3)
    addi t4, t4, 1
    addi a2, a2, -1
    bne  a2, zero, db_col
    addi t5, t5, 1
    addi a1, a1, -1
    bne  a1, zero, db_row
    ret
