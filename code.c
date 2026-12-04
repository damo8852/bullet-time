// code vision: glyph sheet projected on every surface, scrolling, and falling columns of code.
// moves with the scene clock, so it slows in bullet time
#include "bullet.h"

#define SHEET 0.5f // metres per sheet, 16 glyphs across: 3 cm glyphs
#define FALL  0.7f // fall speed, metres per scene second
#define NCOL  300  // falling strips
#define WIDE  4    // glyph columns per strip

// projected code on/off. eye-linear texgen set right after the camera, so the planes stay fixed
// in the world and the code doesn't swim (and no texture coords needed on every model)
void codeSurfaces(void) {
    GLfloat s[] = { 1/SHEET, 0, 0.6f/SHEET, 0 }, tp[] = { 0, 1/SHEET, 0.6f/SHEET, 0 }; // z leans in, floors get code too
    GLfloat amb[] = { codeVision ? 0.2f : 0.07f, codeVision ? 0.2f : 0.11f, codeVision ? 0.2f : 0.07f, 1 };
    GLfloat black[] = { 0, 0, 0, 1 }, sky[] = { 0.56f, 0.67f, 0.56f, 1 };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb); // brighter, shadowed sides still read
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, codeVision ? GL_ADD : GL_MODULATE); // code glows over shading
    glFogfv(GL_FOG_COLOR, codeVision ? black : sky); // city fades to dark
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    if (codeVision) glTranslatef(0, FALL/SHEET*t, 0); // slide sheet down
    glMatrixMode(GL_MODELVIEW);
    if (!codeVision) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        return;
    }
    use(CODE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -1.5f); // sharp further off, glyphs not green haze
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, s);
    glTexGenfv(GL_T, GL_EYE_PLANE, tp);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
}

// repeatable random 0..1
static float rnd(unsigned *seed) {
    *seed = *seed*1103515245u + 12345u;
    return (*seed >> 16 & 0x7fff)/32767.0f;
}

// glowing columns of glyphs, two crossed strips each (read from any side, cheaper than turning to the camera)
void codeRain(void) {
    unsigned seed = 99;
    int i, k;
    if (!codeVision) return;
    glDisable(GL_TEXTURE_GEN_S); // columns have their own coords
    glDisable(GL_TEXTURE_GEN_T);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE); // additive glow, black stays see-through
    glDepthMask(0);
    use(CODE);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor3f(0.8f, 0.8f, 0.8f);
    glBegin(GL_QUADS);
    for (i = 0; i < NCOL; i++) {
        int inner = i < 50; // a few through the roof among the figures
        float a = 2*PI*rnd(&seed), r = inner ? 4 + 9*rnd(&seed) : 18 + 55*rnd(&seed);
        float x = r*cosf(a), z = r*sinf(a), w = inner ? 0.12f : 0.3f + 0.4f*rnd(&seed), g = w/WIDE; // g: glyph size
        float y0 = inner ? 0 : -40 + 20*rnd(&seed), y1 = inner ? 8 + 8*rnd(&seed) : y0 + 30 + 45*rnd(&seed);
        float s0 = (int)((17 - WIDE)*rnd(&seed))/16.0f, s1 = s0 + WIDE/16.0f; // columns of the sheet
        float t0 = FALL/(16*g)*(1 + 2*rnd(&seed))*t + rnd(&seed), t1 = t0 + (y1 - y0)/g/16; // square glyphs, own speed
        for (k = 0; k < 2; k++) { // along x, then z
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
