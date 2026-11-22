/* First-person raycaster for the RV32I emulator (Wolfenstein-style).
 *
 *   W / S (or UP / DOWN) = move forward / back
 *   LEFT / RIGHT         = turn
 *   A / D                = strafe left / right
 *
 * Renders a 64x48 view by casting one ray per column pair (DDA) and drawing a
 * vertical wall slice sized by distance. Framebuffer bytes are luminance
 * (0-255), so walls are solid gray shaded by distance.
 *
 * Needs software float/multiply/divide -> build links libgcc.
 */

#define SW 64
#define SH 48

static volatile unsigned char *const FB   = (volatile unsigned char *)0x87FFF400;
static volatile unsigned char *const KEYS = (volatile unsigned char *)0x10000000;

#define K_W     0x80
#define K_S     0x40
#define K_A     0x20
#define K_D     0x10
#define K_UP    0x08
#define K_DOWN  0x04
#define K_LEFT  0x02
#define K_RIGHT 0x01

#define MW 16
#define MH 16
static const unsigned char MAP[MH][MW] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,2,2,2,2,0,0,0,0,0,0,0,1},
    {1,0,0,0,2,0,0,2,0,0,0,0,0,0,0,1},
    {1,0,0,0,2,0,0,2,0,0,0,0,0,0,0,1},
    {1,0,0,0,2,2,0,2,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,2,2,2,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,2,0,0,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,2,0,0,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,2,2,2,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

static float absf(float v) { return v < 0.0f ? -v : v; }

static int wall_at(int x, int y) {
    if (x < 0 || y < 0 || x >= MW || y >= MH) return 1;
    return MAP[y][x];
}

void main(void) {
    float posX = 3.5f, posY = 3.5f;
    float dirX = 1.0f, dirY = 0.0f;
    float planeX = 0.0f, planeY = 0.66f;

    const float RC = 0.991562f, RS = 0.129634f;  /* cos/sin of ~0.13 rad */
    const float MV = 0.13f;

    /* Vertical gradient for floor/ceiling: darkest at the horizon (fakes
       distance), lighter toward the screen edges. Integer math only. */
    unsigned char row_shade[SH];
    for (int y = 0; y < SH / 2; y++)          /* ceiling rows 0..23  */
        row_shade[y] = (unsigned char)(4 + (SH / 2 - 1 - y) / 2);
    for (int y = SH / 2; y < SH; y++)         /* floor rows 24..47   */
        row_shade[y] = (unsigned char)(8 + (y - SH / 2));

    for (;;) {
        unsigned char k = *KEYS;

        if (k & (K_W | K_UP)) {   /* forward */
            float nx = posX + dirX * MV, ny = posY + dirY * MV;
            if (!wall_at((int)nx, (int)posY)) posX = nx;
            if (!wall_at((int)posX, (int)ny)) posY = ny;
        }
        if (k & (K_S | K_DOWN)) { /* back */
            float nx = posX - dirX * MV, ny = posY - dirY * MV;
            if (!wall_at((int)nx, (int)posY)) posX = nx;
            if (!wall_at((int)posX, (int)ny)) posY = ny;
        }
        if (k & K_D) {            /* strafe right: perpendicular of dir */
            float nx = posX - dirY * MV, ny = posY + dirX * MV;
            if (!wall_at((int)nx, (int)posY)) posX = nx;
            if (!wall_at((int)posX, (int)ny)) posY = ny;
        }
        if (k & K_A) {            /* strafe left */
            float nx = posX + dirY * MV, ny = posY - dirX * MV;
            if (!wall_at((int)nx, (int)posY)) posX = nx;
            if (!wall_at((int)posX, (int)ny)) posY = ny;
        }
        if (k & K_RIGHT) {        /* turn right (clockwise, y-down coords) */
            float ox = dirX;   dirX   = dirX * RC - dirY * RS;   dirY   = ox * RS + dirY * RC;
            float op = planeX; planeX = planeX * RC - planeY * RS; planeY = op * RS + planeY * RC;
        }
        if (k & K_LEFT) {         /* turn left (counter-clockwise) */
            float ox = dirX;   dirX   = dirX * RC + dirY * RS;   dirY   = -ox * RS + dirY * RC;
            float op = planeX; planeX = planeX * RC + planeY * RS; planeY = -op * RS + planeY * RC;
        }

        for (int x = 0; x < SW; x += 2) {  /* 2px-wide slices: halve the ray work */
            float cameraX = 2.0f * x / SW - 1.0f;
            float rayX = dirX + planeX * cameraX;
            float rayY = dirY + planeY * cameraX;

            int mapX = (int)posX, mapY = (int)posY;
            float deltaX = (rayX == 0.0f) ? 1e30f : absf(1.0f / rayX);
            float deltaY = (rayY == 0.0f) ? 1e30f : absf(1.0f / rayY);

            int stepX, stepY;
            float sideX, sideY;
            if (rayX < 0) { stepX = -1; sideX = (posX - mapX) * deltaX; }
            else          { stepX =  1; sideX = (mapX + 1.0f - posX) * deltaX; }
            if (rayY < 0) { stepY = -1; sideY = (posY - mapY) * deltaY; }
            else          { stepY =  1; sideY = (mapY + 1.0f - posY) * deltaY; }

            int hit = 0, side = 0, guard = 0;
            while (!hit && guard++ < 64) {
                if (sideX < sideY) { sideX += deltaX; mapX += stepX; side = 0; }
                else               { sideY += deltaY; mapY += stepY; side = 1; }
                if (wall_at(mapX, mapY)) hit = 1;
            }

            float perp = (side == 0) ? (mapX - posX + (1 - stepX) * 0.5f) / rayX
                                     : (mapY - posY + (1 - stepY) * 0.5f) / rayY;
            if (perp < 0.1f) perp = 0.1f;

            int lineH = (int)(SH / perp);
            int y0 = SH / 2 - lineH / 2; if (y0 < 0) y0 = 0;
            int y1 = SH / 2 + lineH / 2; if (y1 > SH) y1 = SH;

            /* Solid wall shade: bright up close, fading with distance;
               N/S faces darker than E/W faces; inner walls (type 2) brighter
               than the outer border (type 1) so the maze reads clearly. */
            float bf = 1.0f - perp / 13.0f;
            if (bf < 0.0f) bf = 0.0f;
            if (side == 1) bf *= 0.62f;
            int wtype = wall_at(mapX, mapY);
            int base = (wtype == 2) ? 80 : 45;
            unsigned char wall = (unsigned char)(base + bf * (255 - base - 10));

            for (int y = 0; y < SH; y++) {
                unsigned char v;
                if (y < y0)       v = row_shade[y];
                else if (y < y1)  v = wall;
                else              v = row_shade[y];
                FB[y * SW + x] = v;
                FB[y * SW + x + 1] = v;
            }
        }
    }
}
