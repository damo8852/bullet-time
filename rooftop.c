// roof floor, parapet with railings, and the layout of everything on the roof
#include "bullet.h"

// tar floor, split into tiles so the lighting varies across it
static void floorTiles(void) {
    int i, j, n = 30;
    float e = ROOF - WALL, s = 2*e/n; // floor edge and tile size
    use(ROOFTEX);
    glNormal3f(0, 1, 0); // floor faces upward
    glBegin(GL_QUADS); // start the tiles
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            float x = -e + i*s, z = -e + j*s;
            glTexCoord2f(x/4, z/4);         glVertex3f(x, 0, z);
            glTexCoord2f(x/4, (z+s)/4);     glVertex3f(x, 0, z+s);
            glTexCoord2f((x+s)/4, (z+s)/4); glVertex3f(x+s, 0, z+s);
            glTexCoord2f((x+s)/4, z/4);     glVertex3f(x+s, 0, z);
        }
    glEnd(); // tiles finished
}

// building sides, parapet wall, concrete cap and railing
static void ledge(void) {
    float r = ROOF, w = WALL, c = 0.05f, top = PARA + 0.1f, in = r - w/2;
    int i, k, n = 15;
    use(BRICK);
    walls(-r, -40, -r, r, 0, r, 0.8f); // facade dropping to the street
    box(-r, 0, -r, r, PARA, -r+w, 0.8f); // parapet, four sides
    box(-r, 0, r-w, r, PARA, r, 0.8f);
    box(-r, 0, -r+w, -r+w, PARA, r-w, 0.8f);
    box(r-w, 0, -r+w, r, PARA, r-w, 0.8f);
    use(CONCRETE);
    box(-r-c, PARA, -r-c, r+c, top, -r+w+c, 2); // cap overhangs a little
    box(-r-c, PARA, r-w-c, r+c, top, r+c, 2);
    box(-r-c, PARA, -r+w+c, -r+w+c, top, r-w-c, 2);
    box(r-w-c, PARA, -r+w+c, r+c, top, r-w-c, 2);

    use(METAL);
    colour(0.5f, 0.5f, 0.55f);
    for (k = 0; k < 4; k++) { // one side at a time
        glPushMatrix(); // save current transform
        glRotatef(90*k, 0, 1, 0); // turn to this side
        for (i = 0; i <= n; i++) { // posts
            glPushMatrix(); // save current transform
            glTranslatef(-in + 2*in*i/n, top, in); // next post along
            cylinder(0.03f, 1.0f, 8);
            glPopMatrix(); // restore transform
        }
        bar(-in, top + 0.5f, in, in, top + 0.5f, in, 0.025f); // mid rail
        bar(-in, top + 1.0f, in, in, top + 1.0f, in, 0.035f); // hand rail
        glPopMatrix(); // restore transform
    }
    colour(1, 1, 1);
}

// the whole roof: floor, ledge, and every prop in its place
void rooftop(void) {
    floorTiles();
    ledge();
    acUnit(-9, -10, 0);
    acUnit(-5.5f, -10, 0);
    acUnit(10, 7, 90);
    turbine(-11, 4, 160);
    turbine(-11, 6, 130);
    turbine(6, -11, 145);
    vent(3, 11);
    vent(5, 12);
    vent(-3, -12);
    antenna(11.5f, -11.5f, 7);
    antenna(-12, 11.5f, 5);
    waterTower(10, -3, 1.6f, 3.2f, 3.5f);
    waterTower(-10, -1, 1.3f, 2.6f, 2.5f);
}
