// the city around the roof: blocks of towers with rows of windows, and the street far below
#include "bullet.h"

#define STREET 40.0f // our roof is this far above the street
#define BLOCK  38.0f // city grid spacing: building plus street
#define REACH  5     // blocks out from ours in each direction
#define FLOOR  3.5f  // storey height, for the window rows
#define BAY    3.0f  // window spacing along a wall

// small repeatable random numbers, so the city is the same every run: 0 to 1
static unsigned seed;
static float rnd(void) {
    seed = seed*1103515245u + 12345u;
    return (seed >> 16 & 0x7fff)/32767.0f;
}

// rows of dark glass windows on the wall from (x0,z0) to (x1,z1), from y0 up to y1, facing out along (nx,nz)
static void windows(float x0, float z0, float x1, float z1, float y0, float y1, float nx, float nz) {
    float len = sqrtf((x1 - x0)*(x1 - x0) + (z1 - z0)*(z1 - z0)), dx = (x1 - x0)/len, dz = (z1 - z0)/len;
    float y, s, w = 0.8f, h = 1.1f; // half the window width, window height
    glNormal3f(nx, 0, nz);
    glBegin(GL_QUADS); // all the windows on this wall
    for (y = y0 + 1.2f; y + h < y1 - 0.5f; y += FLOOR)
        for (s = BAY; s < len - BAY/2; s += BAY) {
            float x = x0 + dx*s + 0.05f*nx, z = z0 + dz*s + 0.05f*nz; // just proud of the wall
            float g = 0.12f + 0.2f*rnd(); // some panes catch more sky than others
            colour(g*0.8f, g, g*0.9f);
            glVertex3f(x - w*dx, y, z - w*dz);
            glVertex3f(x + w*dx, y, z + w*dz);
            glVertex3f(x + w*dx, y + h, z + w*dz);
            glVertex3f(x - w*dx, y + h, z - w*dz);
        }
    glEnd(); // windows finished
}

// one tower: footprint (x0,z0)-(x1,z1), from the street up to top (roof level is y = 0)
static void tower(float x0, float z0, float x1, float z1, float top) {
    float y0 = -STREET;
    use(rnd() < 0.5f ? BRICK : CONCRETE);
    colour(0.75f + 0.25f*rnd(), 0.75f + 0.25f*rnd(), 0.75f + 0.2f*rnd()); // each building a slightly different shade
    box(x0, y0, z0, x1, top, z1, 3);
    if (rnd() < 0.6f) { // lift room on the roof
        float cx = x0 + (x1 - x0)*(0.2f + 0.4f*rnd()), cz = z0 + (z1 - z0)*(0.2f + 0.4f*rnd());
        use(CONCRETE);
        box(cx, top, cz, cx + 4, top + 3, cz + 4, 2);
    }
    plain(1); // plain glass
    shine(0.6f, 60); // glossy
    windows(x0, z1, x1, z1, y0, top, 0, 1);  // front
    windows(x1, z0, x0, z0, y0, top, 0, -1); // back
    windows(x1, z1, x1, z0, y0, top, 1, 0);  // right
    windows(x0, z0, x0, z1, y0, top, -1, 0); // left
    shine(0, 1);
    noTint();
    plain(0);
}

// the whole city, built once into a display list since it never changes (one list per look: normal, code)
void skyline(void) {
    static GLuint lists[2];
    GLuint *list = &lists[codeVision];
    int i, j;
    if (*list) {
        glCallList(*list);
        return;
    }
    *list = glGenLists(1);
    glNewList(*list, GL_COMPILE_AND_EXECUTE); // record and draw
    seed = 4229;
    for (i = -REACH; i <= REACH; i++)
        for (j = -REACH; j <= REACH; j++) {
            float cx = i*BLOCK, cz = j*BLOCK, half = 7 + 6*rnd(), top;
            float d = sqrtf(cx*cx + cz*cz);
            if (i == 0 && j == 0) continue; // our building
            if (d > REACH*BLOCK) continue;  // keep the city round
            top = -28 + 70*rnd()*rnd() + 25*rnd(); // mostly lower than us, a few towers above
            if (d < 1.5f*BLOCK) top -= 12;      // keep the near ones down so the view stays open
            tower(cx - half, cz - half, cx + half, cz + half, top);
            if (rnd() < 0.5f) { // a second, smaller building on the block
                float h2 = 4 + 3*rnd(), ox = rnd() < 0.5f ? -1 : 1;
                tower(cx + ox*(half + 2), cz - h2, cx + ox*(half + 2 + 2*h2), cz + h2, top - 10 - 15*rnd());
            }
        }
    // street: one big dark sheet under everything
    plain(1);
    colour(0.16f, 0.17f, 0.16f);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(-300, -STREET, -300);
    glVertex3f(-300, -STREET, 300);
    glVertex3f(300, -STREET, 300);
    glVertex3f(300, -STREET, -300);
    glEnd();
    noTint();
    plain(0);
    glEndList(); // recording finished
}
