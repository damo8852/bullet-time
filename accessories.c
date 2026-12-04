// roof props: AC units, turbine vents, mushroom vents, goosenecks, antennas
#include "bullet.h"

// louvred AC box with fan on top, turned rot degrees
void acUnit(float x, float z, float rot) {
    static const float grille[] = { 0.45f,0, 0,0 }; // flat disc facing up
    float w = 1.0f, d = 0.6f, h = 1.3f;          // half width, half depth, height
    float skid = 0.1f, lid = 0.08f, lip = 0.05f; // thicknesses, overhang
    float fanR = 0.5f, fanH = 0.15f;             // fan shroud
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(rot, 0, 1, 0);
    use(LOUVER);
    box(-w, skid, -d, w, h, d, 1.2f); // body
    use(METAL);
    colour(0.55f, 0.55f, 0.5f); // weathered sheet metal
    box(-w-lip, 0, -d-lip, w+lip, skid, d+lip, 1); // skid
    box(-w-lip, h, -d-lip, w+lip, h+lid, d+lip, 1); // lid
    glTranslatef(0.35f, h + lid, 0); // fan off to one side
    cylinder(fanR, fanH, 24); // shroud
    glTranslatef(0, fanH - 0.03f, 0); // grille below the rim
    use(LOUVER);
    colour(0.4f, 0.4f, 0.4f);
    revolve(grille, 2, 24, 1, 3); // louver stripes become rings
    noTint();
    glPopMatrix();
}

// turbine vent, head spins at rate degrees/s
void turbine(float x, float z, float rate) {
    static const float head[] = { 0.12f,0.5f, 0.28f,0.58f, 0.32f,0.75f, 0.24f,0.9f, 0,0.97f }; // from pipe top
    float pipeR = 0.12f, pipeH = 0.5f;
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.6f, 0.6f, 0.6f); // galvanised steel
    cylinder(pipeR, pipeH, 12); // pipe
    glPushMatrix(); // collar torus at the top
    glTranslatef(0, pipeH, 0);
    torus(pipeR + 0.01f, 0.025f, 2*PI, 24, 8, 2, 1);
    glPopMatrix();
    glRotatef(rate*t, 0, 1, 0); // spin on the scene clock
    glMatrixMode(GL_TEXTURE);
    glRotatef(90, 0, 0, 1); // streaks upright, read as fins (no extra geometry)
    glMatrixMode(GL_MODELVIEW);
    revolve(head, 5, 24, 12, 1);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity(); // undo for everything else
    glMatrixMode(GL_MODELVIEW);
    noTint();
    glPopMatrix();
}

// mushroom cap vent
void vent(float x, float z) {
    static const float prof[] = { 0.15f,0, 0.15f,0.6f, 0.4f,0.65f, 0.42f,0.72f, 0,0.85f }; // pipe, cap
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.45f, 0.45f, 0.42f); // dull steel
    revolve(prof, 5, 20, 2, 1);
    glTranslatef(0, 0.685f, 0); // rolled lip torus on the cap
    torus(0.41f, 0.035f, 2*PI, 24, 8, 2, 1);
    noTint();
    glPopMatrix();
}

// gooseneck vent: pipe bends over in a half torus and points down (keeps rain out), turned rot degrees
void gooseneck(float x, float z, float rot) {
    float r = 0.09f, bend = 0.22f, h = 1.1f; // pipe radius, bend radius, height
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(rot, 0, 1, 0);
    use(METAL);
    colour(0.5f, 0.5f, 0.47f);
    cylinder(r, h, 14); // up
    glPushMatrix();
    glTranslatef(bend, h, 0); // bend middle, beside pipe top
    glRotatef(-90, 1, 0, 0);  // stand torus up
    glRotatef(180, 0, 0, 1);  // start at pipe top
    torus(bend, r, PI, 16, 12, 1, 1); // up, over, down
    glPopMatrix();
    glTranslatef(2*bend, h - 0.35f, 0);
    cylinder(r, 0.35f, 14); // short drop
    torus(r, 0.015f, 2*PI, 16, 6, 1, 1); // lip at the open end
    noTint();
    glPopMatrix();
}

// mast h tall with cross arms, blinking red light on top
void antenna(float x, float z, float h) {
    float period = 2, onTime = 0.3f;              // blink every 2 s, on 0.3 s
    float phase = t - period*floorf(t/period);    // right for negative t too (rewind)
    float blink = phase < onTime ? 1 : 0;
    float low = h - 1.5f, high = h - 0.8f;        // cross arm heights
    float armR = 0.025f;
    GLfloat glow[] = { blink, 0, 0, 1 }, off[] = { 0, 0, 0, 1 };
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.5f, 0.5f, 0.5f);
    cylinder(0.15f, 0.3f, 12); // base collar
    glPushMatrix(); // rim torus on the collar
    glTranslatef(0, 0.3f, 0);
    torus(0.14f, 0.02f, 2*PI, 20, 6, 1, 1);
    glPopMatrix();
    cylinder(0.05f, h, 10); // mast
    bar(-0.8f, low, 0, 0.8f, low, 0, armR); // long arm
    bar(-0.5f, high, 0, 0.5f, high, 0, armR); // short arms, both ways
    bar(0, high, -0.5f, 0, high, 0.5f, armR);
    plain(1);
    colour(0.5f, 0.05f, 0.05f); // dark red when off
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glow); // emission: glows without a light
    glTranslatef(0, h, 0);
    ball(0.1f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, off);
    plain(0);
    noTint();
    glPopMatrix();
}
