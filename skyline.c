// city round the roof: masonry and glass towers, helipad and egg towers, the street below
#include "bullet.h"

#define BLOCK  38.0f // grid spacing, building plus street
#define REACH  5     // blocks out each way
#define FLOOR  3.5f  // storey height
#define BAY    3.0f  // window spacing
#define MAP    128   // sky map size, texels
#define LOT    12.0f // helipad tower half width
#define GROUND 300.0f // street sheet half width, past the fog

static unsigned seed; // city layout, reset each build so it comes out the same

// rows of dark windows on a wall, y0 to y1, facing (nx,nz)
static void windows(float x0, float z0, float x1, float z1, float y0, float y1, float nx, float nz) {
    float len = sqrtf((x1 - x0)*(x1 - x0) + (z1 - z0)*(z1 - z0)), dx = (x1 - x0)/len, dz = (z1 - z0)/len;
    float y, s, w = 0.8f, h = 1.1f; // half width, height
    glNormal3f(nx, 0, nz);
    glBegin(GL_QUADS);
    for (y = y0 + 1.2f; y + h < y1 - 0.5f; y += FLOOR)
        for (s = BAY; s < len - BAY/2; s += BAY) {
            float x = x0 + dx*s + 0.05f*nx, z = z0 + dz*s + 0.05f*nz; // just proud of the wall
            float g = 0.12f + 0.2f*rnd(&seed); // panes catch different sky
            colour(g*0.8f, g, g*0.9f);
            glVertex3f(x - w*dx, y, z - w*dz);
            glVertex3f(x + w*dx, y, z + w*dz);
            glVertex3f(x + w*dx, y + h, z + w*dz);
            glVertex3f(x - w*dx, y + h, z - w*dz);
        }
    glEnd();
}

// sphere map for the glass: overcast sky over a ragged skyline, grey so each tower tints its own.
// made in code (no extra file); each texel is a reflected direction
static GLuint skyMap(void) {
    static unsigned char img[MAP][MAP][3];
    GLuint id;
    int i, j, c;
    for (j = 0; j < MAP; j++)
        for (i = 0; i < MAP; i++) {
            float x = (i + 0.5f)/(MAP/2) - 1, y = (j + 0.5f)/(MAP/2) - 1, d = x*x + y*y, nz, rx, ry, rz, a, k[3];
            nz = sqrtf(d < 1 ? 1 - d : 0); // mirror ball point facing the eye
            rx = 2*nz*x; ry = 2*nz*y; rz = 2*nz*nz - 1; // reflected direction
            a = atan2f(rx, rz); // round the horizon
            if (ry > 0.22f*fabsf(sinf(5*a)*sinf(13*a))) { // sky, brighter overhead, cloud banks
                float u = ry < 0 ? 0 : ry, cloud = 0.05f*sinf(9*rx + 4*ry)*sinf(7*rz - 3*ry);
                k[0] = 0.58f + 0.25f*u + cloud; k[1] = 0.70f + 0.22f*u + cloud; k[2] = 0.66f + 0.22f*u + cloud;
            } else { // towers, faint window columns
                float lit = fmodf(fabsf(a)*60, 1) < 0.35f ? 0.05f : 0;
                k[0] = 0.10f + lit; k[1] = 0.14f + lit; k[2] = 0.14f + lit;
            }
            for (c = 0; c < 3; c++) img[j][i][c] = 255*k[c]; // always inside 0..255
        }
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, MAP, MAP, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}
static GLuint sky; // the sphere map

// every building as a box, to keep the cameras out
#define MAXBOX 1024
static float boxes[MAXBOX][6];
static int nbox;

// box the cameras can't enter (recorded once, with the normal city list)
static void block(float x0, float y0, float z0, float x1, float y1, float z1, float s) {
    if (!codeVision && nbox < MAXBOX) {
        float b[6] = { x0, y0, z0, x1, y1, z1 };
        memcpy(boxes[nbox++], b, sizeof b);
    }
    box(x0, y0, z0, x1, y1, z1, s);
}

// camera within 30 cm of a building, the street, our roof or a big prop (boxes: simple and fast enough)
int solid(float x, float y, float z) {
    static const float fixed[][6] = {
        { -ROOF, -STREET, -ROOF, ROOF, 0.3f, ROOF },   // our building
        { 8.2f, 0, -4.8f, 11.8f, 9, -1.2f },           // water towers
        { -11.5f, 0, -2.5f, -8.5f, 7, 0.5f },
        { -10.1f, 0, -10.7f, -7.9f, 2, -9.3f },        // AC units
        { -6.6f, 0, -10.7f, -4.4f, 2, -9.3f },
        { 9.3f, 0, 5.9f, 10.7f, 2, 8.1f },
    };
    const float m = 0.3f, *b;
    int i, n = sizeof fixed / sizeof *fixed;
    if (y < -STREET + m) return 1;
    for (i = 0; i < n + nbox; i++) {
        b = i < n ? fixed[i] : boxes[i - n];
        if (x > b[0] - m && x < b[3] + m && y > b[1] - m && y < b[4] + m && z > b[2] - m && z < b[5] + m) return 1;
    }
    return 0;
}

// glass panes per storey and bay, tinted, frame showing as floor bands and mullions,
// each pane a bit lighter or darker (reads as blinds and rooms, not one big mirror)
static void panels(float x0, float z0, float x1, float z1, float y0, float y1, float nx, float nz, const float *tint) {
    float len = sqrtf((x1 - x0)*(x1 - x0) + (z1 - z0)*(z1 - z0)), dx = (x1 - x0)/len, dz = (z1 - z0)/len;
    float y, s, gap = 0.15f, sill = 1.0f, bay = len/ceilf(len/BAY); // mullion, floor band; bays fit the wall
    glNormal3f(nx, 0, nz);
    glBegin(GL_QUADS);
    for (y = y0; y < y1 - 0.5f; y += FLOOR) {
        float top = fminf(y + FLOOR, y1) - gap;
        for (s = 0; s < len - 0.01f; s += bay) {
            float x = x0 + dx*s + 0.03f*nx, z = z0 + dz*s + 0.03f*nz; // proud of the frame
            float g = 0.65f + 0.45f*rnd(&seed);
            colour(g*tint[0], g*tint[1], g*tint[2]);
            glVertex3f(x + gap*dx, y + sill, z + gap*dz);
            glVertex3f(x + (bay - gap)*dx, y + sill, z + (bay - gap)*dz);
            glVertex3f(x + (bay - gap)*dx, top, z + (bay - gap)*dz);
            glVertex3f(x + gap*dx, top, z + gap*dz);
        }
    }
    glEnd();
}

// helipad paint: dark square, white ring, H
static void helipad(void) {
    float y = PAD_Y + 0.02f, r0 = 6, r1 = 6.4f, s = 8; // paint just above the roof, ring radii, pad half width
    int k, n = 48;
    plain(1);
    glNormal3f(0, 1, 0);
    colour(0.2f, 0.21f, 0.2f); // pad
    glBegin(GL_QUADS);
    glVertex3f(PAD_X - s, y - 0.01f, s); glVertex3f(PAD_X + s, y - 0.01f, s);
    glVertex3f(PAD_X + s, y - 0.01f, -s); glVertex3f(PAD_X - s, y - 0.01f, -s);
    glEnd();
    colour(0.9f, 0.9f, 0.85f); // white
    glBegin(GL_QUAD_STRIP); // ring
    for (k = 0; k <= n; k++) {
        float a = 2*PI*k/n;
        glVertex3f(PAD_X + r1*cosf(a), y, r1*sinf(a));
        glVertex3f(PAD_X + r0*cosf(a), y, r0*sinf(a));
    }
    glEnd();
    glBegin(GL_QUADS); // H, reads from our roof
    glVertex3f(PAD_X - 2.0f, y, 3); glVertex3f(PAD_X - 1.4f, y, 3); glVertex3f(PAD_X - 1.4f, y, -3); glVertex3f(PAD_X - 2.0f, y, -3);
    glVertex3f(PAD_X + 1.4f, y, 3); glVertex3f(PAD_X + 2.0f, y, 3); glVertex3f(PAD_X + 2.0f, y, -3); glVertex3f(PAD_X + 1.4f, y, -3);
    glVertex3f(PAD_X - 1.4f, y, 0.3f); glVertex3f(PAD_X + 1.4f, y, 0.3f); glVertex3f(PAD_X + 1.4f, y, -0.3f); glVertex3f(PAD_X - 1.4f, y, -0.3f);
    glEnd();
    noTint();
    plain(0);
}

// glass tower: frame box, plant room, tinted panes reflecting the sky map.
// sphere mapping: reflections slide as the camera moves, no render-to-texture needed in GL 1.1
static void glassTower(float x0, float z0, float x1, float z1, float y0, float top) {
    static const float tints[][3] = { {0.7f,0.85f,1.0f}, {0.7f,1.0f,0.85f}, {1.0f,0.82f,0.62f}, {0.8f,0.82f,0.85f} }; // blue, green, bronze, grey
    const float *tint = tints[(int)(4*rnd(&seed)) & 3];
    float f = 0.55f + 0.2f*rnd(&seed); // frame grey
    float cx = (x0 + x1)/2, cz = (z0 + z1)/2, w = 0.3f*(x1 - x0), d = 0.3f*(z1 - z0);
    use(METAL);
    colour(f, f, 0.97f*f);
    block(x0, y0, z0, x1, top, z1, 3);
    use(CONCRETE); // plant room
    colour(0.8f, 0.8f, 0.78f);
    block(cx - w, top, cz - d, cx + w, top + 4, cz + d, 2);
    shine(1, 120); // sharp glints
    if (codeVision) plain(1);
    else {
        glBindTexture(GL_TEXTURE_2D, sky);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
    }
    panels(x0, z1, x1, z1, y0, top, 0, 1, tint);  // front
    panels(x1, z0, x0, z0, y0, top, 0, -1, tint); // back
    panels(x1, z1, x1, z0, y0, top, 1, 0, tint);  // right
    panels(x0, z0, x0, z1, y0, top, -1, 0, tint); // left
    if (!codeVision) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
    }
    shine(0, 1);
    noTint();
    plain(0);
}

// one tower from the street up to top: half glass (tall ones step in at the crown), half masonry
static void tower(float x0, float z0, float x1, float z1, float top) {
    float y0 = -STREET;
    if (rnd(&seed) < 0.5f) {
        float in = 0.18f*fminf(x1 - x0, z1 - z0), step = top - 0.25f*(top - y0); // crown inset, start
        if (top < 50) step = top;
        glassTower(x0, z0, x1, z1, y0, step);
        if (step < top) glassTower(x0 + in, z0 + in, x1 - in, z1 - in, step, top);
        return;
    }
    use(rnd(&seed) < 0.5f ? BRICK : CONCRETE);
    colour(0.75f + 0.25f*rnd(&seed), 0.75f + 0.25f*rnd(&seed), 0.75f + 0.2f*rnd(&seed)); // shade per building
    block(x0, y0, z0, x1, top, z1, 3);
    if (rnd(&seed) < 0.6f) { // lift room
        float cx = x0 + (x1 - x0)*(0.2f + 0.4f*rnd(&seed)), cz = z0 + (z1 - z0)*(0.2f + 0.4f*rnd(&seed));
        use(CONCRETE);
        block(cx, top, cz, cx + 4, top + 3, cz + 4, 2);
    }
    plain(1);
    shine(0.6f, 60); // glossy glass
    windows(x0, z1, x1, z1, y0, top, 0, 1);  // front
    windows(x1, z0, x0, z0, y0, top, 0, -1); // back
    windows(x1, z1, x1, z0, y0, top, 1, 0);  // right
    windows(x0, z0, x0, z1, y0, top, -1, 0); // left
    shine(0, 1);
    noTint();
    plain(0);
}

// whole city in a display list, built once since it never moves (one list normal, one code vision)
void skyline(void) {
    static GLuint lists[2];
    GLuint *list = &lists[codeVision];
    int i, j;
    if (*list) {
        glCallList(*list);
        return;
    }
    if (!sky) sky = skyMap(); // textures can't be made while a list records
    *list = glGenLists(1);
    glNewList(*list, GL_COMPILE_AND_EXECUTE); // record and draw
    seed = 4229; // any seed works, this one gave a good skyline
    for (i = -REACH; i <= REACH; i++)
        for (j = -REACH; j <= REACH; j++) {
            float cx = i*BLOCK, cz = j*BLOCK, half = 8 + 7*rnd(&seed), top;
            float d = sqrtf(cx*cx + cz*cz);
            if (i == 0 && j == 0) continue; // ours
            if (i == 1 && j == 0) { // helipad tower, fixed height for the helicopter
                use(CONCRETE);
                colour(0.7f, 0.7f, 0.68f);
                block(PAD_X - LOT, -STREET, -LOT, PAD_X + LOT, PAD_Y, LOT, 3);
                helipad();
                continue;
            }
            if (i == -1 && j == -1) { // egg tower, fixed size for the chase
                glassTower(EGG_X - EGG_HALF, EGG_Z - EGG_HALF, EGG_X + EGG_HALF, EGG_Z + EGG_HALF, -STREET, EGG_TOP);
                continue;
            }
            if (d > REACH*BLOCK) continue;  // round city
            top = -10 + 150*rnd(&seed)*rnd(&seed) + 30*rnd(&seed); // mostly tall, a few low
            if (d < 1.5f*BLOCK) top = fminf(top - 20, -3); // nearest ring below the roof: keeps the view,
                                                          // helicopter and crane shot clear
            tower(cx - half, cz - half, cx + half, cz + half, top);
            if (rnd(&seed) < 0.5f) { // smaller second building
                float h2 = 4 + 3*rnd(&seed), ox = rnd(&seed) < 0.5f ? -1 : 1;
                tower(cx + ox*(half + 2), cz - h2, cx + ox*(half + 2 + 2*h2), cz + h2, top - 10 - 15*rnd(&seed));
            }
        }
    // street: one dark sheet
    plain(1);
    colour(0.16f, 0.17f, 0.16f);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(-GROUND, -STREET, -GROUND);
    glVertex3f(-GROUND, -STREET, GROUND);
    glVertex3f(GROUND, -STREET, GROUND);
    glVertex3f(GROUND, -STREET, -GROUND);
    glEnd();
    noTint();
    plain(0);
    glEndList();
}
