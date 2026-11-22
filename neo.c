// the main figure, built from linked body parts, and its keyframed dodge
#include "bullet.h"

#define THIGH 0.46f // limb lengths in metres, about 1.9 m tall overall
#define SHIN  0.46f
#define ANKLE 0.08f
#define UARM  0.30f
#define FARM  0.27f
#define HIP   0.1f  // hip joint, out from the middle
#define WAIST 0.1f  // hips to waist
#define CHEST 0.18f // waist to the base of the chest
#define SHOULDER_X 0.2f  // shoulder joint, out from the middle
#define SHOULDER_Y 0.27f // shoulder joint, up from the base of the chest
#define NECK  0.33f // base of the neck, up from the base of the chest

// joint angles in degrees at one moment. Every field is a float so poses can be blended field by field
typedef struct {
    float thigh, shin; // knee pushed forward of the hip, and of the ankle (feet stay flat on the roof)
    float lean;        // upper body bent back at the hips
    float out, back;   // shoulders: arms away from the body, and swung back
    float elbow, turn; // elbows: bent forward, and forearm twisted in
    float nod;         // head tipped back
} Pose;

#define STAND { 0,0, 0, 10,6, 22,20, 0 }
#define FALL  { 62,55, 60, 75,35, 15,0, 30 } // knees bent, body nearly flat behind them

// the dodge: scene time and the pose to hit then. Between keys the poses blend smoothly
static const struct { float t; Pose p; } keys[] = {
    { 0,           STAND },
    { DODGE,       STAND },                         // shot is fired
    { DODGE + 0.8f, { 30,30, 20, 40,20, 30,10, 5 } }, // knees give, starts to tip back
    { DODGE + 2.5f, FALL },                          // deepest point, bullets pass over
    { DODGE + 5,   FALL },                           // hang there
    { DODGE + 7,   STAND },                          // back up
};
#define NKEYS (int)(sizeof keys / sizeof keys[0])

// pose at scene time t: find the two keys around it and blend with an ease in / ease out
static Pose poseAt(float t) {
    int i, k = 0;
    float u, *a, *b, *o;
    Pose p;
    while (k < NKEYS - 2 && t > keys[k+1].t) k++; // keys[k] .. keys[k+1] holds t
    u = (t - keys[k].t)/(keys[k+1].t - keys[k].t);
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    u = u*u*(3 - 2*u); // smoothstep: no jolt at the keys
    a = (float*)&keys[k].p;
    b = (float*)&keys[k+1].p;
    o = (float*)&p;
    for (i = 0; i < (int)(sizeof p / sizeof(float)); i++)
        o[i] = a[i] + u*(b[i] - a[i]);
    return p;
}

// skin material
static void skin(void) {
    colour(0.9f, 0.66f, 0.58f);
    shine(0.12f, 12); // soft, dull highlight
}

// dark leather material
static void clothes(void) {
    colour(0.07f, 0.07f, 0.08f);
    shine(0.4f, 28); // leather is a bit glossy
}

// tapered limb hanging down -y from a ball joint, with a slight muscle bulge
static void limb(float r0, float r1, float len) {
    float p[] = { r1,-len, (r0 + r1)*0.55f,-len*0.45f, r0,0 }; // bottom, bulge, top
    revolve(p, 3, 16, 1, 1);
    ball(r0); // joint at the top
}

// surface of revolution squashed front to back by d, for the body
static void squash(const float *prof, int n, float d) {
    glPushMatrix(); // save current transform
    glScalef(1, 1, d); // flatten front to back
    revolve(prof, n, 24, 1, 1);
    glPopMatrix(); // restore transform
}

// leg hanging from the hip joint, sgn 1 left, -1 right.
// thigh swings the knee forward, the knee bends the shin back down to the ankle, the ankle keeps the foot flat
static void leg(int sgn, const Pose *p) {
    float hip = 0.085f, knee = 0.06f, ankle = 0.045f; // limb thickness at each joint
    glPushMatrix(); // save current transform
    glTranslatef(sgn*HIP, 0, 0); // out to this hip
    glRotatef(-p->thigh, 1, 0, 0); // knee forward
    clothes();
    limb(hip, knee, THIGH); // thigh
    glTranslatef(0, -THIGH, 0); // down to the knee
    glRotatef(p->thigh + p->shin, 1, 0, 0); // bend: shin leans forward by p->shin
    limb(knee, ankle, SHIN); // shin
    glTranslatef(0, -SHIN, 0); // down to the ankle
    glRotatef(-p->shin, 1, 0, 0); // foot back to flat
    colour(0.04f, 0.04f, 0.04f); // shoe
    shine(0.5f, 40);
    blob(0, -0.035f, 0.05f, 0.052f, 0.042f, 0.14f);
    box(-0.05f, -0.08f, -0.07f, 0.05f, -0.06f, 0.18f, 1); // sole
    glPopMatrix(); // restore transform
}

// arm from the shoulder, hanging slightly out with a relaxed elbow
static void arm(int sgn, const Pose *p) {
    float shoulder = 0.06f, elbow = 0.048f, wrist = 0.04f; // limb thickness at each joint
    glPushMatrix(); // save current transform
    glTranslatef(sgn*SHOULDER_X, SHOULDER_Y, 0); // out to this shoulder
    glRotatef(sgn*p->out, 0, 0, 1); // away from the body
    glRotatef(p->back, 1, 0, 0); // upper arm swings back
    clothes();
    limb(shoulder, elbow - 0.002f, UARM); // upper arm, tucked just inside the forearm
    glTranslatef(0, -UARM, 0); // down to the elbow
    glRotatef(-p->elbow, 1, 0, 0); // elbow bent forward
    glRotatef(-sgn*p->turn, 0, 1, 0); // forearm turns so the palm faces the thigh
    limb(elbow, wrist, FARM); // forearm
    glTranslatef(0, -FARM, 0); // down to the wrist
    skin();
    blob(0, -0.075f, 0.005f, 0.022f, 0.075f, 0.045f); // palm and fingers
    blob(0, -0.04f, 0.045f, 0.014f, 0.03f, 0.014f); // thumb
    glPopMatrix(); // restore transform
}

// neck, head, hair and sunglasses, sitting on top of the chest, tipped back by nod degrees
static void head(float nod) {
    static const float cap[] = { 1,0, 0.92f,0.38f, 0.7f,0.71f, 0.38f,0.92f, 0,1 }; // quarter circle, equator to crown
    static const float neck[] = { 0.047f,-0.03f, 0.044f,0.09f };
    int s;
    glPushMatrix(); // save current transform
    glTranslatef(0, NECK, 0); // up to the base of the neck
    glRotatef(-nod, 1, 0, 0); // tip back
    skin();
    revolve(neck, 2, 16, 1, 1);
    glTranslatef(0, 0.035f, 0.012f); // up and a little forward to the head
    blob(0, 0.12f, 0, 0.078f, 0.112f, 0.096f); // skull
    blob(0, 0.075f, 0.024f, 0.055f, 0.05f, 0.062f); // jaw
    blob(0, 0.105f, 0.098f, 0.012f, 0.024f, 0.016f); // nose
    for (s = -1; s <= 1; s += 2)
        blob(s*0.077f, 0.11f, -0.005f, 0.012f, 0.028f, 0.02f); // ears
    colour(0.05f, 0.04f, 0.035f); // short dark hair
    shine(0.25f, 20);
    glPushMatrix(); // save current transform
    glTranslatef(0, 0.13f, -0.006f); // over the top of the skull
    glRotatef(-20, 1, 0, 0); // tilt so it sits high at the front, low at the back
    glScalef(0.088f, 0.125f, 0.108f); // stretch the unit cap to fit the head
    revolve(cap, 5, 20, 1, 1);
    glPopMatrix(); // restore transform
    colour(0.02f, 0.02f, 0.02f); // sunglasses
    shine(0.9f, 80); // very glossy
    for (s = -1; s <= 1; s += 2) {
        blob(s*0.035f, 0.122f, 0.098f, 0.027f, 0.016f, 0.007f); // lens
        bar(s*0.06f, 0.124f, 0.09f, s*0.079f, 0.122f, 0, 0.003f); // arm back to the ear
    }
    bar(-0.012f, 0.126f, 0.104f, 0.012f, 0.126f, 0.104f, 0.003f); // bridge
    glPopMatrix(); // restore transform
}

// figure in its pose for the scene clock, feet planted on the roof at (x,z), facing yaw degrees (0 faces +z)
void figure(float x, float z, float yaw) {
    static const float hips[] = { 0,-0.1f, 0.13f,-0.08f, 0.175f,0, 0.168f,0.13f };
    static const float belly[] = { 0.16f,-0.03f, 0.155f,0.1f, 0.17f,0.2f };
    static const float chest[] = { 0.165f,-0.03f, 0.19f,0.1f, 0.2f,0.21f, 0.18f,0.28f, 0.1f,0.335f, 0.06f,0.35f };
    Pose p = poseAt(t);
    float a = p.thigh*PI/180, b = p.shin*PI/180;
    glDisable(GL_TEXTURE_2D); // figure uses plain colours
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // to the feet
    glRotatef(yaw, 0, 1, 0); // face the right way
    // hips sit wherever the bent legs put them, so the feet never slide
    glTranslatef(0, ANKLE + THIGH*cosf(a) + SHIN*cosf(b), SHIN*sinf(b) - THIGH*sinf(a));
    leg(1, &p);
    leg(-1, &p);
    glRotatef(-p.lean, 1, 0, 0); // upper body bends back at the hips
    clothes();
    squash(hips, 4, 0.68f);
    glTranslatef(0, WAIST, 0); // up to the waist
    squash(belly, 3, 0.62f);
    glTranslatef(0, CHEST, 0); // up to the base of the chest
    squash(chest, 6, 0.6f);
    arm(1, &p);
    arm(-1, &p);
    head(p.nod);
    glPopMatrix(); // restore transform
    shine(0, 1); // no highlights for the rest of the scene
    noTint();
    glEnable(GL_TEXTURE_2D);
}
