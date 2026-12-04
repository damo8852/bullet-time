// pigeons: a small flock on the roof and the parapet, pecking and looking about, until the first shot
// startles them into the air and they scatter out over the city. All worked out from the scene clock,
// so in bullet time they burst up in slow motion, and on rewind they fly back down and settle
#include "bullet.h"

#define LEDGE (ROOF - WALL/2) // middle of the parapet top
#define SPOOK 0.25f           // the last of them is off this long after the shot
#define FLY   7.0f            // flying speed, metres per second
#define BEAT  28.0f           // wingbeat, radians per second: about 4.5 beats a second

// where each one stands: x, height (roof floor or parapet top), z, and which way it faces in degrees
static const float flock[][4] = {
    { 2.0f, 0, -4.0f, 30 },   { 1.3f, 0, -4.7f, 160 }, { 2.6f, 0, -5.1f, -70 }, // pecking on the roof
    { -3.2f, 0, 3.2f, 100 },  { -2.5f, 0, 4.0f, -20 },
    { 6.0f, 0, 4.0f, 200 },
    { LEDGE, PARA, 5.0f, 0 }, { LEDGE, PARA, 5.8f, 180 },                       // along the parapets
    { -4.0f, PARA, -LEDGE, 90 }, { 8.5f, PARA, LEDGE, -90 },
};
#define N (int)(sizeof flock / sizeof flock[0])

// small repeatable random number from i and k, 0 to 1
static float hash(int i, int k) {
    unsigned h = i*374761393u + k*668265263u;
    h = (h ^ (h >> 13))*1274126177u;
    return (h & 0xffff)/65535.0f;
}

// one wing from the shoulder out along +x (side), flat, tapering to the tip, a little swept back
static void wing(int s) {
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(0, 0, 0.06f);
    glVertex3f(s*0.3f, 0, -0.02f);
    glVertex3f(s*0.3f, 0, -0.08f);
    glVertex3f(0, 0, -0.08f);
    glEnd();
}

// pigeon standing on the origin facing +z. peck tips the head down (degrees), flap is the wing angle in
// flight (degrees up), or the wings lie folded on its back if it's on the ground
static void pigeon(float peck, float flap, int flying) {
    int s;
    colour(0.44f, 0.47f, 0.53f); // blue-grey
    shine(0.15f, 20);
    blob(0, 0.12f, -0.01f, 0.065f, 0.065f, 0.13f); // body
    blob(0, 0.13f, 0.05f, 0.07f, 0.075f, 0.08f);   // puffed-out breast
    box(-0.04f, 0.1f, -0.25f, 0.04f, 0.115f, -0.1f, 1); // tail
    colour(0.2f, 0.2f, 0.24f);
    box(-0.041f, 0.099f, -0.25f, 0.041f, 0.116f, -0.22f, 1); // dark band on the tail tip
    glPushMatrix(); // neck and head, tipping forward from the base of the neck to peck
    glTranslatef(0, 0.16f, 0.07f);
    glRotatef(peck, 1, 0, 0);
    colour(0.25f, 0.42f, 0.37f); // green and purple sheen on the neck
    shine(0.8f, 40);
    blob(0, 0.03f, 0.02f, 0.042f, 0.05f, 0.042f);
    colour(0.38f, 0.4f, 0.46f);
    shine(0.15f, 20);
    blob(0, 0.07f, 0.04f, 0.033f, 0.032f, 0.036f); // head
    colour(0.15f, 0.13f, 0.12f);
    blob(0, 0.065f, 0.085f, 0.008f, 0.007f, 0.02f); // beak
    colour(0.9f, 0.45f, 0.1f);
    for (s = -1; s <= 1; s += 2) blob(s*0.025f, 0.078f, 0.055f, 0.006f, 0.006f, 0.006f); // orange eyes
    glPopMatrix();
    colour(0.48f, 0.51f, 0.57f); // wings, a shade lighter
    if (!flying) {
        for (s = -1; s <= 1; s += 2) blob(s*0.05f, 0.14f, -0.05f, 0.03f, 0.04f, 0.12f); // folded
        colour(0.75f, 0.35f, 0.35f); // pink legs
        for (s = -1; s <= 1; s += 2) bar(s*0.025f, 0.08f, 0, s*0.025f, 0, 0.01f, 0.006f);
        return;
    }
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1); // see the undersides of the wings
    for (s = -1; s <= 1; s += 2) {
        glPushMatrix();
        glTranslatef(s*0.04f, 0.15f, 0.02f); // shoulder
        glRotatef(s*flap, 0, 0, 1);          // up and down
        wing(s);
        glPopMatrix();
    }
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
}

void pigeons(void) {
    int i;
    plain(1);
    for (i = 0; i < N; i++) {
        const float *f = flock[i];
        float off = DODGE + SPOOK*hash(i, 1), s = t - off; // seconds since this one took off
        glPushMatrix(); // save current transform
        if (s < 0) { // on the ground: pecks now and then, turns its head about
            float peck = sinf(2.3f*t + 7*hash(i, 2)), look = 25*sinf(0.8f*t + 9*hash(i, 3));
            glTranslatef(f[0], f[1], f[2]);
            glRotatef(f[3] + look, 0, 1, 0);
            pigeon(peck > 0.6f ? 110*(peck - 0.6f) : 0, 0, 0);
        } else { // away: out from the middle of the roof and up, climbing steeply off the roof then levelling
            float a = atan2f(f[2], f[0]) + 1.2f*(hash(i, 4) - 0.5f); // outward, give or take
            float d = FLY*s*(0.8f + 0.4f*hash(i, 5)), up = 5*(1 - expf(-1.5f*s)) + 0.6f*s;
            glTranslatef(f[0] + d*cosf(a), f[1] + up, f[2] + d*sinf(a));
            glRotatef(90 - a*180/PI, 0, 1, 0);           // face the way it's going
            glRotatef(-22*expf(-2*s) - 4, 1, 0, 0);       // nose up on take-off
            glRotatef(12*sinf(1.7f*s + 5*hash(i, 6)), 0, 0, 1); // banking
            pigeon(0, 55*sinf(BEAT*s + 6*hash(i, 7)), 1);
        }
        glPopMatrix(); // restore transform
    }
    shine(0, 1);
    noTint();
    plain(0);
}
