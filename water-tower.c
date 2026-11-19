// wooden water tower on braced steel stilts
#include "bullet.h"

// tank of radius r and height h with steel hoops and a cone roof, on stilts legs metres tall
void waterTower(float x, float z, float r, float h, float legs) {
    float eave = 0.15f, peak = 0.7f*r;         // roof overhang, and how high the cone rises
    float band = 0.03f, bandH = 0.06f;         // hoop thickness and height
    float tank[] = { 0,0, r,0, r,h };          // floor then staves
    float roof[] = { r,h, r+eave,h, 0,h+peak }; // eave underside then cone
    float hoop[] = { r,0, r+band,0, r+band,bandH, r,bandH }; // thin band around the tank
    float a = 0.75f*r;                         // legs sit at the corners of this square
    float mid = legs/2, top = legs - 0.2f;     // where the braces cross over and end
    float braceR = 0.03f, deck = 0.15f;        // brace thickness, deck thickness
    int i, hoops = 5;
    glPushMatrix(); // save current transform
    glTranslatef(x, 0, z); // move onto the roof
    use(METAL);
    colour(0.35f, 0.33f, 0.3f); // dark painted steel
    for (i = 0; i < 4; i++) { // one side of the stand at a time
        glPushMatrix(); // save current transform
        glRotatef(90*i, 0, 1, 0); // turn to this side
        glTranslatef(a, 0, a); // out to the corner
        cylinder(0.08f, legs, 8); // leg
        glPopMatrix(); // restore transform
        glPushMatrix(); // save current transform
        glRotatef(90*i, 0, 1, 0); // turn to this side
        bar(-a, 0.3f, a, a, mid, a, braceR); // X brace, lower half
        bar(a, 0.3f, a, -a, mid, a, braceR);
        bar(-a, mid, a, a, top, a, braceR); // X brace, upper half
        bar(a, mid, a, -a, top, a, braceR);
        bar(-a, mid, a, a, mid, a, 0.04f); // tie at mid height
        glPopMatrix(); // restore transform
    }
    use(WOOD);
    noTint();
    box(-r, legs, -r, r, legs + deck, r, 1); // deck
    glTranslatef(0, legs + deck, 0); // up onto the deck
    revolve(tank, 3, 32, 4, 1/h);
    use(METAL);
    colour(0.3f, 0.28f, 0.26f); // darker steel for the hoops
    for (i = 1; i <= hoops; i++) { // evenly spaced up the tank
        glPushMatrix(); // save current transform
        glTranslatef(0, h*i/(hoops + 1), 0); // up to this hoop
        revolve(hoop, 4, 32, 4, 1);
        glPopMatrix(); // restore transform
    }
    use(ROOFTEX);
    colour(0.8f, 0.8f, 0.8f); // tar paper, a little darker than the floor
    revolve(roof, 3, 32, 4, 0.5f);
    use(METAL);
    glTranslatef(0, h + peak, 0); // up to the peak
    ball(0.08f); // finial
    noTint();
    glPopMatrix(); // restore transform
}
