// textures, materials and the basic shapes everything is built from
#include "bullet.h"

// load a 24-bit BMP file into an OpenGL texture
GLuint loadBMP(const char *file) {
    unsigned char h[54], *data, swap;
    int w, ht, n, i;
    GLuint id;
    FILE *f = fopen(file, "rb"); // open for reading bytes
    if (!f || fread(h, 1, 54, f) != 54 || h[0] != 'B' || h[1] != 'M' || h[28] != 24) {
        fprintf(stderr, "cannot load %s (need 24-bit BMP)\n", file);
        exit(1);
    }
    w = h[18] + 256*h[19];  // width, stored low byte first
    ht = h[22] + 256*h[23]; // height
    n = w*ht*3;             // 3 bytes per pixel
    data = malloc(n);
    fseek(f, h[10] + 256*h[11], SEEK_SET); // jump to pixels
    if (!data || fread(data, 1, n, f) != (size_t)n) {
        fprintf(stderr, "%s is truncated\n", file);
        exit(1);
    }
    fclose(f);
    for (i = 0; i < n; i += 3) { // BMP stores BGR, OpenGL wants RGB
        swap = data[i];
        data[i] = data[i+2];
        data[i+2] = swap;
    }

    glGenTextures(1, &id); // new texture name
    glBindTexture(GL_TEXTURE_2D, id); // make it current
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, ht, GL_RGB, GL_UNSIGNED_BYTE, data); // upload with mipmaps
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); // smooth when far away
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // smooth when close up
    free(data);
    return id;
}

int codeVision = 0;

// switch to one of the loaded textures (in code vision everything wears the code)
void use(int t) {
    glBindTexture(GL_TEXTURE_2D, tex[codeVision ? CODE : t]);
}

// plain colours on (1) or textures back on (0). In code vision the code stays on regardless
void plain(int on) {
    if (on && !codeVision) {
        glDisable(GL_TEXTURE_2D);
        return;
    }
    if (codeVision) use(CODE);
    glEnable(GL_TEXTURE_2D);
}

// set surface colour. In code vision everything is dark green glass, brighter for lighter colours,
// with the glowing code added on top
void colour(float r, float g, float b) {
    GLfloat c[4] = { r, g, b, 1.0f };
    if (codeVision) {
        float l = (r + g + b)/3;
        c[0] = 0.02f + 0.04f*l;
        c[1] = 0.07f + 0.16f*l;
        c[2] = 0.03f + 0.06f*l;
    }
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, c);
}

// back to white, so textures show their own colours
void noTint(void) {
    colour(1, 1, 1);
}

// set highlight strength s and sharpness e
void shine(float s, float e) {
    GLfloat c[4] = { s, s, s, 1 };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, c); // highlight colour
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, e); // highlight size
}

// outward normal (r, y) of profile segment k
static void segNormal(const float *p, int k, float *n) {
    float dr = p[(k+1)*2] - p[k*2], dy = p[(k+1)*2+1] - p[k*2+1];
    float len = sqrtf(dr*dr + dy*dy);
    n[0] = dy/len; // turn the segment 90 degrees
    n[1] = -dr/len;
}

// normal at the end of segment k that touches segment m.
// gentle bend: average the two so curves shade smoothly. sharp corner: keep it sharp
static void pointNormal(const float *p, int np, int k, int m, float *n) {
    float a[2], b[2];
    segNormal(p, k, a);
    n[0] = a[0];
    n[1] = a[1];
    if (m < 0 || m >= np - 1) return; // no neighbour at the ends of the profile
    segNormal(p, m, b);
    if (a[0]*b[0] + a[1]*b[1] > 0.7f) { // bend under about 45 degrees
        n[0] += b[0];
        n[1] += b[1];
    }
}

// surface of revolution: spin the (radius, height) profile p of np points around the y axis.
// texture wraps su times around, and tv times per metre along the profile
void revolve(const float *p, int np, int slices, float su, float tv) {
    int i, k;
    float t0 = 0; // profile length so far
    for (k = 0; k < np - 1; k++) { // one strip per segment
        float dr = p[(k+1)*2] - p[k*2], dy = p[(k+1)*2+1] - p[k*2+1];
        float len = sqrtf(dr*dr + dy*dy), n0[2], n1[2];
        pointNormal(p, np, k, k - 1, n0); // lower end
        pointNormal(p, np, k, k + 1, n1); // upper end
        glBegin(GL_QUAD_STRIP); // start a band of quads
        for (i = 0; i <= slices; i++) {
            float a = 2*PI*i/slices, c = cosf(a), s = sinf(a);
            glNormal3f(n0[0]*c, n0[1], n0[0]*s); // normal, rotated to here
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

// torus lying flat round the y axis: tube of radius r whose middle runs round a circle of radius R.
// arc is how far round it goes (2*PI for a ring, less for a pipe bend starting along +x and turning toward +z).
// the normal at each point is the direction from the tube's middle line out to the surface.
// texture: s runs su times round the arc, t runs tv times round the tube
void torus(float R, float r, float arc, int slices, int sides, float su, float tv) {
    int i, j, k;
    for (j = 0; j < sides; j++) { // one band of quads per step round the tube
        glBegin(GL_QUAD_STRIP);
        for (i = 0; i <= slices; i++) {
            float u = arc*i/slices, cu = cosf(u), sn = sinf(u);
            for (k = j + 1; k >= j; k--) { // far edge of the band first, so the faces point out
                float v = 2*PI*k/sides, cv = cosf(v), sv = sinf(v), d = R + r*cv;
                glNormal3f(cv*cu, sv, cv*sn);
                glTexCoord2f(su*i/slices, tv*k/sides);
                glVertex3f(d*cu, r*sv, d*sn);
            }
        }
        glEnd();
    }
}

// open cylinder up the y axis
void cylinder(float r, float h, int slices) {
    float p[] = { r,0, r,h }; // straight up the side
    revolve(p, 2, slices, 1, 1);
}

#define STEPS 12 // points around the half circle of a ball

// sphere of radius r: a half circle profile spun around
void ball(float r) {
    float p[2*(STEPS+1)];
    int i;
    for (i = 0; i <= STEPS; i++) { // half circle, bottom to top
        float a = -PI/2 + PI*i/STEPS;
        p[2*i] = r*cosf(a);
        p[2*i+1] = r*sinf(a);
    }
    revolve(p, STEPS+1, 20, 1, 1);
}

// ellipsoid with radii rx, ry, rz centred at (x,y,z)
void blob(float x, float y, float z, float rx, float ry, float rz) {
    glPushMatrix(); // save current transform
    glTranslatef(x, y, z); // move to the centre
    glScalef(rx, ry, rz); // stretch a unit ball
    ball(1);
    glPopMatrix(); // restore transform
}

// thin bar of radius r from (x0,y0,z0) to (x1,y1,z1)
void bar(float x0, float y0, float z0, float x1, float y1, float z1, float r) {
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, h = sqrtf(dx*dx + dz*dz);
    glPushMatrix(); // save current transform
    glTranslatef(x0, y0, z0); // start at the first end
    glRotatef(atan2f(-dz, dx)*180/PI, 0, 1, 0); // face the far end
    glRotatef(atan2f(dy, h)*180/PI - 90, 0, 0, 1); // tip y axis down to the far end
    cylinder(r, sqrtf(h*h + dy*dy), 8);
    glPopMatrix(); // restore transform
}

// four side walls of a box, texture repeats every s metres
void walls(float x0, float y0, float z0, float x1, float y1, float z1, float s) {
    glBegin(GL_QUADS); // start the quads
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
    glEnd(); // quads finished
}

// closed box: walls plus top and bottom
void box(float x0, float y0, float z0, float x1, float y1, float z1, float s) {
    walls(x0, y0, z0, x1, y1, z1, s);
    glBegin(GL_QUADS); // start the quads
    glNormal3f(0, 1, 0); // top
    glTexCoord2f(x0/s, z0/s); glVertex3f(x0, y1, z0); glTexCoord2f(x0/s, z1/s); glVertex3f(x0, y1, z1);
    glTexCoord2f(x1/s, z1/s); glVertex3f(x1, y1, z1); glTexCoord2f(x1/s, z0/s); glVertex3f(x1, y1, z0);
    glNormal3f(0, -1, 0); // bottom
    glTexCoord2f(x0/s, z0/s); glVertex3f(x0, y0, z0); glTexCoord2f(x1/s, z0/s); glVertex3f(x1, y0, z0);
    glTexCoord2f(x1/s, z1/s); glVertex3f(x1, y0, z1); glTexCoord2f(x0/s, z1/s); glVertex3f(x0, y0, z1);
    glEnd(); // quads finished
}
