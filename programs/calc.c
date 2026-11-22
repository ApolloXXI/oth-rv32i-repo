/* Interactive calculator for the RV32I emulator.
 *
 *   W / S      : first number  up / down
 *   UP / DOWN  : second number up / down
 *   LEFT/RIGHT : change the operation  ( + - * / )
 *   A          : reset to 2 + 2
 *
 * The top line shows "a op b =", the bottom line shows the result, recomputed
 * live by the CPU (multiply and divide run as software routines).
 */

#define SCR_W 64
#define SCR_H 48
static volatile unsigned char *const FB   = (volatile unsigned char *)0x87FFF400;
static volatile unsigned char *const KEYS = (volatile unsigned char *)0x10000000;

#define K_W 0x80
#define K_S 0x40
#define K_A 0x20
#define K_UP 0x08
#define K_DOWN 0x04
#define K_LEFT 0x02
#define K_RIGHT 0x01

/* 3x5 glyphs: 0-9, then + - * / = */
static const unsigned char FONT[15][5] = {
    {0b111,0b101,0b101,0b101,0b111}, /* 0 */
    {0b010,0b110,0b010,0b010,0b111}, /* 1 */
    {0b111,0b001,0b111,0b100,0b111}, /* 2 */
    {0b111,0b001,0b111,0b001,0b111}, /* 3 */
    {0b101,0b101,0b111,0b001,0b001}, /* 4 */
    {0b111,0b100,0b111,0b001,0b111}, /* 5 */
    {0b111,0b100,0b111,0b101,0b111}, /* 6 */
    {0b111,0b001,0b010,0b010,0b010}, /* 7 */
    {0b111,0b101,0b111,0b101,0b111}, /* 8 */
    {0b111,0b101,0b111,0b001,0b111}, /* 9 */
    {0b000,0b010,0b111,0b010,0b000}, /* 10 + */
    {0b000,0b000,0b111,0b000,0b000}, /* 11 - */
    {0b000,0b101,0b010,0b101,0b000}, /* 12 * */
    {0b001,0b001,0b010,0b100,0b100}, /* 13 / */
    {0b000,0b111,0b000,0b111,0b000}, /* 14 = */
};

#define SCALE 2
#define STEP  (3 * SCALE + SCALE)

static void draw_glyph(int x, int y, int g) {
    for (int row = 0; row < 5; row++)
        for (int col = 0; col < 3; col++)
            if (FONT[g][row] & (1 << (2 - col)))
                for (int dy = 0; dy < SCALE; dy++)
                    for (int dx = 0; dx < SCALE; dx++) {
                        int px = x + col * SCALE + dx, py = y + row * SCALE + dy;
                        if (px >= 0 && px < SCR_W && py >= 0 && py < SCR_H)
                            FB[py * SCR_W + px] = 255;
                    }
}

static int draw_int(int x, int y, int val) {
    int digits[6], n = 0;
    if (val == 0) digits[n++] = 0;
    while (val > 0) { digits[n++] = val % 10; val = val / 10; }
    for (int i = n - 1; i >= 0; i--) { draw_glyph(x, y, digits[i]); x += STEP; }
    return x;
}

static void clear_rows(int y0, int y1) {
    for (int y = y0; y < y1; y++)
        for (int x = 0; x < SCR_W; x++)
            FB[y * SCR_W + x] = 0;
}

void main(void) {
    for (int i = 0; i < SCR_W * SCR_H; i++) FB[i] = 0;

    int a = 2, b = 2, op = 0;      /* op: 0=+ 1=- 2=* 3=/ */
    unsigned char prev = 0;

    for (;;) {
        unsigned char k = *KEYS;

        /* operands: repeat while held */
        if ((k & K_W)    && a < 99) a++;
        if ((k & K_S)    && a > 0)  a--;
        if ((k & K_UP)   && b < 99) b++;
        if ((k & K_DOWN) && b > 0)  b--;

        /* operation: one step per key press (edge-detected) */
        if ((k & K_RIGHT) && !(prev & K_RIGHT)) op = (op + 1) & 3;
        if ((k & K_LEFT)  && !(prev & K_LEFT))  op = (op + 3) & 3;
        if ((k & K_A)     && !(prev & K_A))     { a = 2; b = 2; op = 0; }
        prev = k;

        /* compute (the CPU does the real work here) */
        int res;
        if      (op == 0) res = a + b;
        else if (op == 1) res = a - b;
        else if (op == 2) res = a * b;
        else              res = (b == 0) ? 0 : a / b;   /* guard divide-by-zero */

        int neg = 0;
        if (res < 0) { neg = 1; res = -res; }

        /* top line: a op b = */
        clear_rows(6, 16);
        int x = 2;
        x = draw_int(x, 6, a);
        draw_glyph(x, 6, 10 + op); x += STEP;
        x = draw_int(x, 6, b);
        draw_glyph(x, 6, 14);

        /* bottom line: the result */
        clear_rows(28, 38);
        x = 2;
        if (neg) { draw_glyph(x, 28, 11); x += STEP; }
        draw_int(x, 28, res);

        for (volatile int d = 0; d < 8000; d++) { }
    }
}
