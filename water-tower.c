// wooden water tower on braced steel stilts
#include "bullet.h"

// tank radius r, height h, hoops and cone roof, on legs metres of stilts
void waterTower(float x, float z, float r, float h, float legs) {
    float eave = 0.15f, peak = 0.7f*r;         // roof overhang, cone height
    float band = 0.03f;                        // hoop tube radius
    float tank[] = { 0,0, r,0, r,h };          // floor, staves
    float roof[] = { r,h, r+eave,h, 0,h+peak }; // eave, cone
    float a = 0.75f*r;                         // legs at corners of this square
    float mid = legs/2, top = legs - 0.2f;     // brace cross and end
    float braceR = 0.03f, deck = 0.15f;
    int i, hoops = 5;
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.35f, 0.33f, 0.3f); // painted steel
    for (i = 0; i < 4; i++) { // one side at a time
        glPushMatrix();
        glRotatef(90*i, 0, 1, 0);
        glTranslatef(a, 0, a); // to the corner
        cylinder(0.08f, legs, 8); // leg
        glPopMatrix();
        glPushMatrix();
        glRotatef(90*i, 0, 1, 0);
        bar(-a, 0.3f, a, a, mid, a, braceR); // X brace, lower
        bar(a, 0.3f, a, -a, mid, a, braceR);
        bar(-a, mid, a, a, top, a, braceR); // X brace, upper
        bar(a, mid, a, -a, top, a, braceR);
        bar(-a, mid, a, a, mid, a, 0.04f); // tie
        glPopMatrix();
    }
    use(WOOD);
    noTint();
    box(-r, legs, -r, r, legs + deck, r, 1); // deck
    glTranslatef(0, legs + deck, 0);
    revolve(tank, 3, 32, 4, 1/h);
    use(METAL);
    colour(0.3f, 0.28f, 0.26f);
    for (i = 1; i <= hoops; i++) { // evenly up the tank
        glPushMatrix();
        glTranslatef(0, h*i/(hoops + 1), 0);
        torus(r + 0.4f*band, band, 2*PI, 40, 8, 4, 1); // hoop torus hugging the staves
        glPopMatrix();
    }
    use(ROOFTEX);
    colour(0.8f, 0.8f, 0.8f); // tar paper, darker than the floor
    revolve(roof, 3, 32, 4, 0.5f);
    use(METAL);
    glTranslatef(0, h + peak, 0);
    ball(0.08f); // finial
    noTint();
    glPopMatrix();
}
