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
#define STEP0   0.3f                      // stride phase offset, radians

// runner's beats, seconds into the cycle
#define GO      1.0f // stops watching, runs
#define LEAP    5.0f // reaches the far edge
#define GONE    5.8f // dropped out of sight

// pursuer's beats
#define TOP     3.0f // reaches the roof edge
#define OVER    3.3f // tipped over onto the roof
#define HALT    6.5f // stops at the far edge

void easterEgg(void) {
    float u = wrap(t, CYCLE), s;
    glPushMatrix(); // runner
    if (u < GO) { // watching from the edge
        glTranslatef(FRONT_X, EGG_TOP, LANE);
        glRotatef(90, 0, 1, 0);
        runner(TRINITY, 0);
    } else if (u < LEAP) { // runs the roof
        s = (u - GO)/(LEAP - GO);
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, STRIDE*u + STEP0);
    } else if (u < GONE) { // leaps off, drops out of sight
        s = (u - LEAP)/(GONE - LEAP);
        glTranslatef(BACK_X - 6*s, EGG_TOP + 4*s - 7*s*s, LANE); // 6 m out, 4 m up, falling
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, PI/2); // legs split
    }
    glPopMatrix();
    glPushMatrix(); // pursuer
    if (u < TOP) { // up the glass, the same running pose turned on its side
        glTranslatef(FACE_X, EGG_TOP - CLIMB*(1 - u/TOP), LANE);
        glRotatef(-90, 0, 0, 1); // his up is out of the wall
        glRotatef(-90, 0, 1, 0); // his front is up
        runner(CHASER, 1.4f*STRIDE*u + STEP0); // quicker steps on the wall
    } else if (u < OVER) { // tips over onto the roof
        s = (u - TOP)/(OVER - TOP);
        glTranslatef(FACE_X - 1.5f*s, EGG_TOP + 0.3f*sinf(PI*s), LANE);
        glRotatef(-90*(1 - s), 0, 0, 1);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.4f*STRIDE*u + STEP0);
    } else if (u < HALT) { // chases
        s = (u - OVER)/(HALT - OVER);
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.12f*STRIDE*u + STEP0); // a bit quicker, closing in
    } else { // stops at the edge
        glTranslatef(BACK_X, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 0);
    }
    glPopMatrix();
}
