#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define PI 3.14159265f

// scene clock: everything that moves is a function of t, never stepped per frame
static float t = 0;          // scene time in seconds
static float speed = 1;      // clock rate (0 when paused)
static int   lastMs = 0;     // wall clock at last tick

// view settings
static float azim = 35, elev = 25, dim = 14;    // orbit angles and zoom
static int freeCam = 0;                         // 1: fly freely instead of orbiting
static float cx, cy, cz, cyaw, cpitch;          // free camera position, heading and pitch in degrees
static unsigned char held[512];                 // keys held down: ASCII, then 256 + GLUT special key
static int mouseX, mouseY;                      // last drag position

// roof is 30x30 m, floor at y = 0, parapet 1 m tall and 0.3 m thick
#define ROOF 15.0f
#define WALL 0.3f
#define PARA 1.0f

// textures
enum { ROOFTEX, CONCRETE, BRICK, METAL, LOUVER, WOOD, NTEX };
static const char *texFile[NTEX] = { "roof.bmp", "concrete.bmp", "brick.bmp", "metal.bmp", "louver.bmp", "wood.bmp" };
static GLuint tex[NTEX];

// load BMP to texture
static GLuint loadBMP(const char *file) {
    unsigned char h[54], *data, t;
    int w, ht, n, i;
    GLuint id;
    FILE *f = fopen(file, "rb");
    if (!f || fread(h, 1, 54, f) != 54 || h[0] != 'B' || h[1] != 'M' || h[28] != 24) {
        fprintf(stderr, "cannot load %s (need 24-bit BMP)\n", file);
        exit(1);
    }
    w = h[18] + 256*h[19];
    ht = h[22] + 256*h[23];
    n = w*ht*3; // stored low byte first
    data = malloc(n);
    fseek(f, h[10] + 256*h[11], SEEK_SET); // jump to pixels
    if (!data || fread(data, 1, n, f) != (size_t)n) { fprintf(stderr, "%s is truncated\n", file); exit(1); }
    fclose(f);
    for (i = 0; i < n; i += 3) {
        t = data[i]; data[i] = data[i+2]; data[i+2] = t; // BGR to RGB
    }

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, ht, GL_RGB, GL_UNSIGNED_BYTE, data); // upload with mipmaps
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    free(data);
    return id;
}

static void use(int t) {
    glBindTexture(GL_TEXTURE_2D, tex[t]);
}

static void colour(float r, float g, float b) {
    GLfloat c[4] = { r, g, b, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, c);
}

// surface of revolution, s wraps su times around, t - profile length
// outward normal (r, y) of profile segment k
static void segNormal(const float *p, int k, float *n) {
    float dr = p[(k+1)*2] - p[k*2], dy = p[(k+1)*2+1] - p[k*2+1], len = sqrtf(dr*dr + dy*dy);
    n[0] = dy/len; n[1] = -dr/len;
}

// normal at profile point j where segment k meets segment m: shared if the bend is gentle, so curves shade smoothly
static void pointNormal(const float *p, int np, int k, int m, float *n) {
    float a[2], b[2];
    segNormal(p, k, a);
    n[0] = a[0]; n[1] = a[1];
    if (m < 0 || m >= np - 1) return;
    segNormal(p, m, b);
    if (a[0]*b[0] + a[1]*b[1] > 0.7f) { n[0] += b[0]; n[1] += b[1]; } // under about 45 degrees
}

static void revolve(const float *p, int np, int slices, float su, float tv) {
    int i, k;
    float t0 = 0; // profile length
    for (k = 0; k < np - 1; k++) { // one strip per segment
        float dr = p[(k+1)*2] - p[k*2], dy = p[(k+1)*2+1] - p[k*2+1];
        float len = sqrtf(dr*dr + dy*dy), n0[2], n1[2];
        pointNormal(p, np, k, k - 1, n0); // lower end
        pointNormal(p, np, k, k + 1, n1); // upper end
        glBegin(GL_QUAD_STRIP); // start band of quads
        for (i = 0; i <= slices; i++) {
            float a = 2*PI*i/slices, c = cosf(a), s = sinf(a);
            glNormal3f(n0[0]*c, n0[1], n0[0]*s); // rotated to here
            glTexCoord2f(su*i/slices, tv*t0); // texture coord
            glVertex3f(p[k*2]*c, p[k*2+1], p[k*2]*s); // lower corner
            glNormal3f(n1[0]*c, n1[1], n1[0]*s);
            glTexCoord2f(su*i/slices, tv*(t0 + len));
            glVertex3f(p[(k+1)*2]*c, p[(k+1)*2+1], p[(k+1)*2]*s); // upper corner
        }
        glEnd(); // strip finished
        t0 += len;
    }
}

// open cylinder up the y axis
static void cylinder(float r, float h, int slices) {
    float p[] = { r,0, r,h };
    revolve(p, 2, slices, 1, 1);
}

static void ball(float r) {
    float p[26];
    int i;
    for (i = 0; i <= 12; i++) { // half circle, bottom to top
        float a = -PI/2 + PI*i/12;
        p[2*i] = r*cosf(a); p[2*i+1] = r*sinf(a);
    }
    revolve(p, 13, 20, 1, 1);
}

// ellipsoid with radii rx, ry, rz centred at (x,y,z)
static void blob(float x, float y, float z, float rx, float ry, float rz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(rx, ry, rz);
    ball(1);
    glPopMatrix();
}

// thin bar from (x0,y0,z0) to (x1,y1,z1)
static void bar(float x0, float y0, float z0, float x1, float y1, float z1, float r) {
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, h = sqrtf(dx*dx + dz*dz);
    glPushMatrix();
    glTranslatef(x0, y0, z0);
    glRotatef(atan2f(-dz, dx)*180/PI, 0, 1, 0); // face the far end
    glRotatef(atan2f(dy, h)*180/PI - 90, 0, 0, 1); // tip y axis down to the far end
    cylinder(r, sqrtf(h*h + dy*dy), 8);
    glPopMatrix();
}

// four side walls, texture repeats every s metres
static void walls(float x0, float y0, float z0, float x1, float y1, float z1, float s) {
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1); // front
    glTexCoord2f(x0/s, y0/s); glVertex3f(x0, y0, z1); glTexCoord2f(x1/s, y0/s); glVertex3f(x1, y0, z1);
    glTexCoord2f(x1/s, y1/s); glVertex3f(x1, y1, z1); glTexCoord2f(x0/s, y1/s); glVertex3f(x0, y1, z1);
    glNormal3f(0, 0, -1); // back
    glTexCoord2f(x1/s, y0/s); glVertex3f(x1, y0, z0); glTexCoord2f(x0/s, y0/s); glVertex3f(x0, y0, z0);
    glTexCoord2f(x0/s, y1/s); glVertex3f(x0, y1, z0); glTexCoord2f(x1/s, y1/s); glVertex3f(x1, y1, z0);
    glNormal3f(1, 0, 0); // right
    glTexCoord2f(z1/s, y0/s); glVertex3f(x1, y0, z1); glTexCoord2f(z0/s, y0/s); glVertex3f(x1, y0, z0);
    glTexCoord2f(z0/s, y1/s); glVertex3f(x1, y1, z0); glTexCoord2f(z1/s, y1/s); glVertex3f(x1, y1, z1);
    glNormal3f(-1, 0, 0); // left
    glTexCoord2f(z0/s, y0/s); glVertex3f(x0, y0, z0); glTexCoord2f(z1/s, y0/s); glVertex3f(x0, y0, z1);
    glTexCoord2f(z1/s, y1/s); glVertex3f(x0, y1, z1); glTexCoord2f(z0/s, y1/s); glVertex3f(x0, y1, z0);
    glEnd();
}

// walls plus top and bottom
static void box(float x0, float y0, float z0, float x1, float y1, float z1, float s) {
    walls(x0, y0, z0, x1, y1, z1, s);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0); // top
    glTexCoord2f(x0/s, z0/s); glVertex3f(x0, y1, z0); glTexCoord2f(x0/s, z1/s); glVertex3f(x0, y1, z1);
    glTexCoord2f(x1/s, z1/s); glVertex3f(x1, y1, z1); glTexCoord2f(x1/s, z0/s); glVertex3f(x1, y1, z0);
    glNormal3f(0, -1, 0); // bottom
    glTexCoord2f(x0/s, z0/s); glVertex3f(x0, y0, z0); glTexCoord2f(x1/s, z0/s); glVertex3f(x1, y0, z0);
    glTexCoord2f(x1/s, z1/s); glVertex3f(x1, y0, z1); glTexCoord2f(x0/s, z1/s); glVertex3f(x0, y0, z1);
    glEnd();
}

// tar floor in tiles so lighting varies across it
static void floorTiles(void) {
    int i, j, n = 30;
    float e = ROOF - WALL, s = 2*e/n;
    use(ROOFTEX);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            float x = -e + i*s, z = -e + j*s;
            glTexCoord2f(x/4, z/4);         glVertex3f(x, 0, z);
            glTexCoord2f(x/4, (z+s)/4);     glVertex3f(x, 0, z+s);
            glTexCoord2f((x+s)/4, (z+s)/4); glVertex3f(x+s, 0, z+s);
            glTexCoord2f((x+s)/4, z/4);     glVertex3f(x+s, 0, z);
        }
    glEnd();
}

// building sides, parapet, concrete cap and railing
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
    for (k = 0; k < 4; k++) { // one side at a time, turned about y
        glPushMatrix();
        glRotatef(90*k, 0, 1, 0);
        for (i = 0; i <= n; i++) { // posts
            glPushMatrix();
            glTranslatef(-in + 2*in*i/n, top, in);
            cylinder(0.03f, 1.0f, 8);
            glPopMatrix();
        }
        bar(-in, top + 0.5f, in, in, top + 0.5f, in, 0.025f); // mid rail
        bar(-in, top + 1.0f, in, in, top + 1.0f, in, 0.035f); // hand rail
        glPopMatrix();
    }
    colour(1, 1, 1);
}

// louvred box with a fan housing on top
static void acUnit(float x, float z, float rot) {
    static const float grille[] = { 0.45f,0, 0,0 }; // flat disc facing up
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(rot, 0, 1, 0);
    use(LOUVER);
    box(-1.0f, 0.1f, -0.6f, 1.0f, 1.3f, 0.6f, 1.2f);
    use(METAL);
    colour(0.55f, 0.55f, 0.5f);
    box(-1.05f, 0, -0.65f, 1.05f, 0.1f, 0.65f, 1); // skid
    box(-1.05f, 1.3f, -0.65f, 1.05f, 1.38f, 0.65f, 1); // lid
    glTranslatef(0.35f, 1.38f, 0);
    cylinder(0.5f, 0.15f, 24); // fan shroud
    glTranslatef(0, 0.12f, 0);
    use(LOUVER);
    colour(0.4f, 0.4f, 0.4f);
    revolve(grille, 2, 24, 1, 3); // stripes along the radius become rings
    colour(1, 1, 1);
    glPopMatrix();
}

// spinning turbine vent on a short pipe, angle from t
static void turbine(float x, float z, float rate) {
    static const float head[] = { 0.12f,0.5f, 0.28f,0.58f, 0.32f,0.75f, 0.24f,0.9f, 0,0.97f };
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.6f, 0.6f, 0.6f);
    cylinder(0.12f, 0.5f, 12);
    glRotatef(rate*t, 0, 1, 0);
    glMatrixMode(GL_TEXTURE); // turn the brushed streaks upright to read as fins
    glRotatef(90, 0, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    revolve(head, 5, 24, 12, 1);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    colour(1, 1, 1);
    glPopMatrix();
}

// mushroom cap vent
static void vent(float x, float z) {
    static const float prof[] = { 0.15f,0, 0.15f,0.6f, 0.4f,0.65f, 0.42f,0.72f, 0,0.85f };
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.45f, 0.45f, 0.42f);
    revolve(prof, 5, 20, 2, 1);
    colour(1, 1, 1);
    glPopMatrix();
}

// mast with cross arms and a blinking warning light
static void antenna(float x, float z, float h) {
    float blink = t - 2*floorf(t/2) < 0.3f; // flash every 2 s, safe for negative t
    GLfloat glow[] = { blink, 0, 0, 1 }, off[] = { 0, 0, 0, 1 };
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.5f, 0.5f, 0.5f);
    cylinder(0.15f, 0.3f, 12); // base collar
    cylinder(0.05f, h, 10);
    bar(-0.8f, h - 1.5f, 0, 0.8f, h - 1.5f, 0, 0.025f);
    bar(-0.5f, h - 0.8f, 0, 0.5f, h - 0.8f, 0, 0.025f);
    bar(0, h - 0.8f, -0.5f, 0, h - 0.8f, 0.5f, 0.025f);
    glDisable(GL_TEXTURE_2D);
    colour(0.5f, 0.05f, 0.05f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glow);
    glTranslatef(0, h, 0);
    ball(0.1f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, off);
    glEnable(GL_TEXTURE_2D);
    colour(1, 1, 1);
    glPopMatrix();
}

// wooden tank with steel hoops and a tar cone roof on braced steel stilts
static void waterTower(float x, float z, float r, float h, float legs) {
    float tank[] = { 0,0, r,0, r,h }; // floor then staves
    float roof[] = { r,h, r+0.15f,h, 0,h+0.7f*r }; // eave underside then cone
    float hoop[] = { r,0, r+0.03f,0, r+0.03f,0.06f, r,0.06f };
    float a = 0.75f*r; // legs at the corners of this square
    int i;
    glPushMatrix();
    glTranslatef(x, 0, z);
    use(METAL);
    colour(0.35f, 0.33f, 0.3f);
    for (i = 0; i < 4; i++) { // one face of the stand at a time
        glPushMatrix();
        glRotatef(90*i, 0, 1, 0);
        glTranslatef(a, 0, a);
        cylinder(0.08f, legs, 8);
        glPopMatrix();
        glPushMatrix();
        glRotatef(90*i, 0, 1, 0);
        bar(-a, 0.3f, a, a, legs/2, a, 0.03f); // X brace, lower half
        bar(a, 0.3f, a, -a, legs/2, a, 0.03f);
        bar(-a, legs/2, a, a, legs - 0.2f, a, 0.03f); // upper half
        bar(a, legs/2, a, -a, legs - 0.2f, a, 0.03f);
        bar(-a, legs/2, a, a, legs/2, a, 0.04f); // tie at mid height
        glPopMatrix();
    }
    use(WOOD);
    colour(1, 1, 1);
    box(-r, legs, -r, r, legs + 0.15f, r, 1); // deck
    glTranslatef(0, legs + 0.15f, 0);
    revolve(tank, 3, 32, 4, 1/h);
    use(METAL);
    colour(0.3f, 0.28f, 0.26f);
    for (i = 1; i < 6; i++) {
        glPushMatrix();
        glTranslatef(0, h*i/6, 0);
        revolve(hoop, 4, 32, 4, 1);
        glPopMatrix();
    }
    use(ROOFTEX);
    colour(0.8f, 0.8f, 0.8f);
    revolve(roof, 3, 32, 4, 0.5f);
    use(METAL);
    glTranslatef(0, h + 0.7f*r, 0);
    ball(0.08f); // finial
    colour(1, 1, 1);
    glPopMatrix();
}

static void rooftop(void) {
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

// ---------------- figures ----------------

#define THIGH 0.46f // limb lengths in metres, about 1.9 m tall overall
#define SHIN  0.46f
#define ANKLE 0.08f
#define UARM  0.30f
#define FARM  0.27f

static void shine(float s, float e) {
    GLfloat c[4] = { s, s, s, 1 };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, c);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, e);
}

static void skin(void) {
    colour(0.9f, 0.66f, 0.58f);
    shine(0.12f, 12);
}

// dark leather
static void clothes(void) {
    colour(0.07f, 0.07f, 0.08f);
    shine(0.4f, 28);
}

// tapered limb hanging down -y from a ball joint, slight muscle bulge
static void limb(float r0, float r1, float len) {
    float p[] = { r1,-len, (r0 + r1)*0.55f,-len*0.45f, r0,0 };
    revolve(p, 3, 16, 1, 1);
    ball(r0);
}

// solid of revolution flattened front to back
static void squash(const float *prof, int n, float d) {
    glPushMatrix();
    glScalef(1, 1, d);
    revolve(prof, n, 24, 1, 1);
    glPopMatrix();
}

// leg hanging from the hip joint, sgn 1 left, -1 right
static void leg(int sgn) {
    glPushMatrix();
    glTranslatef(sgn*0.1f, 0, 0);
    clothes();
    limb(0.085f, 0.06f, THIGH);
    glTranslatef(0, -THIGH, 0);
    limb(0.06f, 0.045f, SHIN);
    glTranslatef(0, -SHIN, 0);
    colour(0.04f, 0.04f, 0.04f); // shoe
    shine(0.5f, 40);
    blob(0, -0.035f, 0.05f, 0.052f, 0.042f, 0.14f);
    box(-0.05f, -0.08f, -0.07f, 0.05f, -0.06f, 0.18f, 1); // sole
    glPopMatrix();
}

// arm from the shoulder, hanging slightly out with a soft elbow
static void arm(int sgn) {
    glPushMatrix();
    glTranslatef(sgn*0.2f, 0.27f, 0);
    glRotatef(sgn*10, 0, 0, 1);
    glRotatef(6, 1, 0, 0);   // upper arm swings slightly back
    clothes();
    limb(0.06f, 0.046f, UARM);
    glTranslatef(0, -UARM, 0);
    glRotatef(-22, 1, 0, 0); // elbow bent forward, relaxed
    glRotatef(-sgn*20, 0, 1, 0); // forearm turns so the palm faces the thigh
    limb(0.048f, 0.04f, FARM);
    glTranslatef(0, -FARM, 0);
    skin();
    blob(0, -0.075f, 0.005f, 0.022f, 0.075f, 0.045f); // palm and fingers
    blob(0, -0.04f, 0.045f, 0.014f, 0.03f, 0.014f);   // thumb
    glPopMatrix();
}

static void head(void) {
    static const float cap[] = { 1,0, 0.92f,0.38f, 0.7f,0.71f, 0.38f,0.92f, 0,1 }; // equator to crown
    static const float neck[] = { 0.047f,-0.03f, 0.044f,0.09f };
    int s;
    glPushMatrix();
    glTranslatef(0, 0.33f, 0);
    skin();
    revolve(neck, 2, 16, 1, 1);
    glTranslatef(0, 0.035f, 0.012f);
    blob(0, 0.12f, 0, 0.078f, 0.112f, 0.096f);       // skull
    blob(0, 0.075f, 0.024f, 0.055f, 0.05f, 0.062f);  // jaw
    blob(0, 0.105f, 0.098f, 0.012f, 0.024f, 0.016f); // nose
    for (s = -1; s <= 1; s += 2) blob(s*0.077f, 0.11f, -0.005f, 0.012f, 0.028f, 0.02f); // ears
    colour(0.05f, 0.04f, 0.035f); // short hair: a cap tilted so it sits high at the front, low at the nape
    shine(0.25f, 20);
    glPushMatrix();
    glTranslatef(0, 0.13f, -0.006f);
    glRotatef(-20, 1, 0, 0);
    glScalef(0.088f, 0.125f, 0.108f);
    revolve(cap, 5, 20, 1, 1);
    glPopMatrix();
    colour(0.02f, 0.02f, 0.02f); // sunglasses: two wide lenses, a bridge, and arms back to the ears
    shine(0.9f, 80);
    for (s = -1; s <= 1; s += 2) {
        blob(s*0.035f, 0.122f, 0.098f, 0.027f, 0.016f, 0.007f);
        bar(s*0.06f, 0.124f, 0.09f, s*0.079f, 0.122f, 0, 0.003f); // arm back to the ear
    }
    bar(-0.012f, 0.126f, 0.104f, 0.012f, 0.126f, 0.104f, 0.003f); // bridge
    glPopMatrix();
}

// standing figure, feet on the roof at (x,z), facing yaw degrees (0 faces +z)
static void figure(float x, float z, float yaw) {
    static const float hips[] = { 0,-0.1f, 0.13f,-0.08f, 0.175f,0, 0.168f,0.13f };
    static const float belly[] = { 0.16f,-0.03f, 0.155f,0.1f, 0.17f,0.2f };
    static const float chest[] = { 0.165f,-0.03f, 0.19f,0.1f, 0.2f,0.21f, 0.18f,0.28f, 0.1f,0.335f, 0.06f,0.35f };
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(x, ANKLE + SHIN + THIGH, z); // hip joints
    glRotatef(yaw, 0, 1, 0);
    leg(1);
    leg(-1);
    clothes();
    squash(hips, 4, 0.68f);
    glTranslatef(0, 0.1f, 0); // waist
    squash(belly, 3, 0.62f);
    glTranslatef(0, 0.18f, 0); // base of the chest
    squash(chest, 6, 0.6f);
    arm(1);
    arm(-1);
    head();
    glPopMatrix();
    shine(0, 1);
    colour(1, 1, 1);
    glEnable(GL_TEXTURE_2D);
}

// clock and speed in the corner
static void hud(void) {
    char buf[64];
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    snprintf(buf, sizeof buf, "t = %.2f  %s  %s", t, speed ? "playing" : "PAUSED", freeCam ? "free camera" : "orbit");
    glColor3f(0.4f, 1, 0.4f);
    glRasterPos2i(10, 10);
    for (char *c = buf; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

static void projection(void) {
    float aspect = (float)glutGet(GLUT_WINDOW_WIDTH) / glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(55, aspect, freeCam ? 0.05f : dim/20, 4*dim + 100); // free camera gets close to things
    glMatrixMode(GL_MODELVIEW);
}

static void draw(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    GLfloat key[] = { -0.5f, 1, 0.4f, 0 };    // directional, from the bright patch of sky
    GLfloat fill[] = { 30, 12, -25, 1 };      // positional, cool light off the city; fades across the roof
    GLfloat bounce[] = { 0, -1, 0, 0 };       // from below: light reflected up off the roof

    glClearColor(0.56f, 0.67f, 0.56f, 1); // overcast daytime sky
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    if (freeCam) {
        float y = cyaw*PI/180, p = cpitch*PI/180;
        gluLookAt(cx, cy, cz, cx + cosf(p)*sinf(y), cy + sinf(p), cz - cosf(p)*cosf(y),  0, 1, 0);
    } else
        gluLookAt(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a), 0, 1, 0,  0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, key); // all fixed in world
    glLightfv(GL_LIGHT1, GL_POSITION, fill);
    glLightfv(GL_LIGHT2, GL_POSITION, bounce);

    rooftop();
    figure(4, 0, -90); // Neo, facing where the agent will stand
    hud();
    glutSwapBuffers();
}

static void clampPitch(float *p) {
    if (*p > 85) *p = 85; // gluLookAt needs up != view
    if (*p < -85) *p = -85;
}

// start the free camera where the orbit camera is, looking at the same spot
static void enterFree(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    cx = d*cosf(e)*sinf(a); cy = d*sinf(e); cz = d*cosf(e)*cosf(a);
    cyaw = atan2f(-cx, cz)*180/PI;
    cpitch = atan2f(1 - cy, sqrtf(cx*cx + cz*cz))*180/PI;
}

// advance the clock by real elapsed time times speed, and move the camera by held keys
static void idle(void) {
    int ms = glutGet(GLUT_ELAPSED_TIME);
    float dt = (ms - lastMs)/1000.0f, turn = 90*dt;
    float lr = held[256+GLUT_KEY_RIGHT] - held[256+GLUT_KEY_LEFT], ud = held[256+GLUT_KEY_UP] - held[256+GLUT_KEY_DOWN];
    t += speed*dt;
    lastMs = ms;
    if (freeCam) { // arrows look, WASD walk, E/C rise and sink
        float y = cyaw*PI/180, step = 3*dt;
        float fw = held['w'] - held['s'], side = held['d'] - held['a'], up = held['e'] - held['c'];
        cyaw += lr*turn;
        cpitch += ud*turn;
        clampPitch(&cpitch);
        cx += step*(fw*sinf(y) + side*cosf(y));
        cz += step*(-fw*cosf(y) + side*sinf(y));
        cy += step*up;
    } else {
        azim += lr*turn;
        elev += ud*turn;
        clampPitch(&elev);
    }
    glutPostRedisplay();
}

static void special(int key, int x, int y) { held[256 + key] = 1; }
static void specialUp(int key, int x, int y) { held[256 + key] = 0; }
static void keyUp(unsigned char key, int x, int y) { held[tolower(key)] = 0; }

static void keyboard(unsigned char key, int x, int y) {
    key = tolower(key);
    held[key] = 1;
    if (key == ' ') speed = speed ? 0 : 1; // pause / play
    if (key == '+' || key == '=') dim /= 1.1f;
    if (key == '-' || key == '_') dim *= 1.1f;
    if (key == 'f') { freeCam = !freeCam; if (freeCam) enterFree(); }
    if (key == 'r') { azim = 35; elev = 25; dim = 14; t = 0; speed = 1; freeCam = 0; }
    if (key == 'q' || key == 27) exit(0);
    projection(); // zoom or camera mode changed
}

// drag with the mouse to look around (free) or orbit
static void mouse(int button, int state, int x, int y) { mouseX = x; mouseY = y; }
static void motion(int x, int y) {
    float dx = 0.3f*(x - mouseX), dy = 0.3f*(y - mouseY);
    if (freeCam) { cyaw += dx; cpitch -= dy; clampPitch(&cpitch); }
    else { azim -= dx; elev += dy; clampPitch(&elev); }
    mouseX = x; mouseY = y;
}

static void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    projection();
}

int main(int argc, char **argv) {
    // overcast day, green like the film: key, fill and bounce lights over a low ambient so forms read
    GLfloat amb[] = { 0.07f, 0.11f, 0.07f, 1 };
    GLfloat key[] = { 0.82f, 1.0f, 0.74f, 1 }, keySpec[] = { 0.6f, 0.7f, 0.58f, 1 };
    GLfloat fill[] = { 0.2f, 0.32f, 0.26f, 1 }, bounce[] = { 0.1f, 0.13f, 0.09f, 1 };
    int i;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1100, 750);
    glutCreateWindow("Bullet Time");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHT2);
    glEnable(GL_NORMALIZE); // fix normals after scaling
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // texture times lighting
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1);
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR); // highlights not dimmed by textures
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key);
    glLightfv(GL_LIGHT0, GL_SPECULAR, keySpec);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.02f);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, bounce);
    colour(1, 1, 1);
    for (i = 0; i < NTEX; i++) tex[i] = loadBMP(texFile[i]);

    glutDisplayFunc(draw);
    glutReshapeFunc(reshape);
    glutSpecialFunc(special);
    glutSpecialUpFunc(specialUp);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyUp);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutIgnoreKeyRepeat(1); // movement comes from held keys
    glutIdleFunc(idle);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
    return 0;
}
