// easter egg on the glass tower south-west: a runner watches a pursuer sprint up the wall,
// then runs the roof with him chasing and leaps off. every 8 s of scene time, so it slows in bullet time
#include "bullet.h"

#define CYCLE 8.0f
#define FRONT_X (EGG_X + EGG_HALF - 1.5f) // near edge, facing our roof
#define BACK_X  (EGG_X - EGG_HALF + 1)    // far edge
#define LANE    (EGG_Z + EGG_HALF - 2)    // running line, clear of the plant room
#define FACE_X  (EGG_X + EGG_HALF)        // wall he runs up
#define CLIMB   45.0f                     // climb in view
#define STRIDE  10.5f                     // radians/s, ~3.4 steps a second

// a mod b, 0..b even for negative a (rewind)
static float wrap(float a, float b) {
    return a - b*floorf(a/b);
}

void easterEgg(void) {
    float u = wrap(t, CYCLE), s;
    glPushMatrix(); // runner
    if (u < 1) { // watching from the edge
        glTranslatef(FRONT_X, EGG_TOP, LANE);
        glRotatef(90, 0, 1, 0);
        runner(TRINITY, 0);
    } else if (u < 5) { // runs the roof
        s = (u - 1)/4;
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, STRIDE*u + 0.3f);
    } else if (u < 5.8f) { // leaps off, drops out of sight
        s = (u - 5)/0.8f;
        glTranslatef(BACK_X - 6*s, EGG_TOP + 4*s - 7*s*s, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, PI/2); // legs split
    }
    glPopMatrix();
    glPushMatrix(); // pursuer
    if (u < 3) { // up the glass, the same running pose turned on its side
        glTranslatef(FACE_X, EGG_TOP - CLIMB*(1 - u/3), LANE);
        glRotatef(-90, 0, 0, 1); // his up is out of the wall
        glRotatef(-90, 0, 1, 0); // his front is up
        runner(CHASER, 1.4f*STRIDE*u + 0.3f);
    } else if (u < 3.3f) { // tips over onto the roof
        s = (u - 3)/0.3f;
        glTranslatef(FACE_X - 1.5f*s, EGG_TOP + 0.3f*sinf(PI*s), LANE);
        glRotatef(-90*(1 - s), 0, 0, 1);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.4f*STRIDE*u + 0.3f);
    } else if (u < 6.5f) { // chases
        s = (u - 3.3f)/3.2f;
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.12f*STRIDE*u + 0.3f);
    } else { // stops at the edge
        glTranslatef(BACK_X, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 0);
    }
    glPopMatrix();
}
