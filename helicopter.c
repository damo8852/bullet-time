// the helicopter hovering off the edge of the roof, rotors turning on the scene clock
#include "bullet.h"

#define SPIN 2000.0f // main rotor, degrees per scene second: a blur at full speed, a slow sweep in bullet time

// where the helicopter hangs now: a slow bob and drift, so it never sits dead still
void heliAt(float *p) {
    p[0] = HELI_X + 0.4f*sinf(0.7f*t);
    p[1] = HELI_Y + 0.3f*sinf(1.3f*t);
    p[2] = HELI_Z + 0.5f*sinf(0.5f*t);
}

// rotor with n blades of length len, spinning about its own y axis
static void rotor(int n, float len, float wide, float spin) {
    int i;
    glPushMatrix(); // save current transform
    glRotatef(spin, 0, 1, 0);
    for (i = 0; i < n; i++) {
        glRotatef(360.0f/n, 0, 1, 0); // next blade
        box(0.1f, -0.02f, -wide/2, len, 0.02f, wide/2, 1);
    }
    cylinder(0.12f, 0.15f, 12); // hub
    glPopMatrix(); // restore transform
}

// the helicopter, nose turned towards the roof, tipped a little nose down as it holds its hover
void helicopter(void) {
    float p[3];
    int s;
    heliAt(p);
    plain(1);
    glPushMatrix(); // save current transform
    glTranslatef(p[0], p[1], p[2]);
    glRotatef(-100, 0, 1, 0); // nose (+z) towards the roof
    glRotatef(4 + 2*sinf(0.9f*t), 1, 0, 0); // nose down, rocking a little
    glRotatef(2*sinf(1.1f*t), 0, 0, 1); // and side to side
    colour(0.1f, 0.11f, 0.13f); // dark paint
    shine(0.5f, 40);
    blob(0, 0, 0, 1.1f, 1.0f, 2.3f); // cabin
    bar(0, 0.25f, -1.6f, 0, 0.65f, -7.2f, 0.22f); // tail boom
    box(-0.04f, 0.4f, -7.4f, 0.04f, 1.9f, -6.8f, 1); // tail fin
    box(-1.0f, 0.55f, -6.9f, 1.0f, 0.62f, -6.5f, 1); // tail plane
    box(-0.5f, 0.9f, -1.2f, 0.5f, 1.25f, 0.6f, 1); // engine housing on the roof
    colour(0.03f, 0.05f, 0.05f); // tinted glass
    shine(0.9f, 90);
    blob(0, 0.15f, 1.25f, 0.95f, 0.75f, 1.2f); // canopy, bulging out of the nose
    colour(0.25f, 0.26f, 0.27f); // bare steel skids
    shine(0.6f, 50);
    for (s = -1; s <= 1; s += 2) {
        bar(s*1.0f, -1.45f, -1.6f, s*1.0f, -1.45f, 1.8f, 0.05f); // runner
        bar(s*1.0f, -1.45f, 1.8f, s*1.0f, -1.3f, 2.1f, 0.05f);   // turned-up toe
        bar(s*0.6f, -0.8f, -0.9f, s*1.0f, -1.45f, -0.9f, 0.05f); // struts down from the cabin
        bar(s*0.6f, -0.8f, 0.9f, s*1.0f, -1.45f, 0.9f, 0.05f);
    }
    colour(0.08f, 0.08f, 0.08f);
    shine(0.3f, 20);
    glPushMatrix(); // main rotor on its mast
    glTranslatef(0, 1.25f, -0.3f);
    cylinder(0.08f, 0.35f, 10); // mast
    glTranslatef(0, 0.4f, 0);
    rotor(4, 5.5f, 0.3f, SPIN*t);
    glPopMatrix();
    glPushMatrix(); // tail rotor, on the side of the fin, spinning across the boom
    glTranslatef(0.1f, 1.3f, -7.1f);
    glRotatef(90, 0, 0, 1);
    rotor(2, 0.9f, 0.15f, 2.5f*SPIN*t);
    glPopMatrix();
    glPopMatrix(); // restore transform
    shine(0, 1);
    noTint();
    plain(0);
}
