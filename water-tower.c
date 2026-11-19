// wooden water tower on braced steel stilts
#include "bullet.h"

// tank of radius r and height h with steel hoops and a cone roof, on stilts legs metres tall
void waterTower(float x, float z, float r, float h, float legs) {
    float tank[] = { 0,0, r,0, r,h }; // floor then staves
    float roof[] = { r,h, r+0.15f,h, 0,h+0.7f*r }; // eave underside then cone
    float hoop[] = { r,0, r+0.03f,0, r+0.03f,0.06f, r,0.06f }; // thin band around the tank
    float a = 0.75f*r; // legs sit at the corners of this square
    int i;
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.35f, 0.33f, 0.3f);
    for (i = 0; i < 4; i++) { // one side of the stand at a time
        glPushMatrix(); // save current transform
        glRotatef(90*i, 0, 1, 0); // turn to this side
        glTranslatef(a, 0, a); // out to the corner
        cylinder(0.08f, legs, 8); // leg
        glPopMatrix(); // restore transform
        glPushMatrix(); // save current transform
        glRotatef(90*i, 0, 1, 0); // turn to this side
        bar(-a, 0.3f, a, a, legs/2, a, 0.03f); // X brace, lower half
        bar(a, 0.3f, a, -a, legs/2, a, 0.03f);
        bar(-a, legs/2, a, a, legs - 0.2f, a, 0.03f); // X brace, upper half
        bar(a, legs/2, a, -a, legs - 0.2f, a, 0.03f);
        bar(-a, legs/2, a, a, legs/2, a, 0.04f); // tie at mid height
        glPopMatrix(); // restore transform
    }
    use(WOOD);
    colour(1, 1, 1);
    box(-r, legs, -r, r, legs + 0.15f, r, 1); // deck
    glTranslatef(0, legs + 0.15f, 0); // up onto the deck
    revolve(tank, 3, 32, 4, 1/h);
    use(METAL);
    colour(0.3f, 0.28f, 0.26f);
    for (i = 1; i < 6; i++) { // five hoops, evenly spaced
        glPushMatrix(); // save current transform
        glTranslatef(0, h*i/6, 0); // up to this hoop
        revolve(hoop, 4, 32, 4, 1);
        glPopMatrix(); // restore transform
    }
    use(ROOFTEX);
    colour(0.8f, 0.8f, 0.8f);
    revolve(roof, 3, 32, 4, 0.5f);
    use(METAL);
    glTranslatef(0, h + 0.7f*r, 0); // up to the peak
    ball(0.08f); // finial
    colour(1, 1, 1);
    glPopMatrix(); // restore transform
}
