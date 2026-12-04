// jointed figures from linked parts: hero in a long coat (keyframed dodge), shooter, agents, rooftop runners
#include "bullet.h"

#define THIGH 0.46f // limb lengths, ~1.9 m tall
#define SHIN  0.46f
#define ANKLE 0.08f
#define UARM  0.30f
#define FARM  0.27f
#define HIP   0.1f  // hip joint out from middle
#define WAIST 0.1f  // hips to waist
#define CHEST 0.18f // waist to chest base
#define SHOULDER_X 0.2f  // shoulder out from middle
#define SHOULDER_Y 0.27f // shoulder up from chest base
#define NECK  0.33f // neck base up from chest base
#define GUN_Y 1.45f // agent's rifle height, for aiming
#define BEAT  0.8f  // agent fires every 0.8 s
#define RAISE 84    // shooter's arm up at the hero, degrees
#define KICK  10    // recoil fade rate, 1/s

// joint angles in degrees. all floats, so two poses blend field by field
typedef struct {
    float thigh, shin; // knee forward of hip, and of ankle (feet stay flat)
    float lean;        // upper body back at the hips
    float out, back;   // arms out, swung back
    float elbow, turn; // elbow bend, forearm twist
    float nod;         // head back
    float aim;         // gun arm raised forward
    float phase;       // stride, radians (left leg forward at pi/2), 0 not running
    float ankle;       // foot rolled toes-down, toes-up if negative
} Pose;

static int who; // figure being drawn: picks clothes, gun, glasses

#define STAND { 0,0, 0, 10,6, 22,20, 0 }
#define FALL  { 62,55, 60, 75,35, 15,0, 30 } // knees bent, body nearly flat

// dodge keyframes: time and pose, blended between (fewer numbers to tune than animating each joint)
static const struct { float t; Pose p; } keys[] = {
    { 0,           STAND },
    { DODGE,       STAND },                         // shot fired
    { DODGE + 0.8f, { 30,30, 20, 40,20, 30,10, 5 } }, // knees give
    { DODGE + 2.5f, FALL },                          // deepest, bullets pass over
    { DODGE + 5,   FALL },                           // hold
    { DODGE + 7,   STAND },                          // back up
};
#define NKEYS (int)(sizeof keys / sizeof keys[0])

// pose at time t: the two keys round it, smoothstep blend
static Pose poseAt(float t) {
    int i, k = 0;
    float u, *a, *b, *o;
    Pose p;
    while (k < NKEYS - 2 && t > keys[k+1].t) k++; // keys[k]..keys[k+1] hold t
    u = ease((t - keys[k].t)/(keys[k+1].t - keys[k].t)); // no jolt at the keys
    a = (float*)&keys[k].p;
    b = (float*)&keys[k+1].p;
    o = (float*)&p;
    for (i = 0; i < (int)(sizeof p / sizeof(float)); i++)
        o[i] = a[i] + u*(b[i] - a[i]);
    return p;
}

// shooter: gun up before the shot, recoil per shot, down at the end
static Pose shooterPose(float t) {
    Pose p = STAND;
    int i;
    p.aim = RAISE*ease(t - (DODGE - 1.5f))*(1 - ease(t - (DODGE + 6))); // up and down take a second each
    for (i = 0; i < NSHOTS; i++) // sharp kick that dies away
        if (t >= shotT[i]) p.aim += 12*expf(-(t - shotT[i])*KICK);
    return p;
}

// agent at (x,z): rifle at the helicopter, kick every BEAT, *yaw set to face it
static Pose agentPose(float t, float x, float z, float *yaw) {
    Pose p = STAND;
    float h[3], dx, dz, kick;
    heliAt(h);
    dx = h[0] - x;
    dz = h[2] - z;
    *yaw = atan2f(dx, dz)*180/PI;
    p.aim = atan2f(h[1] - GUN_Y, sqrtf(dx*dx + dz*dz))*180/PI; // angle up to it, for rifleman()
    kick = wrap(t + x, BEAT); // own beat each (offset by x)
    p.aim += 10*expf(-kick*KICK);
    return p;
}

// skin
static void skin(void) {
    colour(0.9f, 0.66f, 0.58f);
    shine(0.12f, 12); // dull
}

// hero leather, shooter wool, agents suits, runner glossy top
static void clothes(void) {
    if (who == SHOOTER) {
        colour(0.3f, 0.32f, 0.35f);
        shine(0.05f, 8);
    } else if (who == AGENT || who == CHASER) {
        colour(0.13f, 0.13f, 0.15f);
        shine(0.12f, 16);
    } else if (who == TRINITY) {
        colour(0.03f, 0.03f, 0.035f);
        shine(1, 90); // wet look
    } else {
        colour(0.07f, 0.07f, 0.08f);
        shine(0.4f, 28); // leather
    }
}

// pistol in the hand, barrel -y, top +z, reports the muzzle so bullets leave the real gun
static void pistol(void) {
    colour(0.08f, 0.08f, 0.09f);
    shine(0.6f, 50); // oiled steel
    box(-0.014f, -0.23f, 0.035f, 0.014f, -0.03f, 0.075f, 1); // slide
    box(-0.012f, -0.12f, -0.03f, 0.012f, -0.04f, 0.035f, 1); // grip
    if (who == SHOOTER) markMuzzle(0, -0.23f, 0.055f);
}

// tapered limb down -y from a ball joint, slight bulge
static void limb(float r0, float r1, float len) {
    float p[] = { r1,-len, (r0 + r1)*0.55f,-len*0.45f, r0,0 }; // bottom, bulge, top
    revolve(p, 3, 16, 1, 1);
    ball(r0); // joint, hides the seam when bent
}

// surface of revolution flattened front to back (bodies aren't round)
static void squash(const float *prof, int n, float d) {
    glPushMatrix();
    glScalef(1, 1, d);
    revolve(prof, n, 24, 1, 1);
    glPopMatrix();
}

// leg from the hip, sgn 1 left, -1 right: knee forward, shin back down, foot flat (or rolled)
static void leg(int sgn, const Pose *p) {
    static const float boot[] = { 0.05f,-0.05f, 0.053f,0.04f, 0.05f,0.12f }; // round the ankle
    float hip = 0.085f, knee = 0.06f, ankle = 0.045f; // thickness at joints
    glPushMatrix();
    glTranslatef(sgn*HIP, 0, 0);
    glRotatef(-p->thigh, 1, 0, 0); // knee forward
    clothes();
    limb(hip, knee, THIGH);
    glTranslatef(0, -THIGH, 0); // knee
    glRotatef(p->thigh + p->shin, 1, 0, 0); // shin leans by p->shin
    limb(knee, ankle, SHIN);
    glTranslatef(0, -SHIN, 0); // ankle
    glRotatef(-p->shin + p->ankle, 1, 0, 0); // foot flat, or rolled
    colour(0.04f, 0.04f, 0.04f); // boot
    shine(0.5f, 40);
    revolve(boot, 3, 16, 1, 1); // shaft
    blob(0, -0.035f, 0.05f, 0.052f, 0.042f, 0.14f); // foot
    box(-0.05f, -0.08f, -0.03f, 0.05f, -0.06f, 0.18f, 1); // sole
    box(-0.045f, -0.08f, -0.075f, 0.045f, -0.035f, -0.03f, 1); // heel
    glPopMatrix();
}

// hand down -y, palm in, four two-joint fingers curled curl degrees per joint
static void hand(int sgn, float curl) {
    int f;
    skin();
    blob(0, -0.048f, 0.004f, 0.017f, 0.042f, 0.036f); // palm
    for (f = 0; f < 4; f++) { // index to little finger
        float z = 0.03f - 0.019f*f, len = f == 3 ? 0.026f : f == 0 || f == 2 ? 0.033f : 0.036f;
        glPushMatrix();
        glTranslatef(0, -0.088f, z); // knuckle
        glRotatef(-sgn*curl, 0, 0, 1); // curl
        limb(0.0085f, 0.0078f, len);
        glTranslatef(0, -len, 0);
        glRotatef(-sgn*curl, 0, 0, 1);
        limb(0.0078f, 0.0068f, len*0.8f); // tip
        glPopMatrix();
    }
    glPushMatrix(); // thumb
    glTranslatef(-sgn*0.008f, -0.03f, 0.038f);
    glRotatef(-35, 1, 0, 0);
    glRotatef(-sgn*curl*0.5f, 0, 0, 1);
    limb(0.01f, 0.008f, 0.04f);
    glPopMatrix();
}

// arm from the shoulder, relaxed; right arm (sgn -1) lifts by p->aim, straightening as it rises
static void arm(int sgn, const Pose *p) {
    float shoulder = 0.06f, elbow = 0.048f, wrist = 0.04f;
    float aim = sgn < 0 ? p->aim : 0, k = fmaxf(0, 1 - fabsf(aim)/90); // 1 hanging, 0 straight out
    glPushMatrix();
    glTranslatef(sgn*SHOULDER_X, SHOULDER_Y, 0);
    glRotatef(sgn*p->out*k, 0, 0, 1); // out
    glRotatef(p->back - aim + (p->phase && !aim ? sgn*48*sinf(p->phase) : 0), 1, 0, 0); // back, aim, or run swing
    if (who == TRINITY) skin(); else clothes(); // sleeveless
    limb(shoulder, elbow - 0.002f, UARM); // tucked inside the forearm
    glTranslatef(0, -UARM, 0); // elbow
    glRotatef(-p->elbow*k, 1, 0, 0); // bend
    glRotatef(-sgn*p->turn*k, 0, 1, 0); // palm to thigh
    limb(elbow, wrist, FARM);
    glTranslatef(0, -FARM, 0); // wrist
    hand(sgn, who != HERO && sgn < 0 ? 75 : 18); // gun hand grips
    if (who != HERO && sgn < 0) pistol();
    glPopMatrix();
}

// rifle, butt at origin, barrel +z, top +y, ~0.95 m
static void rifle(void) {
    colour(0.06f, 0.06f, 0.065f); // black
    shine(0.25f, 25);
    box(-0.02f, -0.07f, 0.0f, 0.02f, 0.02f, 0.24f, 1);      // stock
    box(-0.022f, -0.03f, 0.24f, 0.022f, 0.05f, 0.5f, 1);    // receiver
    box(-0.015f, -0.13f, 0.3f, 0.015f, -0.03f, 0.345f, 1);  // grip
    box(-0.016f, -0.2f, 0.4f, 0.016f, -0.03f, 0.465f, 1);   // magazine
    box(-0.027f, -0.025f, 0.5f, 0.027f, 0.045f, 0.76f, 1);  // handguard
    box(-0.01f, 0.05f, 0.28f, 0.01f, 0.065f, 0.74f, 1);     // rail
    box(-0.012f, 0.065f, 0.3f, 0.012f, 0.1f, 0.34f, 1);     // rear sight
    box(-0.006f, 0.045f, 0.72f, 0.006f, 0.09f, 0.74f, 1);   // front sight
    bar(0, 0.01f, 0.76f, 0, 0.01f, 0.95f, 0.009f);         // barrel
    box(-0.012f, -0.002f, 0.92f, 0.012f, 0.022f, 0.96f, 1); // flash hider
}

// arm reaching wrist to point w (chest frame): two-bone IK, law of cosines for shoulder and elbow
// (needed so both hands stay on the rifle at any aim)
static void reach(int sgn, const float *w) {
    float v[3] = { w[0] - sgn*SHOULDER_X, w[1] - SHOULDER_Y, w[2] }, L1 = UARM, L2 = FARM;
    float fwd = sqrtf(v[0]*v[0] + v[2]*v[2]), d = sqrtf(fwd*fwd + v[1]*v[1]), down, in, bend;
    d = fminf(fmaxf(d, L1 - L2 + 0.05f), 0.98f*(L1 + L2)); // keep it reachable
    down = atan2f(fwd, -v[1]);                                // target angle from straight down
    in = acosf((L1*L1 + d*d - L2*L2)/(2*L1*d));               // upper arm dips below that line
    bend = PI - acosf((L1*L1 + L2*L2 - d*d)/(2*L1*L2));       // elbow bend
    glPushMatrix();
    glTranslatef(sgn*SHOULDER_X, SHOULDER_Y, 0);
    glRotatef(atan2f(v[0], v[2])*180/PI, 0, 1, 0); // face target
    glRotatef(-(down - in)*180/PI, 1, 0, 0); // upper arm
    clothes();
    limb(0.06f, 0.046f, L1);
    glTranslatef(0, -L1, 0); // elbow
    glRotatef(-bend*180/PI, 1, 0, 0);
    limb(0.048f, 0.04f, L2);
    glTranslatef(0, -L2, 0); // wrist
    hand(sgn, 70); // grip
    glPopMatrix();
}

// agent's rifle and arms (chest frame): butt in right shoulder, tipped up by p->aim, hands on grip and handguard
static void rifleman(const Pose *p) {
    float e = p->aim*PI/180, c = cosf(e), s = sinf(e);
    float b[3] = { -0.12f, SHOULDER_Y - 0.03f, 0.1f }; // butt
    // wrist targets along and below the bore, +7 cm since the hand hangs below the wrist
    float grip[3] = { b[0], b[1] + 0.32f*s - 0.1f*c + 0.07f, b[2] + 0.32f*c + 0.1f*s };   // grip
    float fore[3] = { b[0], b[1] + 0.62f*s - 0.04f*c + 0.07f, b[2] + 0.62f*c + 0.04f*s }; // handguard
    reach(-1, grip);
    reach(1, fore);
    glPushMatrix();
    glTranslatef(b[0], b[1], b[2]);
    glRotatef(-e*180/PI, 1, 0, 0); // barrel up
    rifle();
    glPopMatrix();
}

// rig and holster leather
static void leather(void) {
    colour(0.18f, 0.11f, 0.06f); // brown
    shine(0.25f, 20);
}

// one rig strap from a to b
static void strap(const float *a, const float *b) {
    bar(a[0], a[1], a[2], b[0], b[1], b[2], 0.009f);
}

// hero's shoulder rig (chest frame): straps over each shoulder crossing at the back, pistol under each arm
static void rig(void) {
    int s;
    for (s = -1; s <= 1; s += 2) {
        float front[] = { s*0.185f, 0.15f, 0.045f }, chest[] = { s*0.13f, 0.3f, 0.055f }, top[] = { s*0.14f, 0.33f, 0 };
        float back[] = { s*0.1f, 0.3f, -0.075f }, cross[] = { 0, 0.19f, -0.125f }, under[] = { s*0.19f, 0.1f, -0.04f };
        leather();
        strap(front, chest);
        strap(chest, top);
        strap(top, back);
        strap(back, cross);
        strap(under, cross); // under the arm to the back
        glPushMatrix();
        glTranslatef(s*0.205f, 0.13f, 0.06f); // under the arm
        glRotatef(90, 1, 0, 0);  // barrel back
        glRotatef(180, 0, 1, 0); // top up
        pistol();
        leather(); // holster, grip left out
        box(-0.024f, -0.235f, 0.02f, 0.024f, -0.07f, 0.09f, 1);
        glPopMatrix();
    }
}

// long coat from the hips (hip frame, so it hangs instead of leaning with the body): open front,
// parts over the knees, flares and flaps in the dodge, never sinks into the roof
static void coat(const Pose *p, float hipY) {
    int i, k, n = 28, rows = 5;              // strips round, bands down
    float knee = THIGH*sinf(p->thigh*PI/180); // knees forward
    float back = sinf(p->lean*PI/180);       // 0 standing, ~1 flat back
    float len = 0.75f, gap = (25 + 55*back)*PI/180; // length, half the front opening
    clothes();
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1); // light the inside too
    for (k = 0; k < rows; k++) {
        glBegin(GL_QUAD_STRIP); // one band round
        for (i = 0; i <= n; i++) {
            float a = gap + (2*PI - 2*gap)*i/n, j; // 0 straight ahead
            for (j = k; j <= k + 1; j++) {
                float v = j/rows; // 0 top, 1 hem
                float flap = 0.025f*v*(1 + 2*back)*sinf(4*t + 3*a); // ripple, stronger flying out
                float r = 0.19f + v*(0.05f + 0.1f*back) + flap;     // flares lower down
                float x = r*sinf(a), z = 0.75f*r*cosf(a), y = 0.12f - v*len;
                if (cosf(a) > 0) z += cosf(a)*v*knee;           // front over the knees
                else z += cosf(a)*v*back*0.5f;                  // back swings out
                if (y < 0.03f - hipY) y = 0.03f - hipY;          // lie on the roof
                glNormal3f(sinf(a), 0.2f, cosf(a));
                glVertex3f(x, y, z);
            }
        }
        glEnd();
    }
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
}

// belt and buckle (waist frame)
static void belt(void) {
    static const float band[] = { 0.166f,-0.045f, 0.168f,-0.02f, 0.166f,0.005f };
    colour(0.03f, 0.03f, 0.03f);
    shine(0.3f, 30);
    squash(band, 3, 0.64f);
    colour(0.6f, 0.62f, 0.65f);
    shine(0.9f, 90); // polished
    box(-0.025f, -0.04f, 0.1f, 0.025f, 0.0f, 0.116f, 1);
}

// runner's high neckline (chest frame)
static void neckline(void) {
    static const float band[] = { 0.064f,0.3f, 0.056f,0.335f, 0.052f,0.365f };
    clothes();
    squash(band, 3, 0.9f);
}

// stand-up collar and lapels (chest frame)
static void collar(void) {
    static const float ring[] = { 0.072f,0.29f, 0.077f,0.35f, 0.085f,0.395f }; // flares under the jaw
    int s;
    clothes();
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1); // inside of the collar, backs of the lapels
    squash(ring, 3, 0.85f);
    for (s = -1; s <= 1; s += 2) { // lapel wedge
        glNormal3f(s*0.3f, 0.3f, 1);
        glBegin(GL_QUADS);
        glVertex3f(s*0.03f, 0.33f, 0.075f);
        glVertex3f(s*0.015f, -0.04f, 0.12f);
        glVertex3f(s*0.075f, 0.0f, 0.118f);
        glVertex3f(s*0.13f, 0.27f, 0.105f);
        glEnd();
    }
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
}

// neck, head, hair, sunglasses, tipped back nod degrees
static void head(float nod) {
    static const float cap[] = { 1,0, 0.92f,0.38f, 0.7f,0.71f, 0.38f,0.92f, 0,1 }; // quarter circle
    static const float neck[] = { 0.047f,-0.03f, 0.044f,0.09f };
    int s;
    glPushMatrix();
    glTranslatef(0, NECK, 0);
    glRotatef(-nod, 1, 0, 0);
    skin();
    revolve(neck, 2, 16, 1, 1);
    glTranslatef(0, 0.035f, 0.012f); // to the head
    blob(0, 0.12f, 0, 0.078f, 0.112f, 0.096f); // skull
    blob(0, 0.075f, 0.024f, 0.055f, 0.05f, 0.062f); // jaw
    blob(0, 0.105f, 0.098f, 0.012f, 0.024f, 0.016f); // nose
    for (s = -1; s <= 1; s += 2) {
        blob(s*0.074f, 0.108f, -0.005f, 0.009f, 0.024f, 0.015f); // ears
        blob(s*0.04f, 0.097f, 0.06f, 0.017f, 0.01f, 0.012f); // cheekbones
    }
    blob(0, 0.04f, 0.055f, 0.026f, 0.02f, 0.022f); // chin
    colour(0.62f, 0.38f, 0.36f); // lips
    blob(0, 0.064f, 0.083f, 0.021f, 0.0045f, 0.008f);
    colour(0.06f, 0.05f, 0.04f); // brows
    shine(0.05f, 10);
    for (s = -1; s <= 1; s += 2)
        blob(s*0.034f, 0.146f, 0.088f, 0.024f, 0.0055f, 0.009f);
    if (who == SHOOTER) colour(0.45f, 0.12f, 0.08f); // knit cap
    else colour(0.05f, 0.04f, 0.035f); // dark hair
    shine(who == SHOOTER ? 0.02f : who == TRINITY ? 0.7f : 0.25f, 20); // runner's hair glossy
    glPushMatrix();
    glTranslatef(0, who == SHOOTER ? 0.13f : 0.12f, -0.006f); // over the skull
    glRotatef(who == SHOOTER ? -20 : -30, 1, 0, 0); // hairline up at the front, down at the nape
    if (who == SHOOTER) glScalef(0.094f, 0.14f, 0.112f); // cap sits lower, looser
    else glScalef(0.088f, 0.131f, 0.113f); // ~1 cm proud of the skull (closer z-fights)
    revolve(cap, 5, 20, 1, 1);
    glPopMatrix();
    if (who == SHOOTER) { // no glasses
        glPopMatrix();
        return;
    }
    colour(0.02f, 0.02f, 0.02f); // sunglasses
    shine(0.9f, 80);
    for (s = -1; s <= 1; s += 2) {
        if (who == TRINITY) blob(s*0.033f, 0.122f, 0.098f, 0.021f, 0.01f, 0.006f); // small oval lens
        else blob(s*0.035f, 0.122f, 0.098f, 0.027f, 0.016f, 0.007f); // lens
        bar(s*0.06f, 0.124f, 0.09f, s*0.079f, 0.122f, 0, 0.003f); // arm to the ear
    }
    bar(-0.012f, 0.126f, 0.104f, 0.012f, 0.126f, 0.104f, 0.003f); // bridge
    glPopMatrix();
}

// body of who in pose p, feet at the origin, facing +z
static void body(const Pose *p0) {
    static const float hips[] = { 0,-0.1f, 0.13f,-0.08f, 0.175f,0, 0.168f,0.13f };
    static const float belly[] = { 0.16f,-0.03f, 0.155f,0.1f, 0.17f,0.2f };
    static const float chest[] = { 0.165f,-0.03f, 0.19f,0.1f, 0.2f,0.21f, 0.212f,0.27f, 0.16f,0.325f, 0.06f,0.355f }; // to the shoulders
    Pose p = *p0, legs[2] = { *p0, *p0 }; // left, right
    float a = p.thigh*PI/180, b = p.shin*PI/180, hipY = ANKLE + THIGH*cosf(a) + SHIN*cosf(b), slide = SHIN*sinf(b) - THIGH*sinf(a);
    float twist = p.phase ? 8*sinf(p.phase) : 0; // shoulders turn with the arms
    int i;
    if (p.phase) { // running: each leg on its own half of the stride
        hipY = 0;
        slide = 0;
        for (i = 0; i < 2; i++) {
            float ph = p.phase + i*PI, c = cosf(ph);
            float swing = c > 0 ? c : 0, stance = c < 0 ? -c : 0;    // coming through, or carrying weight
            float h = 12 + 44*sinf(ph);                               // hip forward and back
            float k = 20 + 105*powf(swing, 1.3f) + 25*stance*stance;  // knee folds in swing,
            float hr = h*PI/180, sr = (h - k)*PI/180;                 // gives under weight
            legs[i].thigh = h;
            legs[i].shin = k - h;
            legs[i].ankle = sinf(ph) < 0 ? -45*sinf(ph) : -15*sinf(ph); // push off behind, toes up in front
            hipY = fmaxf(hipY, ANKLE + THIGH*cosf(hr) + SHIN*cosf(sr)); // planted foot holds the body
        }
        hipY += 0.08f*powf(fabsf(sinf(p.phase)), 4); // flight between steps, gives the run weight
    }
    plain(1);
    glPushMatrix();
    glTranslatef(0, hipY, slide); // hips where the legs put them, feet don't slide
    leg(1, &legs[0]);
    leg(-1, &legs[1]);
    if (who == HERO) coat(&p, hipY);
    glRotatef(-p.lean, 1, 0, 0); // lean at the hips
    clothes();
    squash(hips, 4, 0.68f);
    glTranslatef(0, WAIST, 0);
    glRotatef(twist/2, 0, 1, 0); // waist half the twist
    squash(belly, 3, 0.62f);
    if (who == HERO) belt();
    clothes(); // undo the buckle's steel
    glTranslatef(0, CHEST, 0);
    glRotatef(twist/2, 0, 1, 0); // chest the rest
    squash(chest, 6, 0.6f);
    if (who == HERO) { collar(); rig(); }
    if (who == TRINITY) neckline();
    if (who == AGENT) rifleman(&p);
    else { arm(1, &p); arm(-1, &p); }
    glRotatef(-twist, 0, 1, 0); // head looks ahead
    head(p.nod);
    glPopMatrix();
    shine(0, 1); // no highlights after
    noTint();
    plain(0);
}

// roof figure kind at (x,z) facing yaw (0 = +z), posed for the scene clock (agents turn to the helicopter)
void figure(float x, float z, float yaw, int kind) {
    Pose p;
    who = kind;
    p = who == SHOOTER ? shooterPose(t) : who == AGENT ? agentPose(t, x, z, &yaw) : poseAt(t);
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(yaw, 0, 1, 0);
    body(&p);
    glPopMatrix();
}

// runner kind at the origin facing +z, phase radians into the stride (0 stands)
void runner(int kind, float phase) {
    Pose p = STAND;
    who = kind;
    if (phase) {
        p.phase = phase;
        p.lean = -16;                // lean in
        p.out = 8;
        p.elbow = 90; p.turn = 15;   // elbows square
        p.nod = -10;                 // chin level
    }
    body(&p);
}
