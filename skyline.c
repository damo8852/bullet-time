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

// what a glass wall reflects, as a sphere map: overcast sky above, a ragged line of dark towers below,
// already tinted the blue-green of the glass. Made in code, not loaded: index (s,t) is the reflected direction
static GLuint skyMap(void) {
    static unsigned char img[128][128][3];
    GLuint id;
    int i, j, c;
    for (j = 0; j < 128; j++)
        for (i = 0; i < 128; i++) {
            float x = (i + 0.5f)/64 - 1, y = (j + 0.5f)/64 - 1, d = x*x + y*y, nz, rx, ry, rz, a, k[3];
            nz = sqrtf(d < 1 ? 1 - d : 0); // point on the mirror ball facing the eye
            rx = 2*nz*x; ry = 2*nz*y; rz = 2*nz*nz - 1; // reflected direction off it
            a = atan2f(rx, rz); // round the horizon
            if (ry > 0.22f*fabsf(sinf(5*a)*sinf(13*a))) { // sky: brighter overhead, soft cloud banks
                float u = ry < 0 ? 0 : ry, cloud = 0.05f*sinf(9*rx + 4*ry)*sinf(7*rz - 3*ry);
                k[0] = 0.58f + 0.25f*u + cloud; k[1] = 0.70f + 0.22f*u + cloud; k[2] = 0.66f + 0.22f*u + cloud;
            } else { // other towers: dark, with faint columns of windows
                float lit = fmodf(fabsf(a)*60, 1) < 0.35f ? 0.05f : 0;
                k[0] = 0.10f + lit; k[1] = 0.14f + lit; k[2] = 0.14f + lit;
            }
            for (c = 0; c < 3; c++) {
                float v = k[c]*(c == 0 ? 0.8f : 0.95f)*255; // glass tint: less red
                img[j][i][c] = v > 255 ? 255 : v < 0 ? 0 : v;
            }
        }
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 128, 128, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}
static GLuint sky; // the sphere map, made before the city is recorded

// one glass panel per storey and bay on the wall from (x0,z0) to (x1,z1), y0 up to y1, facing (nx,nz).
// gaps between them show the steel frame behind
static void panels(float x0, float z0, float x1, float z1, float y0, float y1, float nx, float nz) {
    float len = sqrtf((x1 - x0)*(x1 - x0) + (z1 - z0)*(z1 - z0)), dx = (x1 - x0)/len, dz = (z1 - z0)/len;
    float y, s, gap = 0.08f, bay = len/ceilf(len/BAY); // bays fit the wall exactly
    glNormal3f(nx, 0, nz);
    glBegin(GL_QUADS);
    for (y = y0; y < y1 - 0.5f; y += FLOOR) {
        float top = fminf(y + FLOOR, y1) - gap;
        for (s = 0; s < len - 0.01f; s += bay) {
            float x = x0 + dx*s + 0.03f*nx, z = z0 + dz*s + 0.03f*nz; // just proud of the frame
            glVertex3f(x + gap*dx, y + gap, z + gap*dz);
            glVertex3f(x + (bay - gap)*dx, y + gap, z + (bay - gap)*dz);
            glVertex3f(x + (bay - gap)*dx, top, z + (bay - gap)*dz);
            glVertex3f(x + gap*dx, top, z + gap*dz);
        }
    }
    glEnd();
}

// glass tower: steel frame box clad on all four sides in mirror glass. The glass reflects the sky map
// (sphere mapping works out where each corner looks, so the reflection slides as the camera moves)
// and catches sharp highlights from the key light. In code vision it is just more code
static void glassTower(float x0, float z0, float x1, float z1, float y0, float top) {
    use(METAL);
    colour(0.25f, 0.27f, 0.28f); // dark steel frame
    box(x0, y0, z0, x1, top, z1, 3);
    shine(1, 120); // tight, bright glints
    if (codeVision) plain(1);
    else {
        glBindTexture(GL_TEXTURE_2D, sky);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE); // a mirror: the reflection, not lit paint
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
    }
    colour(0.2f, 0.3f, 0.3f);
    panels(x0, z1, x1, z1, y0, top, 0, 1);  // front
    panels(x1, z0, x0, z0, y0, top, 0, -1); // back
    panels(x1, z1, x1, z0, y0, top, 1, 0);  // right
    panels(x0, z0, x0, z1, y0, top, -1, 0); // left
    if (!codeVision) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    shine(0, 1);
    noTint();
    plain(0);
}

// one tower: footprint (x0,z0)-(x1,z1), from the street up to top (roof level is y = 0).
// half are glass, and tall glass ones step in for a narrower crown
static void tower(float x0, float z0, float x1, float z1, float top) {
    float y0 = -STREET;
    if (rnd() < 0.5f) {
        float in = 0.18f*fminf(x1 - x0, z1 - z0), step = top - 0.25f*(top - y0); // crown: inset, and where it starts
        if (top < 50) step = top;
        glassTower(x0, z0, x1, z1, y0, step);
        if (step < top) glassTower(x0 + in, z0 + in, x1 - in, z1 - in, step, top);
        return;
    }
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
    if (!sky) sky = skyMap(); // a texture can't be made while a list records
    *list = glGenLists(1);
    glNewList(*list, GL_COMPILE_AND_EXECUTE); // record and draw
    seed = 4229;
    for (i = -REACH; i <= REACH; i++)
        for (j = -REACH; j <= REACH; j++) {
            float cx = i*BLOCK, cz = j*BLOCK, half = 8 + 7*rnd(), top;
            float d = sqrtf(cx*cx + cz*cz);
            if (i == 0 && j == 0) continue; // our building
            if (d > REACH*BLOCK) continue;  // keep the city round
            top = -10 + 150*rnd()*rnd() + 30*rnd(); // towers rising far above us, a few lower blocks between
            if (d < 1.5f*BLOCK) top = fminf(top - 20, -3); // nearest ring below the roof: the view, the helicopter
                                                          // and the crane shot stay clear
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
