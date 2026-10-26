// generates the scene textures as 128x128 24-bit BMPs (all tileable)
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#define N 128
static unsigned char img[N][N][3];

static float hash(int x, int y, int p) {
    unsigned h;
    x = (x % p + p) % p; y = (y % p + p) % p;
    h = x*374761393u + y*668265263u + p*2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
// tileable value noise with p cells across the image
static float vnoise(float x, float y, int p) {
    float fx = x*p/N, fy = y*p/N;
    int ix = (int)floorf(fx), iy = (int)floorf(fy);
    float tx = fx - ix, ty = fy - iy;
    tx = tx*tx*(3-2*tx); ty = ty*ty*(3-2*ty);
    float a = hash(ix,iy,p), b = hash(ix+1,iy,p), c = hash(ix,iy+1,p), d = hash(ix+1,iy+1,p);
    return (a + (b-a)*tx) + ((c + (d-c)*tx) - (a + (b-a)*tx))*ty;
}
static float fbm(float x, float y, int p) {
    return 0.5f*vnoise(x,y,p) + 0.25f*vnoise(x,y,2*p) + 0.125f*vnoise(x,y,4*p) + 0.125f*vnoise(x,y,8*p);
}
static void put(int x, int y, float r, float g, float b) {
    float c[3] = { r, g, b };
    int i;
    for (i = 0; i < 3; i++) img[y][x][i] = c[i] < 0 ? 0 : c[i] > 255 ? 255 : (unsigned char)c[i];
}
static void save(const char *name) {
    unsigned char h[54] = { 'B','M' };
    int size = 54 + N*N*3, x, y;
    FILE *f = fopen(name, "wb");
    h[2] = size; h[3] = size >> 8; h[4] = size >> 16;
    h[10] = 54; h[14] = 40;
    h[18] = N; h[22] = N; h[26] = 1; h[28] = 24;
    fwrite(h, 1, 54, f);
    for (y = 0; y < N; y++)
        for (x = 0; x < N; x++) { fputc(img[y][x][2], f); fputc(img[y][x][1], f); fputc(img[y][x][0], f); }
    fclose(f);
}

int main(void) {
    int x, y;

    // tar roof with gravel specks
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        float n = 40*fbm(x, y, 4), s = hash(x, y, N);
        float g = s > 0.88f ? 45*(s - 0.88f)/0.12f : 0;
        put(x, y, 48+n+g, 47+n+g, 45+n+g);
    }
    save("roof.bmp");

    // concrete with a slab joint at the edge
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        float n = 50*fbm(x, y, 8) + 12*hash(x, y, N);
        if (x < 2 || y < 2) put(x, y, 85, 85, 82);
        else put(x, y, 120+n, 120+n, 115+n);
    }
    save("concrete.bmp");

    // dirty bricks 32x16, every other row shifted
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        int row = y/16, bx = (x + (row%2)*16) % N, col = bx/32;
        float v = 30*hash(col, row, 64) - 15, n = 30*fbm(x, y, 16) - 15, d = 40*fbm(x, y, 2);
        if (y%16 < 2 || bx%32 < 2) put(x, y, 100+n-d/2, 97+n-d/2, 92+n-d/2);
        else put(x, y, 115+v+n-d, 58+v/2+n-d/2, 45+v/3+n-d/2);
    }
    save("brick.bmp");

    // dark brushed metal
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        float v = 120 + 60*vnoise(x, y*16, 64) + 30*fbm(x, y, 4);
        put(x, y, v, v, v*1.03f);
    }
    save("metal.bmp");

    // horizontal louvre slats, 8 per tile
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        float n = 20*fbm(x, y, 8), v = 150 - 70*(y%16)/16.0f;
        if (y%16 < 2) v = 35;
        put(x, y, v+n, v+n, v*0.95f+n);
    }
    save("louver.bmp");

    // weathered wood staves, 8 per tile, grain running up
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) {
        float v = 25*hash(x/16, 0, 8) - 12, g = 30*vnoise(x*8, y, 8) + 15*fbm(x, y, 4);
        if (x%16 < 1) put(x, y, 35, 28, 22);
        else put(x, y, 95+v+g, 72+v+g*0.8f, 52+v+g*0.6f);
    }
    save("wood.bmp");
    return 0;
}
