// code vision: the glyph sheet projected onto every surface and scrolling down, plus columns of code
// falling through the air around the roof. Everything moves with the scene clock, so it slows in bullet time
#include "bullet.h"

#define SHEET 0.5f // metres per glyph sheet on surfaces: 16 glyphs across, so 3 cm glyphs
#define FALL  0.7f // how fast code falls, metres per scene second
#define NCOL  300  // falling strips
#define WIDE  4    // glyph columns side by side in each strip

// turn the projected code on or off. Call straight after placing the camera:
// eye-linear planes given now stay fixed in the world, so the code doesn't swim as the camera moves
void codeSurfaces(void) {
    GLfloat s[] = { 1/SHEET, 0, 0.6f/SHEET, 0 }, tp[] = { 0, 1/SHEET, 0.6f/SHEET, 0 }; // z leans in so floors get code too
    GLfloat amb[] = { codeVision ? 0.2f : 0.07f, codeVision ? 0.2f : 0.11f, codeVision ? 0.2f : 0.07f, 1 };
    GLfloat black[] = { 0, 0, 0, 1 }, sky[] = { 0.56f, 0.67f, 0.56f, 1 };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb); // brighter in code vision so shadowed sides still read
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, codeVision ? GL_ADD : GL_MODULATE); // code glows on top of the shading
    glFogfv(GL_FOG_COLOR, codeVision ? black : sky); // city fades into the dark
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    if (codeVision) glTranslatef(0, FALL/SHEET*t, 0); // slide the sheet down
    glMatrixMode(GL_MODELVIEW);
    if (!codeVision) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        return;
    }
    use(CODE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -1.5f); // stay sharp further off: tiny glyphs, not a green haze
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, s);
    glTexGenfv(GL_T, GL_EYE_PLANE, tp);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
}

// small repeatable random numbers, 0 to 1
static float rnd(unsigned *seed) {
    *seed = *seed*1103515245u + 12345u;
    return (*seed >> 16 & 0x7fff)/32767.0f;
}

// columns of glyphs falling through the air, glowing: two crossed strips each, so they read from any side
void codeRain(void) {
    unsigned seed = 99;
    int i, k;
    if (!codeVision) return;
    glDisable(GL_TEXTURE_GEN_S); // columns carry their own texture coordinates
    glDisable(GL_TEXTURE_GEN_T);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE); // glow: add light, black stays see-through
    glDepthMask(0);
    use(CODE);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // glyphs as they are, not added to the colour
    glColor3f(0.8f, 0.8f, 0.8f);
    glBegin(GL_QUADS);
    for (i = 0; i < NCOL; i++) {
        int inner = i < 50; // a few fall right through the roof among the figures
        float a = 2*PI*rnd(&seed), r = inner ? 4 + 9*rnd(&seed) : 18 + 55*rnd(&seed);
        float x = r*cosf(a), z = r*sinf(a), w = inner ? 0.12f : 0.3f + 0.4f*rnd(&seed), g = w/WIDE; // g: glyph size
        float y0 = inner ? 0 : -40 + 20*rnd(&seed), y1 = inner ? 8 + 8*rnd(&seed) : y0 + 30 + 45*rnd(&seed);
        float s0 = (int)((17 - WIDE)*rnd(&seed))/16.0f, s1 = s0 + WIDE/16.0f; // a few columns of the sheet
        float t0 = FALL/(16*g)*(1 + 2*rnd(&seed))*t + rnd(&seed), t1 = t0 + (y1 - y0)/g/16; // square glyphs, own speed
        for (k = 0; k < 2; k++) { // along x, then along z
            float dx = k ? 0 : w/2, dz = k ? w/2 : 0;
            glTexCoord2f(s0, t0); glVertex3f(x - dx, y0, z - dz);
            glTexCoord2f(s1, t0); glVertex3f(x + dx, y0, z + dz);
            glTexCoord2f(s1, t1); glVertex3f(x + dx, y1, z + dz);
            glTexCoord2f(s0, t1); glVertex3f(x - dx, y1, z - dz);
        }
    }
    glEnd();
    glDepthMask(1);
    glDisable(GL_BLEND);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
    glEnable(GL_FOG);
    glEnable(GL_LIGHTING);
}
