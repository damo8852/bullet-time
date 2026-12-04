// the figures, built from linked body parts: the hero in a long coat with the keyframed dodge, the shooter, and the agents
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
    float aim;         // right arm raised forward (the shooter's gun arm)
    float run, phase;  // running: 1 or 0, and how far through the stride, radians (left leg forward at pi/2)
    float ankle;       // foot rolled toes-down by this much (pushing off), toes-up if negative
} Pose;

static int who; // HERO, SHOOTER, AGENT, TRINITY or CHASER: who is being drawn now, for clothes, gun and glasses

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

// shooter: stands still, raises the gun before the shot, kicks up with each shot, lowers it at the end
static Pose shooterPose(float t) {
    Pose p = STAND;
    float up = (t - (DODGE - 1.5f))/1.0f, down = (t - (DODGE + 6))/1.0f; // raise, then lower, over a second each
    int i;
    up = up < 0 ? 0 : up > 1 ? 1 : up;
    down = down < 0 ? 0 : down > 1 ? 1 : down;
    p.aim = 84*up*up*(3 - 2*up)*(1 - down*down*(3 - 2*down));
    for (i = 0; i < NSHOTS; i++) // recoil: a sharp kick that dies away
        if (t >= shotT[i]) p.aim += 12*expf(-(t - shotT[i])*10);
    return p;
}

// agent at (x,z): rifle raised at the helicopter, kicking up with a shot every 0.8 s.
// returns the pose and sets *yaw to face the helicopter
static Pose agentPose(float t, float x, float z, float *yaw) {
    Pose p = STAND;
    float h[3], dx, dz, kick;
    heliAt(h);
    dx = h[0] - x;
    dz = h[2] - z;
    *yaw = atan2f(dx, dz)*180/PI;
    p.aim = 96 + atan2f(h[1] - 1.45f, sqrtf(dx*dx + dz*dz))*180/PI; // 96 holds the arm level, plus the angle up to it
    kick = t + x - 0.8f*floorf((t + x)/0.8f); // each agent on his own beat; stays in 0..0.8 even while t + x < 0
    p.aim += 10*expf(-kick*10);
    return p;
}

// skin material
static void skin(void) {
    colour(0.9f, 0.66f, 0.58f);
    shine(0.12f, 12); // soft, dull highlight
}

// hero: dark leather. shooter: dull grey wool. agents: charcoal suits
static void clothes(void) {
    if (who == SHOOTER) {
        colour(0.3f, 0.32f, 0.35f);
        shine(0.05f, 8);
    } else if (who == AGENT || who == CHASER) {
        colour(0.13f, 0.13f, 0.15f);
        shine(0.12f, 16);
    } else if (who == TRINITY) {
        colour(0.03f, 0.03f, 0.035f);
        shine(1, 90); // wet-look PVC: sharp, bright highlights
    } else {
        colour(0.07f, 0.07f, 0.08f);
        shine(0.4f, 28); // leather is a bit glossy
    }
}

// pistol held in the hand: barrel along -y, top of the gun +z. Tells the bullets where the muzzle is
static void pistol(void) {
    colour(0.08f, 0.08f, 0.09f);
    shine(0.6f, 50); // oiled steel
    box(-0.014f, -0.23f, 0.035f, 0.014f, -0.03f, 0.075f, 1); // slide and barrel
    box(-0.012f, -0.12f, -0.03f, 0.012f, -0.04f, 0.035f, 1); // grip, mostly hidden in the hand
    if (who == SHOOTER) markMuzzle(0, -0.23f, 0.055f);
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
    static const float boot[] = { 0.05f,-0.05f, 0.053f,0.04f, 0.05f,0.12f }; // radius, height around the ankle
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
    glRotatef(-p->shin + p->ankle, 1, 0, 0); // foot back to flat, or rolled through the stride
    colour(0.04f, 0.04f, 0.04f); // boot
    shine(0.5f, 40);
    revolve(boot, 3, 16, 1, 1); // shaft round the ankle
    blob(0, -0.035f, 0.05f, 0.052f, 0.042f, 0.14f); // foot and toe
    box(-0.05f, -0.08f, -0.03f, 0.05f, -0.06f, 0.18f, 1); // sole
    box(-0.045f, -0.08f, -0.075f, 0.045f, -0.035f, -0.03f, 1); // heel
    glPopMatrix(); // restore transform
}

// hand at the wrist, hanging down -y, palm facing in. Four two-jointed fingers curl by curl degrees per joint
static void hand(int sgn, float curl) {
    int f;
    skin();
    blob(0, -0.048f, 0.004f, 0.017f, 0.042f, 0.036f); // palm
    for (f = 0; f < 4; f++) { // index at the front to little finger at the back
        float z = 0.03f - 0.019f*f, len = f == 3 ? 0.026f : f == 0 || f == 2 ? 0.033f : 0.036f;
        glPushMatrix(); // save current transform
        glTranslatef(0, -0.088f, z); // knuckle
        glRotatef(-sgn*curl, 0, 0, 1); // curl in towards the palm
        limb(0.0085f, 0.0078f, len); // first segment
        glTranslatef(0, -len, 0);
        glRotatef(-sgn*curl, 0, 0, 1);
        limb(0.0078f, 0.0068f, len*0.8f); // fingertip
        glPopMatrix(); // restore transform
    }
    glPushMatrix(); // thumb: out from the front of the palm, angled down
    glTranslatef(-sgn*0.008f, -0.03f, 0.038f);
    glRotatef(-35, 1, 0, 0);
    glRotatef(-sgn*curl*0.5f, 0, 0, 1);
    limb(0.01f, 0.008f, 0.04f);
    glPopMatrix(); // restore transform
}

// arm from the shoulder, hanging slightly out with a relaxed elbow
// the right arm (sgn -1) also lifts forward by p->aim, straightening as it comes up
static void arm(int sgn, const Pose *p) {
    float shoulder = 0.06f, elbow = 0.048f, wrist = 0.04f; // limb thickness at each joint
    float aim = sgn < 0 ? p->aim : 0, k = fmaxf(0, 1 - fabsf(aim)/90); // k: 1 hanging, 0 arm straight out (front or back)
    glPushMatrix(); // save current transform
    glTranslatef(sgn*SHOULDER_X, SHOULDER_Y, 0); // out to this shoulder
    glRotatef(sgn*p->out*k, 0, 0, 1); // away from the body
    glRotatef(p->back - aim + (p->run && !aim ? sgn*48*sinf(p->phase) : 0), 1, 0, 0); // back, forward to aim, or swinging against the legs
    if (who == TRINITY) skin(); else clothes(); // her top is sleeveless
    limb(shoulder, elbow - 0.002f, UARM); // upper arm, tucked just inside the forearm
    glTranslatef(0, -UARM, 0); // down to the elbow
    glRotatef(-p->elbow*k, 1, 0, 0); // elbow bent forward
    glRotatef(-sgn*p->turn*k, 0, 1, 0); // forearm turns so the palm faces the thigh
    limb(elbow, wrist, FARM); // forearm
    glTranslatef(0, -FARM, 0); // down to the wrist
    hand(sgn, who != HERO && sgn < 0 ? 75 : 18); // gun hand grips, the others hang relaxed
    if (who != HERO && sgn < 0) pistol();
    glPopMatrix(); // restore transform
}

// assault rifle: butt at the origin, barrel along +z, top of the gun +y. About 0.95 m long
static void rifle(void) {
    colour(0.06f, 0.06f, 0.065f); // black polymer and parkerised steel
    shine(0.25f, 25);
    box(-0.02f, -0.07f, 0.0f, 0.02f, 0.02f, 0.24f, 1);      // stock
    box(-0.022f, -0.03f, 0.24f, 0.022f, 0.05f, 0.5f, 1);    // receiver
    box(-0.015f, -0.13f, 0.3f, 0.015f, -0.03f, 0.345f, 1);  // pistol grip
    box(-0.016f, -0.2f, 0.4f, 0.016f, -0.03f, 0.465f, 1);   // magazine
    box(-0.027f, -0.025f, 0.5f, 0.027f, 0.045f, 0.76f, 1);  // handguard
    box(-0.01f, 0.05f, 0.28f, 0.01f, 0.065f, 0.74f, 1);     // rail along the top
    box(-0.012f, 0.065f, 0.3f, 0.012f, 0.1f, 0.34f, 1);     // rear sight
    box(-0.006f, 0.045f, 0.72f, 0.006f, 0.09f, 0.74f, 1);   // front sight post
    bar(0, 0.01f, 0.76f, 0, 0.01f, 0.95f, 0.009f);         // barrel
    box(-0.012f, -0.002f, 0.92f, 0.012f, 0.022f, 0.96f, 1); // flash hider
}

// arm from the shoulder (sgn 1 left, -1 right) bent so the wrist lands on point w of the chest frame:
// turn toward it, then the law of cosines gives the shoulder and elbow angles for upper arm and forearm
static void reach(int sgn, const float *w) {
    float v[3] = { w[0] - sgn*SHOULDER_X, w[1] - SHOULDER_Y, w[2] }, L1 = UARM, L2 = FARM;
    float fwd = sqrtf(v[0]*v[0] + v[2]*v[2]), d = sqrtf(fwd*fwd + v[1]*v[1]), down, in, bend;
    d = fminf(fmaxf(d, L1 - L2 + 0.05f), 0.98f*(L1 + L2)); // keep it reachable
    down = atan2f(fwd, -v[1]);                                // angle of the target from straight down
    in = acosf((L1*L1 + d*d - L2*L2)/(2*L1*d));               // upper arm dips below that line by this much
    bend = PI - acosf((L1*L1 + L2*L2 - d*d)/(2*L1*L2));       // and the elbow bends forward by this
    glPushMatrix(); // save current transform
    glTranslatef(sgn*SHOULDER_X, SHOULDER_Y, 0); // out to this shoulder
    glRotatef(atan2f(v[0], v[2])*180/PI, 0, 1, 0); // face the target
    glRotatef(-(down - in)*180/PI, 1, 0, 0); // upper arm forward and up
    clothes();
    limb(0.06f, 0.046f, L1);
    glTranslatef(0, -L1, 0); // down to the elbow
    glRotatef(-bend*180/PI, 1, 0, 0);
    limb(0.048f, 0.04f, L2);
    glTranslatef(0, -L2, 0); // down to the wrist
    hand(sgn, 70); // gripping
    glPopMatrix(); // restore transform
}

// agent's arms and rifle (drawn in the chest frame): butt in the right shoulder, tipped up by the aim,
// right hand on the pistol grip, left hand under the handguard. p->aim - 96 is the angle up to the target
static void rifleman(const Pose *p) {
    float e = (p->aim - 96)*PI/180, c = cosf(e), s = sinf(e);
    float b[3] = { -0.12f, SHOULDER_Y - 0.03f, 0.1f }; // butt
    // wrist targets: a point along the bore and below it, raised 7 cm since the hand hangs below the wrist
    float grip[3] = { b[0], b[1] + 0.32f*s - 0.1f*c + 0.07f, b[2] + 0.32f*c + 0.1f*s };   // pistol grip
    float fore[3] = { b[0], b[1] + 0.62f*s - 0.04f*c + 0.07f, b[2] + 0.62f*c + 0.04f*s }; // under the handguard
    reach(-1, grip);
    reach(1, fore);
    glPushMatrix(); // save current transform
    glTranslatef(b[0], b[1], b[2]);
    glRotatef(-e*180/PI, 1, 0, 0); // tip the barrel up
    rifle();
    glPopMatrix(); // restore transform
}

// one leather strap of the shoulder rig from a to b
static void strap(const float *a, const float *b) {
    bar(a[0], a[1], a[2], b[0], b[1], b[2], 0.009f);
}

// hero's shoulder holster rig (drawn in the chest frame): a strap up over each shoulder, crossing in an X
// at the back, holding a pistol in a holster under each arm, lying flat, barrel back and grip forward
static void rig(void) {
    int s;
    for (s = -1; s <= 1; s += 2) {
        float front[] = { s*0.185f, 0.15f, 0.045f }, chest[] = { s*0.13f, 0.3f, 0.055f }, top[] = { s*0.14f, 0.33f, 0 };
        float back[] = { s*0.1f, 0.3f, -0.075f }, cross[] = { 0, 0.19f, -0.125f }, under[] = { s*0.19f, 0.1f, -0.04f };
        colour(0.18f, 0.11f, 0.06f); // brown leather
        shine(0.25f, 20);
        strap(front, chest);
        strap(chest, top);
        strap(top, back);
        strap(back, cross);
        strap(under, cross); // under the arm round to the back
        glPushMatrix(); // save current transform
        glTranslatef(s*0.205f, 0.13f, 0.06f); // under the arm, grip to the front
        glRotatef(90, 1, 0, 0);  // barrel points back
        glRotatef(180, 0, 1, 0); // top of the gun up
        pistol();
        colour(0.18f, 0.11f, 0.06f); // holster round the slide, the grip left out
        shine(0.25f, 20);
        box(-0.024f, -0.235f, 0.02f, 0.024f, -0.07f, 0.09f, 1);
        glPopMatrix(); // restore transform
    }
}

// long coat hanging from the hips (drawn in the hip frame, not leaning with the body), open at the front.
// it parts over the knees, flares and flaps as the body goes back, and never sinks into the roof
static void coat(const Pose *p, float hipY) {
    int i, k, n = 28, rows = 5;              // strips around, bands down
    float knee = THIGH*sinf(p->thigh*PI/180); // how far the knees have gone forward
    float back = sinf(p->lean*PI/180);       // 0 standing, near 1 bent flat back
    float len = 0.75f, gap = (25 + 55*back)*PI/180; // length below the hips, half the front opening: parts in the dodge
    clothes();
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1); // light the inside of the coat too
    for (k = 0; k < rows; k++) {
        glBegin(GL_QUAD_STRIP); // one band all the way round
        for (i = 0; i <= n; i++) {
            float a = gap + (2*PI - 2*gap)*i/n, j; // 0 is straight ahead
            for (j = k; j <= k + 1; j++) {
                float v = j/rows; // 0 at the top, 1 at the hem
                float flap = 0.025f*v*(1 + 2*back)*sinf(4*t + 3*a); // ripple, stronger when flying out
                float r = 0.19f + v*(0.05f + 0.1f*back) + flap;     // flares a little lower down
                float x = r*sinf(a), z = 0.75f*r*cosf(a), y = 0.12f - v*len;
                if (cosf(a) > 0) z += cosf(a)*v*knee;           // front panels ride over the knees
                else z += cosf(a)*v*back*0.5f;                  // back panels swing out behind
                if (y < 0.03f - hipY) y = 0.03f - hipY;          // lie on the roof
                glNormal3f(sinf(a), 0.2f, cosf(a));
                glVertex3f(x, y, z);
            }
        }
        glEnd(); // band finished
    }
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
}

// belt round the waist with a steel buckle (drawn in the waist frame)
static void belt(void) {
    static const float band[] = { 0.166f,-0.045f, 0.168f,-0.02f, 0.166f,0.005f };
    colour(0.03f, 0.03f, 0.03f);
    shine(0.3f, 30);
    squash(band, 3, 0.64f);
    colour(0.6f, 0.62f, 0.65f);
    shine(0.9f, 90); // polished
    box(-0.025f, -0.04f, 0.1f, 0.025f, 0.0f, 0.116f, 1);
}

// Trinity's high neckline: her top rises in a snug band round the base of the neck (drawn in the chest frame)
static void neckline(void) {
    static const float band[] = { 0.064f,0.3f, 0.056f,0.335f, 0.052f,0.365f };
    clothes();
    squash(band, 3, 0.9f);
}

// stand-up collar round the neck and lapels down the front of the coat (drawn in the chest frame)
static void collar(void) {
    static const float ring[] = { 0.072f,0.29f, 0.077f,0.35f, 0.085f,0.395f }; // flares a little at the top, below the jaw
    int s;
    clothes();
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1); // see the inside of the collar and the backs of the lapels
    squash(ring, 3, 0.85f);
    for (s = -1; s <= 1; s += 2) { // lapel: a flat wedge lying just proud of the chest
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
    for (s = -1; s <= 1; s += 2) {
        blob(s*0.074f, 0.108f, -0.005f, 0.009f, 0.024f, 0.015f); // ears, close to the head
        blob(s*0.04f, 0.097f, 0.06f, 0.017f, 0.01f, 0.012f); // cheekbones, low and flat
    }
    blob(0, 0.04f, 0.055f, 0.026f, 0.02f, 0.022f); // chin
    colour(0.62f, 0.38f, 0.36f); // lips
    blob(0, 0.064f, 0.083f, 0.021f, 0.0045f, 0.008f);
    colour(0.06f, 0.05f, 0.04f); // brows
    shine(0.05f, 10);
    for (s = -1; s <= 1; s += 2)
        blob(s*0.034f, 0.146f, 0.088f, 0.024f, 0.0055f, 0.009f);
    if (who == SHOOTER) colour(0.45f, 0.12f, 0.08f); // shooter: rust red knit cap
    else colour(0.05f, 0.04f, 0.035f); // hero: short dark hair
    shine(who == SHOOTER ? 0.02f : who == TRINITY ? 0.7f : 0.25f, 20); // her hair slicked back and glossy
    glPushMatrix(); // save current transform
    glTranslatef(0, who == SHOOTER ? 0.13f : 0.12f, who == SHOOTER ? -0.006f : -0.006f); // over the skull
    glRotatef(who == SHOOTER ? -20 : -30, 1, 0, 0); // tilt: hairline up off the brow at the front, down to the nape behind
    if (who == SHOOTER) glScalef(0.094f, 0.14f, 0.112f); // knit cap sits lower and looser
    else glScalef(0.088f, 0.131f, 0.113f); // hair: a close crop, a centimetre or so proud of the skull
    revolve(cap, 5, 20, 1, 1);
    glPopMatrix(); // restore transform
    if (who == SHOOTER) { // no glasses
        glPopMatrix(); // restore transform
        return;
    }
    colour(0.02f, 0.02f, 0.02f); // sunglasses
    shine(0.9f, 80); // very glossy
    for (s = -1; s <= 1; s += 2) {
        if (who == TRINITY) blob(s*0.033f, 0.122f, 0.098f, 0.021f, 0.01f, 0.006f); // small oval lens
        else blob(s*0.035f, 0.122f, 0.098f, 0.027f, 0.016f, 0.007f); // lens
        bar(s*0.06f, 0.124f, 0.09f, s*0.079f, 0.122f, 0, 0.003f); // arm back to the ear
    }
    bar(-0.012f, 0.126f, 0.104f, 0.012f, 0.126f, 0.104f, 0.003f); // bridge
    glPopMatrix(); // restore transform
}

// the body of whoever who is, in pose p, feet on the floor at the origin, facing +z
static void body(const Pose *p0) {
    static const float hips[] = { 0,-0.1f, 0.13f,-0.08f, 0.175f,0, 0.168f,0.13f };
    static const float belly[] = { 0.16f,-0.03f, 0.155f,0.1f, 0.17f,0.2f };
    static const float chest[] = { 0.165f,-0.03f, 0.19f,0.1f, 0.2f,0.21f, 0.212f,0.27f, 0.16f,0.325f, 0.06f,0.355f }; // up to the shoulders
    Pose p = *p0, legs[2] = { *p0, *p0 }; // legs[0] left, legs[1] right
    float a = p.thigh*PI/180, b = p.shin*PI/180, hipY = ANKLE + THIGH*cosf(a) + SHIN*cosf(b), slide = SHIN*sinf(b) - THIGH*sinf(a);
    float twist = p.run ? 8*sinf(p.phase) : 0; // shoulders turn with the arms
    int i;
    if (p.run) { // each leg on its own half of the stride
        hipY = 0;
        slide = 0;
        for (i = 0; i < 2; i++) {
            float ph = p.phase + i*PI, c = cosf(ph);
            float swing = c > 0 ? c : 0, stance = c < 0 ? -c : 0;    // leg coming through, or carrying the body
            float h = 12 + 44*sinf(ph);                               // hip: well forward, and back behind
            float k = 20 + 105*powf(swing, 1.3f) + 25*stance*stance;  // knee folds high through the swing, and
            float hr = h*PI/180, sr = (h - k)*PI/180;                 // gives as it takes the weight
            legs[i].thigh = h;
            legs[i].shin = k - h;
            legs[i].ankle = sinf(ph) < 0 ? -45*sinf(ph) : -15*sinf(ph); // toes drive off behind, lift in front
            hipY = fmaxf(hipY, ANKLE + THIGH*cosf(hr) + SHIN*cosf(sr)); // the planted foot holds the body up
        }
        // between one foot leaving and the other landing both are off the ground: thrown up into the air,
        // highest at the handover, then the bent knee lets it sink back down mid-stance. That's the weight
        hipY += 0.08f*powf(fabsf(sinf(p.phase)), 4);
    }
    plain(1); // figure uses plain colours
    glPushMatrix(); // save current transform
    // hips sit wherever the bent legs put them, so the feet never slide
    glTranslatef(0, hipY, slide);
    leg(1, &legs[0]);
    leg(-1, &legs[1]);
    if (who == HERO) coat(&p, hipY);
    glRotatef(-p.lean, 1, 0, 0); // upper body bends back at the hips
    clothes();
    squash(hips, 4, 0.68f);
    glTranslatef(0, WAIST, 0); // up to the waist
    glRotatef(twist/2, 0, 1, 0); // waist takes half the turn
    squash(belly, 3, 0.62f);
    if (who == HERO) belt();
    clothes(); // back from the buckle's steel
    glTranslatef(0, CHEST, 0); // up to the base of the chest
    glRotatef(twist/2, 0, 1, 0); // chest the rest
    squash(chest, 6, 0.6f);
    if (who == HERO) { collar(); rig(); }
    if (who == TRINITY) neckline();
    if (who == AGENT) rifleman(&p);
    else { arm(1, &p); arm(-1, &p); }
    glRotatef(-twist, 0, 1, 0); // head keeps looking ahead
    head(p.nod);
    glPopMatrix(); // restore transform
    shine(0, 1); // no highlights for the rest of the scene
    noTint();
    plain(0);
}

// figure kind (HERO, SHOOTER or AGENT) in its pose for the scene clock, feet planted on the roof at (x,z),
// facing yaw degrees (0 faces +z). Agents ignore yaw: they turn to track the helicopter
void figure(float x, float z, float yaw, int kind) {
    Pose p;
    who = kind;
    p = who == SHOOTER ? shooterPose(t) : who == AGENT ? agentPose(t, x, z, &yaw) : poseAt(t);
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // to the feet
    glRotatef(yaw, 0, 1, 0); // face the right way
    body(&p);
    glPopMatrix(); // restore transform
}

// figure kind (TRINITY or CHASER) at the origin facing +z. Running if phase isn't 0: phase is radians
// through the stride (one stride is two steps), and the arms pump against the legs. Standing otherwise
void runner(int kind, float phase) {
    Pose p = STAND;
    who = kind;
    if (phase) {
        p.run = 1;
        p.phase = phase;
        p.lean = -16;                // leaning into it
        p.out = 8;
        p.elbow = 90; p.turn = 15;   // forearms up, bent square at the elbow
        p.nod = -10;                 // chin level against the lean
    }
    body(&p);
}
