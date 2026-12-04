// roof floor, parapet with railings, and the layout of everything on the roof
#include "bullet.h"

// tar floor, split into tiles so the lighting varies across it
static void floorTiles(void) {
    int i, j, n = 30;                 // n by n tiles
    float e = ROOF - WALL, s = 2*e/n; // floor edge and tile size
    float rep = 4;                    // texture repeats every 4 metres
    use(ROOFTEX);
    glNormal3f(0, 1, 0); // floor faces upward
    glBegin(GL_QUADS); // start the tiles
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            float x = -e + i*s, z = -e + j*s;
            glTexCoord2f(x/rep, z/rep);         glVertex3f(x, 0, z);
            glTexCoord2f(x/rep, (z+s)/rep);     glVertex3f(x, 0, z+s);
            glTexCoord2f((x+s)/rep, (z+s)/rep); glVertex3f(x+s, 0, z+s);
            glTexCoord2f((x+s)/rep, z/rep);     glVertex3f(x+s, 0, z);
        }
    glEnd(); // tiles finished
}

// building sides, parapet wall, concrete cap and railing
static void ledge(void) {
    float r = ROOF, w = WALL;
    float c = 0.05f, top = PARA + 0.1f; // cap overhang, and top of the 10 cm cap
    float in = r - w/2;                 // railing runs along the middle of the wall
    float brick = 0.8f, street = 40;    // brick texture size, height of the building
    float railH = 1.0f;                 // railing height above the cap
    int i, k, n = 15;                   // n gaps between posts on each side
    use(BRICK);
    walls(-r, -street, -r, r, 0, r, brick); // facade dropping to the street
    box(-r, 0, -r, r, PARA, -r+w, brick); // parapet, four sides
    box(-r, 0, r-w, r, PARA, r, brick);
    box(-r, 0, -r+w, -r+w, PARA, r-w, brick);
    box(r-w, 0, -r+w, r, PARA, r-w, brick);
    use(CONCRETE);
    box(-r-c, PARA, -r-c, r+c, top, -r+w+c, 2); // cap overhangs a little
    box(-r-c, PARA, r-w-c, r+c, top, r+c, 2);
    box(-r-c, PARA, -r+w+c, -r+w+c, top, r-w-c, 2);
    box(r-w-c, PARA, -r+w+c, r+c, top, r-w-c, 2);

    use(METAL);
    colour(0.5f, 0.5f, 0.55f); // blue-grey steel
    for (k = 0; k < 4; k++) { // one side at a time
        glPushMatrix(); // save current transform
        glRotatef(90*k, 0, 1, 0); // turn to this side
        for (i = 0; i <= n; i++) { // posts
            glPushMatrix(); // save current transform
            glTranslatef(-in + 2*in*i/n, top, in); // next post along
            cylinder(0.03f, railH, 8);
            glPopMatrix(); // restore transform
        }
        bar(-in, top + railH/2, in, in, top + railH/2, in, 0.025f); // mid rail
        bar(-in, top + railH, in, in, top + railH, in, 0.035f); // hand rail
        glPopMatrix(); // restore transform
    }
    noTint();
}

// the whole roof: floor, ledge, and every prop in its place
void rooftop(void) {
    glEnable(GL_STENCIL_TEST); // mark the floor (stencil 1) so shadows land only on it
    glStencilFunc(GL_ALWAYS, 1, ~0u);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    floorTiles();
    glDisable(GL_STENCIL_TEST);
    ledge();
    roofProps();
}

// everything standing on the roof; also drawn flattened for the shadows
void roofProps(void) {
    acUnit(-9, -10, 0);
    acUnit(-5.5f, -10, 0);
    acUnit(10, 7, 90);
    turbine(-11, 4, 160);
    turbine(-11, 6, 130);
    turbine(6, -11, 145);
    vent(3, 11);
    vent(5, 12);
    vent(-3, -12);
    gooseneck(-7, 11, 0);
    gooseneck(-13, -6, 90);
    antenna(11.5f, -11.5f, 7);
    antenna(-12, 11.5f, 5);
    waterTower(10, -3, 1.6f, 3.2f, 3.5f);
    waterTower(-10, -1, 1.3f, 2.6f, 2.5f);
}
