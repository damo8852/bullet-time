// helicopter: lifts off the pad next door, circles our building, lands as the loop restarts
// (landing at LOOP means no jump when the scene repeats)
#include "bullet.h"

#define SPIN   2000.0f // rotor degrees/s: blur at full speed, slow sweep in bullet time
#define SKID   1.45f   // cabin middle above the skids
#define CRUISE 10.0f   // circling height
#define RING   26.0f   // circling radius, clear of the near towers
#define LIFT   1.0f    // lift-off time
#define ROUND  4.0f    // circle starts
#define HOME   14.0f   // circle ends, back to the pad
#define CLIMB  2.2f    // seconds up to cruise
#define SWING  1.5f    // seconds to turn onto or off the circle
#define BOB    2.0f    // rise and fall on the circle
#define BANK   22.0f   // bank at full speed, degrees

// 0 on the pad, 1 in the air (settles half a second before the loop)
static float aloft(void) {
    return ease(t - LIFT)*ease(LOOP - 0.5f - t);
}

// position, heading (degrees, 0 faces +z, -90 faces our roof) and bank at scene time t
static void flight(float *p, float *yaw, float *bank) {
    float sit = PAD_Y + SKID, air = aloft();
    p[2] = 0; // off the circle: level, nose to our roof
    *yaw = -90;
    *bank = 0;
    if (t < ROUND) { // climb fast, drift in toward our roof
        p[0] = PAD_X + (RING - PAD_X)*ease((t - LIFT)/(ROUND - LIFT));
        p[1] = sit + (CRUISE - sit)*ease((t - LIFT)/CLIMB);
    } else if (t < HOME) { // once round, easing in and out, gentle rise and fall
        float s = (t - ROUND)/(HOME - ROUND), a = 2*PI*ease(s), along = -a*180/PI; // nose along the circle
        p[0] = RING*cosf(a);
        p[1] = CRUISE + BOB*sinf(PI*s);
        p[2] = RING*sinf(a);
        *yaw = -90 + (along + 90)*ease((t - ROUND)/SWING); // turn into the circle
        *yaw += (-450 - *yaw)*ease((t - HOME + SWING)/SWING); // and back to the pad (-450 = -90, one turn on)
        *bank = BANK*6*s*(1 - s); // centre on its right, harder when faster (6s(1-s) is the speed, 1.5 at the middle)
    } else { // out over the pad and down
        float s = (t - HOME)/(LOOP - HOME);
        p[0] = RING + (PAD_X - RING)*ease(s/0.8f);
        p[1] = CRUISE + (sit - CRUISE)*ease(s);
    }
    p[0] += 0.3f*air*sinf(0.7f*t); // never quite still in the air
    p[1] += 0.25f*air*sinf(1.3f*t);
    p[2] += 0.3f*air*sinf(0.5f*t);
}

// helicopter position, for the agents' aim and the cinematic camera
void heliAt(float *p) {
    float yaw, bank;
    flight(p, &yaw, &bank);
}

// n blades of length len spinning about y
static void rotor(int n, float len, float wide, float spin) {
    int i;
    glPushMatrix();
    glRotatef(spin, 0, 1, 0);
    for (i = 0; i < n; i++) {
        glRotatef(360.0f/n, 0, 1, 0); // next blade
        box(0.1f, -0.02f, -wide/2, len, 0.02f, wide/2, 1);
    }
    cylinder(0.12f, 0.15f, 12); // hub
    glPopMatrix();
}

// helicopter where flight() puts it, nose down a little in the air
void helicopter(void) {
    float p[3], yaw, bank, air = aloft();
    int s;
    flight(p, &yaw, &bank);
    plain(1);
    glPushMatrix();
    glTranslatef(p[0], p[1], p[2]);
    glRotatef(yaw, 0, 1, 0); // nose is +z
    glRotatef(air*(6 + 2*sinf(0.9f*t)), 1, 0, 0); // nose down, rocking
    glRotatef(bank + air*2*sinf(1.1f*t), 0, 0, 1); // bank, sway
    colour(0.1f, 0.11f, 0.13f); // dark paint
    shine(0.5f, 40);
    blob(0, 0, 0, 1.1f, 1.0f, 2.3f); // cabin
    bar(0, 0.25f, -1.6f, 0, 0.65f, -7.2f, 0.22f); // tail boom
    box(-0.04f, 0.4f, -7.4f, 0.04f, 1.9f, -6.8f, 1); // fin
    box(-1.0f, 0.55f, -6.9f, 1.0f, 0.62f, -6.5f, 1); // tail plane
    box(-0.5f, 0.9f, -1.2f, 0.5f, 1.25f, 0.6f, 1); // engine housing
    colour(0.03f, 0.05f, 0.05f); // tinted glass
    shine(0.9f, 90);
    blob(0, 0.15f, 1.25f, 0.95f, 0.75f, 1.2f); // canopy
    colour(0.25f, 0.26f, 0.27f); // steel skids
    shine(0.6f, 50);
    for (s = -1; s <= 1; s += 2) {
        bar(s*1.0f, -1.45f, -1.6f, s*1.0f, -1.45f, 1.8f, 0.05f); // runner
        bar(s*1.0f, -1.45f, 1.8f, s*1.0f, -1.3f, 2.1f, 0.05f);   // toe
        bar(s*0.6f, -0.8f, -0.9f, s*1.0f, -1.45f, -0.9f, 0.05f); // struts
        bar(s*0.6f, -0.8f, 0.9f, s*1.0f, -1.45f, 0.9f, 0.05f);
    }
    colour(0.08f, 0.08f, 0.08f);
    shine(0.3f, 20);
    glPushMatrix(); // main rotor
    glTranslatef(0, 1.25f, -0.3f);
    cylinder(0.08f, 0.35f, 10); // mast
    glTranslatef(0, 0.4f, 0);
    rotor(4, 5.5f, 0.3f, SPIN*t);
    glPopMatrix();
    glPushMatrix(); // tail rotor on the fin
    glTranslatef(0.1f, 1.3f, -7.1f);
    glRotatef(90, 0, 0, 1);
    rotor(2, 0.9f, 0.15f, 2.5f*SPIN*t);
    glPopMatrix();
    glPopMatrix();
    shine(0, 1);
    noTint();
    plain(0);
}
