// shots: bullets with see-through ripple trails, muzzle flash, casings.
// all from the scene clock, so it plays the same forwards, slowed or rewound
#include "bullet.h"

const float shotT[NSHOTS] = { DODGE, DODGE + 0.45f, DODGE + 0.9f, DODGE + 1.35f };
static const float miss[NSHOTS][2] = { {0,0}, {0.08f,-0.1f}, {-0.05f,0.12f}, {0.12f,0.05f} }; // off the chest: up, sideways

#define BULLET 4.0f  // metres per scene second, slowed right down so you can see them
#define FLASH  0.07f // flash lifetime
#define GRAV   4.0f  // casing gravity, slowed like the bullets
#define RING   0.12f // ripple spacing along the path
#define LIFE   1.6f  // ripple fade time

static float view[16];                        // camera matrix this frame
static float muzzle[3] = { -5.2f, 1.5f, 0.2f }; // gun now, world coords
static float rest[3] = { -5.2f, 1.5f, 0.2f };   // gun held steady before the first shot

// save camera matrix, right after gluLookAt
void saveView(void) {
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
}

// gun reports its muzzle (own coords), camera undone to get world coords, so bullets start at the real gun
void markMuzzle(float x, float y, float z) {
    float m[16], e[3];
    int i;
    if (shadowing) return; // flattened copy isn't the real gun
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    for (i = 0; i < 3; i++) // eye coords minus camera translation
        e[i] = m[i]*x + m[4+i]*y + m[8+i]*z + m[12+i] - view[12+i];
    for (i = 0; i < 3; i++) // rotation inverse = transpose
        muzzle[i] = view[i*4]*e[0] + view[i*4+1]*e[1] + view[i*4+2]*e[2];
    if (t > shotT[0] - 0.3f && t < shotT[0]) // gun up and steady: bullets start here
        for (i = 0; i < 3; i++) rest[i] = muzzle[i];
}

// a = (x,y,z) normalised
static void unit(float *a, float x, float y, float z) {
    float l = sqrtf(x*x + y*y + z*z);
    a[0] = x/l; a[1] = y/l; a[2] = z/l;
}

// shot i direction (at the chest, a little off) and two unit vectors square to it
static void aimOf(int i, float *d, float *u, float *v) {
    unit(d, 4 - rest[0], 1.35f + miss[i][0] - rest[1], miss[i][1] - rest[2]);
    unit(u, -d[2], 0, d[0]);              // d x up: sideways
    unit(v, u[1]*d[2] - u[2]*d[1], u[2]*d[0] - u[0]*d[2], u[0]*d[1] - u[1]*d[0]); // u x d: roughly up
}

// orange point light at the muzzle during a shot, lights the shooter and roof
void muzzleLight(void) {
    int i;
    for (i = 0; i < NSHOTS; i++) {
        float dt = t - shotT[i];
        if (dt >= 0 && dt < 2*FLASH) {
            float s = 1 - dt/(2*FLASH);
            GLfloat pos[] = { muzzle[0], muzzle[1], muzzle[2], 1 }, c[] = { 3*s, 2*s, 0.6f*s, 1 };
            glLightfv(GL_LIGHT3, GL_POSITION, pos);
            glLightfv(GL_LIGHT3, GL_DIFFUSE, c);
            glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, 1);
            glEnable(GL_LIGHT3);
            return;
        }
    }
    glDisable(GL_LIGHT3);
}

// casing for shot i: thrown right, tumbling, then flat on the roof (closed-form fall, works on rewind)
static void casing(int i, float dt) {
    float d[3], u[3], v[3], p[3], vel[3], land, spin;
    int k;
    aimOf(i, d, u, v);
    for (k = 0; k < 3; k++) {
        p[k] = rest[k] - 0.12f*d[k];                    // ejection port
        vel[k] = -0.4f*d[k] + 1.2f*u[k] + (k == 1)*1.6f; // back, right, up
    }
    land = (vel[1] + sqrtf(vel[1]*vel[1] + 2*GRAV*(p[1] - 0.01f)))/GRAV; // time to hit the roof
    spin = 900*dt;
    if (dt > land) { // landed: stop, lie flat
        dt = land;
        spin = 180*roundf(900*land/180);
    }
    glPushMatrix();
    glTranslatef(p[0] + vel[0]*dt, p[1] + vel[1]*dt - GRAV*dt*dt/2, p[2] + vel[2]*dt);
    glRotatef(spin, u[0], u[1], u[2]); // tumble
    glRotatef(90, d[1]*u[2] - d[2]*u[1], d[2]*u[0] - d[0]*u[2], d[0]*u[1] - d[1]*u[0]); // along the barrel
    glTranslatef(0, -0.01f, 0); // spin about its middle
    cylinder(0.0045f, 0.019f, 8);
    glPopMatrix();
}

// ring round c, square to the path, wobbling with age
static void ripple(const float *c, const float *u, const float *v, float r, float age, float alpha) {
    int i, n = 24;
    glBegin(GL_QUAD_STRIP); // thin band
    for (i = 0; i <= n; i++) {
        float a = 2*PI*i/n, w = r*(1 + 0.12f*sinf(5*a + 18*age)); // wobble
        float ca = cosf(a), sa = sinf(a);
        glColor4f(0.85f, 1, 0.9f, 0);
        glVertex3f(c[0] + 0.75f*w*(ca*u[0] + sa*v[0]), c[1] + 0.75f*w*(ca*u[1] + sa*v[1]), c[2] + 0.75f*w*(ca*u[2] + sa*v[2]));
        glColor4f(0.85f, 1, 0.9f, alpha); // bright outer edge, fading in
        glVertex3f(c[0] + w*(ca*u[0] + sa*v[0]), c[1] + w*(ca*u[1] + sa*v[1]), c[2] + w*(ca*u[2] + sa*v[2]));
    }
    glEnd();
}

// bullet i position in p, 0 if not flying (cinematic camera rides alongside)
int bulletAt(int i, float *p) {
    float dt = t - shotT[i], d[3], u[3], v[3];
    int k;
    if (dt < 0) return 0;
    aimOf(i, d, u, v);
    if (BULLET*dt >= (ROOF - WALL - rest[0])/d[0]) return 0; // stopped at the parapet
    for (k = 0; k < 3; k++) p[k] = rest[k] + d[k]*BULLET*dt;
    return 1;
}

// every shot so far: bullet, trail, flash, casing
void shots(void) {
    int i, k;
    glDisable(GL_TEXTURE_2D);

    // solid parts first
    for (i = 0; i < NSHOTS; i++) {
        float dt = t - shotT[i], d[3], u[3], v[3], stop;
        if (dt < 0) continue; // not fired yet
        aimOf(i, d, u, v);
        colour(0.75f, 0.55f, 0.2f); // brass
        shine(0.7f, 60);
        casing(i, dt);
        stop = (ROOF - WALL - rest[0])/d[0]; // stops at the parapet
        if (BULLET*dt < stop) {
            float p[3];
            for (k = 0; k < 3; k++) p[k] = rest[k] + d[k]*BULLET*dt;
            colour(0.72f, 0.42f, 0.2f); // copper jacket
            bar(p[0] - 0.035f*d[0], p[1] - 0.035f*d[1], p[2] - 0.035f*d[2], p[0], p[1], p[2], 0.0065f);
            blob(p[0], p[1], p[2], 0.0065f, 0.0065f, 0.0065f); // nose
        }
    }
    shine(0, 1);

    // see-through parts last: unlit, blended, no depth writes so they don't hide each other
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(0);
    for (i = 0; i < NSHOTS; i++) {
        float dt = t - shotT[i], d[3], u[3], v[3], stop, gone, s;
        if (dt < 0) continue;
        aimOf(i, d, u, v);
        stop = (ROOF - WALL - rest[0])/d[0];
        gone = fminf(BULLET*dt, stop); // distance travelled
        for (s = RING; s < gone; s += RING) { // a ripple at each step behind it
            float age = dt - s/BULLET, c[3];
            if (age > LIFE) continue;
            for (k = 0; k < 3; k++) c[k] = rest[k] + d[k]*s;
            ripple(c, u, v, 0.012f + 0.09f*age, age, 0.45f*(1 - age/LIFE)*fminf(1, s/0.4f));
        }
        if (dt < FLASH) { // flash: core and burst, additive like light
            float f = 1 - dt/FLASH, *m = muzzle;
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glColor4f(1, 0.9f, 0.6f, f);
            blob(m[0] + 0.05f*d[0], m[1] + 0.05f*d[1], m[2] + 0.05f*d[2], 0.05f*f, 0.05f*f, 0.05f*f);
            glColor4f(1, 0.55f, 0.15f, 0.7f*f);
            blob(m[0] + 0.12f*d[0], m[1] + 0.12f*d[1], m[2] + 0.12f*d[2], 0.11f*f, 0.07f*f, 0.07f*f);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
    }
    glDepthMask(1);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    noTint();
    glEnable(GL_TEXTURE_2D);
}
