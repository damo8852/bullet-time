// rain: streaks over the roof and down to the street, splash rings on the roof.
// worked out from the scene clock, not stepped, so it hangs in bullet time and rises on rewind
#include "bullet.h"

int raining = 0; // n toggles

#define DROPS 6000
#define TOP   25.0f  // start height
#define SPAN  30.0f  // half width of the rain square
#define SPEED 9.0f   // metres per scene second
#define STREAK 0.7f  // streak length, reads as motion blur
#define WIND  0.12f  // drift per metre of fall
#define SPLASH 0.25f // ring lifetime

// repeatable random 0..1 (same drops every frame, no stored state)
static float rnd(unsigned *seed) {
    *seed = *seed*1103515245u + 12345u;
    return (*seed >> 16 & 0x7fff)/32767.0f;
}

void rain(void) {
    unsigned seed = 7;
    int i, k;
    float in = ROOF - WALL; // inside the parapet drops land on the roof
    if (!raining) return;
    glDisable(GL_LIGHTING);
    plain(1);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(0);
    glLineWidth(1.5f);
    for (i = 0; i < DROPS; i++) {
        float x = SPAN*(2*rnd(&seed) - 1), z = SPAN*(2*rnd(&seed) - 1), off = rnd(&seed);
        int roof = fabsf(x) < in && fabsf(z) < in;
        float floorY = roof ? 0 : -40, cycle = (TOP - floorY)/SPEED;   // seconds to fall
        float u = fmodf(t + off*cycle, cycle), y = TOP - SPEED*u;     // time since it set off
        float dx = WIND*(TOP - y);
        glBegin(GL_LINES); // streak, fading to its tail
        glColor4f(0.85f, 0.95f, 0.9f, 0.7f);
        glVertex3f(x + dx, y, z);
        glColor4f(0.8f, 0.9f, 0.85f, 0);
        glVertex3f(x + dx - WIND*STREAK, y + STREAK, z);
        glEnd();
        if (roof && u < SPLASH) { // last drop just landed: spreading ring
            float r = 0.03f + 0.5f*u, a = 0.75f*(1 - u/SPLASH), sx = x + WIND*TOP;
            glColor4f(0.85f, 0.95f, 0.9f, a);
            glBegin(GL_LINE_LOOP);
            for (k = 0; k < 10; k++)
                glVertex3f(sx + r*cosf(2*PI*k/10), 0.01f, z + r*sinf(2*PI*k/10));
            glEnd();
        }
    }
    glLineWidth(1);
    glDepthMask(1);
    glDisable(GL_BLEND);
    plain(0);
    glEnable(GL_LIGHTING);
}
