// easter egg: on the glass tower one block south-west, a runner watches from the edge of the roof as a
// pursuer sprints straight up the side of the building, then runs for it across the roof with him after
// her, and leaps off the far side. Plays every 8 seconds of the scene clock, so it slows in bullet time too
#include "bullet.h"

#define CYCLE 8.0f
#define FRONT_X (EGG_X + EGG_HALF - 1.5f) // near edge of the roof, the side facing our roof
#define BACK_X  (EGG_X - EGG_HALF + 1)    // far edge
#define LANE    (EGG_Z + EGG_HALF - 2)    // they run along this line, clear of the plant room
#define FACE_X  (EGG_X + EGG_HALF)        // face of the tower he runs up
#define CLIMB   45.0f                     // he comes up this far in view
#define STRIDE  10.5f                     // stride rate, radians per second: about 1.7 strides, 3.4 steps a second

// a - b*floor(a/b): 0..b even for negative a
static float wrap(float a, float b) {
    return a - b*floorf(a/b);
}

void easterEgg(void) {
    float u = wrap(t, CYCLE), s;
    glPushMatrix(); // the runner
    if (u < 1) { // at the edge, watching him come
        glTranslatef(FRONT_X, EGG_TOP, LANE);
        glRotatef(90, 0, 1, 0);
        runner(TRINITY, 0);
    } else if (u < 5) { // turns and runs the length of the roof
        s = (u - 1)/4;
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, STRIDE*u + 0.3f);
    } else if (u < 5.8f) { // leaps off the far side, out of sight below the edge
        s = (u - 5)/0.8f;
        glTranslatef(BACK_X - 6*s, EGG_TOP + 4*s - 7*s*s, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(TRINITY, PI/2); // legs split wide in the air
    }
    glPopMatrix();
    glPushMatrix(); // the pursuer
    if (u < 3) { // straight up the glass, feet on the wall, body sticking out of it
        glTranslatef(FACE_X, EGG_TOP - CLIMB*(1 - u/3), LANE);
        glRotatef(-90, 0, 0, 1); // his up is out of the wall
        glRotatef(-90, 0, 1, 0); // his front is up the wall
        runner(CHASER, 1.4f*STRIDE*u + 0.3f);
    } else if (u < 3.3f) { // tips over the edge onto the roof
        s = (u - 3)/0.3f;
        glTranslatef(FACE_X - 1.5f*s, EGG_TOP + 0.3f*sinf(PI*s), LANE);
        glRotatef(-90*(1 - s), 0, 0, 1);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.4f*STRIDE*u + 0.3f);
    } else if (u < 6.5f) { // after her
        s = (u - 3.3f)/3.2f;
        glTranslatef(FRONT_X + (BACK_X - FRONT_X)*s, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 1.12f*STRIDE*u + 0.3f);
    } else { // pulls up at the far edge
        glTranslatef(BACK_X, EGG_TOP, LANE);
        glRotatef(-90, 0, 1, 0);
        runner(CHASER, 0);
    }
    glPopMatrix();
}
