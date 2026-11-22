/* Snake for the RV32I emulator.
 *
 *   W/S/A/D or arrow keys : steer
 *   eat food to grow; hitting a wall or yourself ends the game (it flashes and
 *   restarts). The score (food eaten) shows in the top bar.
 *
 * Uses differential rendering (only the head and vacated tail are redrawn each
 * step) so it never flickers. Food position is pseudo-random via an LFSR.
 */

#define SCR_W 64
#define SCR_H 48
static volatile unsigned char *const FB   = (volatile unsigned char *)0x87FFF400;
static volatile unsigned char *const KEYS = (volatile unsigned char *)0x10000000;

#define K_W 0x80
#define K_S 0x40
#define K_A 0x20
#define K_D 0x10
#define K_UP 0x08
#define K_DOWN 0x04
#define K_LEFT 0x02
#define K_RIGHT 0x01

#define CELL   2
#define TOPBAR 6
#define GW (SCR_W / CELL)            /* 32 */
#define GH ((SCR_H - TOPBAR) / CELL) /* 21 */
#define MAXLEN (GW * GH)

#define SNAKE 200
#define FOOD  255
#define DELAY 40000

static const unsigned char DIGIT[10][5] = {
    {0b111,0b101,0b101,0b101,0b111},{0b010,0b110,0b010,0b010,0b111},
    {0b111,0b001,0b111,0b100,0b111},{0b111,0b001,0b111,0b001,0b111},
    {0b101,0b101,0b111,0b001,0b001},{0b111,0b100,0b111,0b001,0b111},
    {0b111,0b100,0b111,0b101,0b111},{0b111,0b001,0b010,0b010,0b010},
    {0b111,0b101,0b111,0b101,0b111},{0b111,0b101,0b111,0b001,0b111},
};

static void px(int x, int y, unsigned char v) {
    if (x >= 0 && x < SCR_W && y >= 0 && y < SCR_H) FB[y * SCR_W + x] = v;
}

static void draw_cell(int gx, int gy, unsigned char v) {
    int x0 = gx * CELL, y0 = TOPBAR + gy * CELL;
    for (int dy = 0; dy < CELL; dy++)
        for (int dx = 0; dx < CELL; dx++) px(x0 + dx, y0 + dy, v);
}

static void draw_score(int s) {
    for (int y = 0; y < TOPBAR; y++)               /* clear the bar */
        for (int x = 0; x < SCR_W; x++) px(x, y, 0);
    int digits[6], n = 0;
    if (s == 0) digits[n++] = 0;
    while (s > 0) { digits[n++] = s % 10; s = s / 10; }
    int x = 2;
    for (int i = n - 1; i >= 0; i--) {
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++)
                if (DIGIT[digits[i]][row] & (1 << (2 - col))) px(x + col, row, 255);
        x += 4;
    }
}

static void fill_screen(unsigned char v) {
    for (int i = 0; i < SCR_W * SCR_H; i++) FB[i] = v;
}

int main(void) {
    int bx[MAXLEN], by[MAXLEN];
    int head, len, dx, dy, foodX, foodY, score;
    unsigned rng = 0xA5A5;

reset:
    fill_screen(0);
    bx[0] = 6;  by[0] = 10;
    bx[1] = 7;  by[1] = 10;
    bx[2] = 8;  by[2] = 10;
    head = 2; len = 3;
    dx = 1; dy = 0;
    score = 0;
    foodX = 13; foodY = 10;             /* first food is straight ahead */

    for (int i = 0; i < len; i++) draw_cell(bx[i], by[i], SNAKE);
    draw_cell(foodX, foodY, FOOD);
    draw_score(0);

    for (;;) {
        rng ^= rng << 7; rng ^= rng >> 9; rng ^= rng << 8;  /* stir entropy */

        unsigned char k = *KEYS;
        if      ((k & (K_W | K_UP))    && dy != 1)  { dx = 0;  dy = -1; }
        else if ((k & (K_S | K_DOWN))  && dy != -1) { dx = 0;  dy = 1;  }
        else if ((k & (K_A | K_LEFT))  && dx != 1)  { dx = -1; dy = 0;  }
        else if ((k & (K_D | K_RIGHT)) && dx != -1) { dx = 1;  dy = 0;  }

        int nx = bx[head] + dx, ny = by[head] + dy;

        int dead = 0;
        if (nx < 0 || nx >= GW || ny < 0 || ny >= GH) {
            dead = 1;
        } else {
            int tail = (head - (len - 1) + MAXLEN) % MAXLEN;
            for (int i = 0; i < len; i++) {
                int idx = (head - i + MAXLEN) % MAXLEN;
                if (idx == tail) continue;          /* tail vacates this step */
                if (bx[idx] == nx && by[idx] == ny) { dead = 1; break; }
            }
        }

        if (dead) {
            for (int f = 0; f < 6; f++) {
                fill_screen((f & 1) ? 0 : 90);
                for (volatile int d = 0; d < DELAY * 2; d++) { }
            }
            goto reset;
        }

        int ate = (nx == foodX && ny == foodY);

        int newHead = (head + 1) % MAXLEN;
        bx[newHead] = nx; by[newHead] = ny;

        if (!ate) {
            int tail = (head - (len - 1) + MAXLEN) % MAXLEN;
            draw_cell(bx[tail], by[tail], 0);       /* erase vacated tail */
            head = newHead;
        } else {
            head = newHead;
            len++;
            score++;
            draw_score(score);
            int clash;
            do {                                    /* new food not on snake */
                rng ^= rng << 7; rng ^= rng >> 9; rng ^= rng << 8;
                foodX = rng % GW;
                foodY = (rng >> 4) % GH;
                clash = 0;
                for (int i = 0; i < len; i++) {
                    int idx = (head - i + MAXLEN) % MAXLEN;
                    if (bx[idx] == foodX && by[idx] == foodY) { clash = 1; break; }
                }
            } while (clash);
            draw_cell(foodX, foodY, FOOD);
        }

        draw_cell(nx, ny, SNAKE);

        for (volatile int d = 0; d < DELAY; d++) { }
    }
}
