/* Two-player Pong for the RV32I emulator.
 *
 *   Player 1 (left paddle):   W = up,   S = down
 *   Player 2 (right paddle):  UP = up,  DOWN = down
 *
 * Screen is 64x48, one byte per pixel = brightness 0-255. Differential
 * rendering (erase old, draw new) keeps the display flicker-free.
 *
 * Ball physics run in fixed point (1/8 pixel units):
 *   - where the ball hits a paddle sets the bounce angle (edge = steep)
 *   - every paddle hit speeds the ball up a little
 *   - first to 10 points wins: winner's side flashes, then the game resets
 */

#define SCR_W 64
#define SCR_H 48

static volatile unsigned char *const FB   = (volatile unsigned char *)0x87FFF400;
static volatile unsigned char *const KEYS = (volatile unsigned char *)0x10000000;

#define K_W    0x80
#define K_S    0x40
#define K_UP   0x08
#define K_DOWN 0x04

#define PAD_W    2
#define PAD_H    10
#define BALL     2
#define TOP      3          /* rows 0-1 are the score strip */
#define WIN_PTS  10
#define DELAY    9000

#define FP       3          /* fixed point: 1 pixel = 8 units      */
#define V_START  8          /* serve speed: 1.0 px per tick        */
#define V_MAX    13         /* rally cap:  ~1.6 px per tick        */
#define VY_MAX   9          /* steepest bounce: ~1.1 px per tick   */

#define SH_BALL   255
#define SH_PADDLE 220
#define SH_NET    50
#define SH_PIP    255

static void fill_rect(int x, int y, int w, int h, unsigned char v) {
    for (int j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < 0 || yy >= SCR_H) continue;
        for (int i = 0; i < w; i++) {
            int xx = x + i;
            if (xx < 0 || xx >= SCR_W) continue;
            FB[(yy << 6) + xx] = v;
        }
    }
}

static int clampi(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Dashed center net, drawn dim so the ball stays readable over it. */
static void draw_net(void) {
    for (int y = TOP; y < SCR_H; y++) {
        unsigned char v = ((y >> 1) & 1) ? SH_NET : 0;
        FB[(y << 6) + 31] = v;
        FB[(y << 6) + 32] = v;
    }
}

static void draw_score(int p1, int p2) {
    fill_rect(0, 0, SCR_W, 2, 0);
    if (p1 > WIN_PTS) p1 = WIN_PTS;
    if (p2 > WIN_PTS) p2 = WIN_PTS;
    for (int i = 0; i < p1; i++) fill_rect(1 + i * 3, 0, 2, 2, SH_PIP);
    for (int i = 0; i < p2; i++) fill_rect(SCR_W - 3 - i * 3, 0, 2, 2, SH_PIP);
}

void main(void) {
    int lp = (SCR_H - PAD_H) / 2, rp = (SCR_H - PAD_H) / 2;
    int p1 = 0, p2 = 0;
    unsigned int tick = 0;

    /* ball state in fixed point (1/8 px) */
    int bx = (SCR_W / 2) << FP, by = (SCR_H / 2) << FP;
    int vx = V_START, vy = 3;

    int plp = lp, prp = rp;
    int pbxp = bx >> FP, pbyp = by >> FP;
    int pp1 = -1, pp2 = -1;

    fill_rect(0, 0, SCR_W, SCR_H, 0);
    draw_net();
    draw_score(0, 0);
    pp1 = 0; pp2 = 0;

    for (;;) {
        tick++;
        unsigned char k = *KEYS;

        /* --- paddles --- */
        if (k & K_W)    lp--;
        if (k & K_S)    lp++;
        if (k & K_UP)   rp--;
        if (k & K_DOWN) rp++;
        lp = clampi(lp, TOP, SCR_H - PAD_H);
        rp = clampi(rp, TOP, SCR_H - PAD_H);

        /* --- ball --- */
        bx += vx;
        by += vy;

        /* top / bottom walls */
        if (by < (TOP << FP))              { by = TOP << FP;              vy = -vy; }
        if (by > ((SCR_H - BALL) << FP))   { by = (SCR_H - BALL) << FP;   vy = -vy; }

        int bxp = bx >> FP, byp = by >> FP;

        /* left paddle: bounce angle from hit offset, speed up each hit */
        if (vx < 0 && bxp <= 1 + PAD_W && byp + BALL >= lp && byp <= lp + PAD_H) {
            bx = (1 + PAD_W) << FP;
            int offset = (byp + BALL / 2) - (lp + PAD_H / 2);   /* -6 .. +6 */
            vy = clampi(offset * 2, -VY_MAX, VY_MAX);
            if (vy == 0) vy = (tick & 1) ? 1 : -1;              /* never dead-flat */
            vx = -vx + 1;
            if (vx > V_MAX) vx = V_MAX;
        }
        /* right paddle */
        if (vx > 0 && bxp >= SCR_W - 1 - PAD_W - BALL && byp + BALL >= rp && byp <= rp + PAD_H) {
            bx = (SCR_W - 1 - PAD_W - BALL) << FP;
            int offset = (byp + BALL / 2) - (rp + PAD_H / 2);
            vy = clampi(offset * 2, -VY_MAX, VY_MAX);
            if (vy == 0) vy = (tick & 1) ? 1 : -1;
            vx = -(vx + 1);
            if (vx < -V_MAX) vx = -V_MAX;
        }

        /* --- point scored --- */
        int scored = 0;
        if (bxp < 0)                { p2++; scored = 1; vx =  V_START; }   /* serve to loser */
        else if (bxp > SCR_W - BALL){ p1++; scored = 1; vx = -V_START; }
        if (scored) {
            bx = (SCR_W / 2) << FP;
            by = (SCR_H / 2) << FP;
            vy = (int)(tick & 7) - 3;                           /* varied serve angle */
            if (vy == 0) vy = 2;

            /* --- game over: flash the winner's half, then reset --- */
            if (p1 >= WIN_PTS || p2 >= WIN_PTS) {
                draw_score(p1, p2);
                int wx = (p1 >= WIN_PTS) ? 0 : SCR_W / 2;
                for (int flash = 0; flash < 6; flash++) {
                    fill_rect(wx, TOP, SCR_W / 2, SCR_H - TOP, (flash & 1) ? 0 : 180);
                    for (volatile int d = 0; d < DELAY * 8; d++) { }
                }
                p1 = 0; p2 = 0;
                fill_rect(0, TOP, SCR_W, SCR_H - TOP, 0);
                lp = rp = (SCR_H - PAD_H) / 2;
            }
        }

        bxp = bx >> FP; byp = by >> FP;

        /* --- render: erase old / redraw, back to back (no flicker) --- */
        fill_rect(1, plp, PAD_W, PAD_H, 0);
        fill_rect(1, lp, PAD_W, PAD_H, SH_PADDLE);
        fill_rect(SCR_W - 1 - PAD_W, prp, PAD_W, PAD_H, 0);
        fill_rect(SCR_W - 1 - PAD_W, rp, PAD_W, PAD_H, SH_PADDLE);

        fill_rect(pbxp, pbyp, BALL, BALL, 0);
        if (pbxp >= 30 && pbxp <= 33) draw_net();   /* repair net if ball crossed it */
        fill_rect(bxp, byp, BALL, BALL, SH_BALL);

        if (p1 != pp1 || p2 != pp2) {
            draw_score(p1, p2);
            pp1 = p1; pp2 = p2;
        }

        plp = lp; prp = rp; pbxp = bxp; pbyp = byp;

        for (volatile int d = 0; d < DELAY; d++) { }
    }
}
