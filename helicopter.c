// the helicopter: every loop it lifts off its pad on the tower next door, climbs in toward our roof, flies
// a full banking circle round our building and settles back on the pad as the loop comes round.
// rotors turn on the scene clock
#include "bullet.h"

#define SPIN   2000.0f // main rotor, degrees per scene second: a blur at full speed, a slow sweep in bullet time
#define SKID   1.45f   // cabin middle above the skids
#define CRUISE 10.0f   // circling height, above our roof
#define RING   26.0f   // circling radius round the middle of our roof
#define LIFT   1.0f    // scene time it lifts off
#define ROUND  4.0f    // starts the circle
#define HOME   14.0f   // finishes the circle and heads back down to the pad (lands at LOOP)

// smooth 0..1 over u = 0..1, flat at both ends; clamped outside
static float ease(float u) {
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    return u*u*(3 - 2*u);
}

// 0 sitting on the pad, 1 in the air, easing between
static float aloft(void) {
    return ease(t - LIFT)*ease(LOOP - 0.5f - t);
}

// where the helicopter is at scene time t, which way its nose points (degrees, 0 faces +z, -90 faces our
// roof) and how far it banks (degrees, into the turn)
static void flight(float *p, float *yaw, float *bank) {
    float sit = PAD_Y + SKID, air = aloft();
    p[2] = 0; // off the circle: level, nose to our roof, on the line through the pad
    *yaw = -90;
    *bank = 0;
    if (t < ROUND) { // lift off, climbing fast, drifting in toward our roof
        p[0] = PAD_X + (RING - PAD_X)*ease((t - LIFT)/(ROUND - LIFT));
        p[1] = sit + (CRUISE - sit)*ease((t - LIFT)/2.2f);
    } else if (t < HOME) { // once round, easing in and out of the turn, a gentle rise and fall
        float s = (t - ROUND)/(HOME - ROUND), a = 2*PI*ease(s), along = -a*180/PI; // nose along the circle
        p[0] = RING*cosf(a);
        p[1] = CRUISE + 2*sinf(PI*s);
        p[2] = RING*sinf(a);
        *yaw = -90 + (along + 90)*ease((t - ROUND)/1.5f); // swing the nose round into the turn
        *yaw += (-450 - *yaw)*ease((t - HOME + 1.5f)/1.5f); // and back toward the pad at the end
        *bank = 22*6*s*(1 - s);                              // into the turn (centre on its right), harder the faster it goes
    } else { // back out over the pad and down onto it
        float s = (t - HOME)/(LOOP - HOME);
        p[0] = RING + (PAD_X - RING)*ease(s/0.8f);
        p[1] = CRUISE + (sit - CRUISE)*ease(s);
    }
    p[0] += 0.3f*air*sinf(0.7f*t); // never quite still in the air
    p[1] += 0.25f*air*sinf(1.3f*t);
    p[2] += 0.3f*air*sinf(0.5f*t);
}

// where the helicopter is now
void heliAt(float *p) {
    float yaw, bank;
    flight(p, &yaw, &bank);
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

// the helicopter where flight() puts it, banking into the turn and tipped a little nose down in the air
void helicopter(void) {
    float p[3], yaw, bank, air = aloft();
    int s;
    flight(p, &yaw, &bank);
    plain(1);
    glPushMatrix(); // save current transform
    glTranslatef(p[0], p[1], p[2]);
    glRotatef(yaw, 0, 1, 0); // nose (+z) the way it's heading
    glRotatef(air*(6 + 2*sinf(0.9f*t)), 1, 0, 0); // nose down in the air, rocking a little
    glRotatef(bank + air*2*sinf(1.1f*t), 0, 0, 1); // banked into the turn, and side to side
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
