// rooftop props: AC units, turbine vents, mushroom vents, antennas
#include "bullet.h"

// louvred AC box with a fan housing on top, turned rot degrees
void acUnit(float x, float z, float rot) {
    static const float grille[] = { 0.45f,0, 0,0 }; // flat disc facing up
    float w = 1.0f, d = 0.6f, h = 1.3f;          // half width, half depth, height of the body
    float skid = 0.1f, lid = 0.08f, lip = 0.05f; // skid and lid thickness, how far they stick out
    float fanR = 0.5f, fanH = 0.15f;             // fan shroud size
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    glRotatef(rot, 0, 1, 0); // spin about y axis
    use(LOUVER);
    box(-w, skid, -d, w, h, d, 1.2f); // body
    use(METAL);
    colour(0.55f, 0.55f, 0.5f); // weathered sheet metal
    box(-w-lip, 0, -d-lip, w+lip, skid, d+lip, 1); // skid
    box(-w-lip, h, -d-lip, w+lip, h+lid, d+lip, 1); // lid
    glTranslatef(0.35f, h + lid, 0); // fan sits on the lid, off to one side
    cylinder(fanR, fanH, 24); // fan shroud
    glTranslatef(0, fanH - 0.03f, 0); // grille just below the shroud rim
    use(LOUVER);
    colour(0.4f, 0.4f, 0.4f); // dark grille
    revolve(grille, 2, 24, 1, 3); // stripes along the radius become rings
    noTint();
    glPopMatrix(); // restore transform
}

// turbine vent on a short pipe, its head spinning at rate degrees per second
void turbine(float x, float z, float rate) {
    static const float head[] = { 0.12f,0.5f, 0.28f,0.58f, 0.32f,0.75f, 0.24f,0.9f, 0,0.97f }; // starts at the top of the pipe
    float pipeR = 0.12f, pipeH = 0.5f;
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.6f, 0.6f, 0.6f); // bright galvanised steel
    cylinder(pipeR, pipeH, 12); // pipe
    glRotatef(rate*t, 0, 1, 0); // spin with the scene clock
    glMatrixMode(GL_TEXTURE); // edit texture matrix
    glRotatef(90, 0, 0, 1); // turn the metal streaks upright so they look like fins
    glMatrixMode(GL_MODELVIEW); // back to modelview
    revolve(head, 5, 24, 12, 1);
    glMatrixMode(GL_TEXTURE); // edit texture matrix
    glLoadIdentity(); // undo the turn for everything else
    glMatrixMode(GL_MODELVIEW); // back to modelview
    noTint();
    glPopMatrix(); // restore transform
}

// mushroom cap vent
void vent(float x, float z) {
    static const float prof[] = { 0.15f,0, 0.15f,0.6f, 0.4f,0.65f, 0.42f,0.72f, 0,0.85f }; // pipe, then cap
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.45f, 0.45f, 0.42f); // dull steel
    revolve(prof, 5, 20, 2, 1);
    noTint();
    glPopMatrix(); // restore transform
}

// mast h metres tall with cross arms and a blinking red light on top
void antenna(float x, float z, float h) {
    float period = 2, onTime = 0.3f;              // light blinks every 2 s, on for 0.3 s
    float phase = t - period*floorf(t/period);    // time into the current blink, also right for negative t
    float blink = phase < onTime ? 1 : 0;
    float low = h - 1.5f, high = h - 0.8f;        // heights of the two sets of cross arms
    float armR = 0.025f;                          // cross arm thickness
    GLfloat glow[] = { blink, 0, 0, 1 }, off[] = { 0, 0, 0, 1 };
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.5f, 0.5f, 0.5f); // plain steel
    cylinder(0.15f, 0.3f, 12); // base collar
    cylinder(0.05f, h, 10); // mast
    bar(-0.8f, low, 0, 0.8f, low, 0, armR); // long cross arm
    bar(-0.5f, high, 0, 0.5f, high, 0, armR); // short cross arms, one each way
    bar(0, high, -0.5f, 0, high, 0.5f, armR);
    glDisable(GL_TEXTURE_2D); // plain colour for the light
    colour(0.5f, 0.05f, 0.05f); // dark red when off
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glow); // glows on its own when on
    glTranslatef(0, h, 0); // up to the top
    ball(0.1f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, off); // stop glowing
    glEnable(GL_TEXTURE_2D);
    noTint();
    glPopMatrix(); // restore transform
}
