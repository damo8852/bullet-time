// rooftop props: AC units, turbine vents, mushroom vents, antennas
#include "bullet.h"

// louvred AC box with a fan housing on top, turned rot degrees
void acUnit(float x, float z, float rot) {
    static const float grille[] = { 0.45f,0, 0,0 }; // flat disc facing up
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    glRotatef(rot, 0, 1, 0); // spin about y axis
    use(LOUVER);
    box(-1.0f, 0.1f, -0.6f, 1.0f, 1.3f, 0.6f, 1.2f); // body
    use(METAL);
    colour(0.55f, 0.55f, 0.5f);
    box(-1.05f, 0, -0.65f, 1.05f, 0.1f, 0.65f, 1); // skid
    box(-1.05f, 1.3f, -0.65f, 1.05f, 1.38f, 0.65f, 1); // lid
    glTranslatef(0.35f, 1.38f, 0); // up onto the lid
    cylinder(0.5f, 0.15f, 24); // fan shroud
    glTranslatef(0, 0.12f, 0); // just below the shroud rim
    use(LOUVER);
    colour(0.4f, 0.4f, 0.4f);
    revolve(grille, 2, 24, 1, 3); // stripes along the radius become rings
    colour(1, 1, 1);
    glPopMatrix(); // restore transform
}

// turbine vent on a short pipe, its head spinning at rate degrees per second
void turbine(float x, float z, float rate) {
    static const float head[] = { 0.12f,0.5f, 0.28f,0.58f, 0.32f,0.75f, 0.24f,0.9f, 0,0.97f };
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.6f, 0.6f, 0.6f);
    cylinder(0.12f, 0.5f, 12); // pipe
    glRotatef(rate*t, 0, 1, 0); // spin with the scene clock
    glMatrixMode(GL_TEXTURE); // edit texture matrix
    glRotatef(90, 0, 0, 1); // turn the metal streaks upright so they look like fins
    glMatrixMode(GL_MODELVIEW); // back to modelview
    revolve(head, 5, 24, 12, 1);
    glMatrixMode(GL_TEXTURE); // edit texture matrix
    glLoadIdentity(); // undo the turn for everything else
    glMatrixMode(GL_MODELVIEW); // back to modelview
    colour(1, 1, 1);
    glPopMatrix(); // restore transform
}

// mushroom cap vent
void vent(float x, float z) {
    static const float prof[] = { 0.15f,0, 0.15f,0.6f, 0.4f,0.65f, 0.42f,0.72f, 0,0.85f };
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.45f, 0.45f, 0.42f);
    revolve(prof, 5, 20, 2, 1);
    colour(1, 1, 1);
    glPopMatrix(); // restore transform
}

// mast h metres tall with cross arms and a blinking red light on top
void antenna(float x, float z, float h) {
    float phase = t - 2*floorf(t/2); // time into the current 2 s cycle, also right for negative t
    float blink = phase < 0.3f ? 1 : 0; // light on for the first 0.3 s
    GLfloat glow[] = { blink, 0, 0, 1 }, off[] = { 0, 0, 0, 1 };
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.5f, 0.5f, 0.5f);
    cylinder(0.15f, 0.3f, 12); // base collar
    cylinder(0.05f, h, 10); // mast
    bar(-0.8f, h - 1.5f, 0, 0.8f, h - 1.5f, 0, 0.025f); // cross arms
    bar(-0.5f, h - 0.8f, 0, 0.5f, h - 0.8f, 0, 0.025f);
    bar(0, h - 0.8f, -0.5f, 0, h - 0.8f, 0.5f, 0.025f);
    glDisable(GL_TEXTURE_2D); // plain colour for the light
    colour(0.5f, 0.05f, 0.05f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glow); // glows on its own when on
    glTranslatef(0, h, 0); // up to the top
    ball(0.1f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, off); // stop glowing
    glEnable(GL_TEXTURE_2D);
    colour(1, 1, 1);
    glPopMatrix(); // restore transform
}
