#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265f

// scene clock: everything that moves is a function of t, never stepped per frame
static float t = 0;          // scene time in seconds
static float speed = 1;      // clock rate (0 when paused)
static int   lastMs = 0;     // wall clock at last tick

// view settings
static float azim = 35, elev = 20, dim = 10;    // orbit angles and zoom

// surface of revolution, s wraps su times around, t - profile length
static void revolve(const float *p, int np, int slices, float su, float tv) {
    int i, k;
    float t0 = 0; // profile length
    for (k = 0; k < np - 1; k++) { // one strip per segment
        float dr = p[(k+1)*2] - p[k*2], dy = p[(k+1)*2+1] - p[k*2+1];
        float len = sqrtf(dr*dr + dy*dy);
        float nr = dy/len, ny = -dr/len; // outward normal segment
        glBegin(GL_QUAD_STRIP); // start band of quads
        for (i = 0; i <= slices; i++) {
            float a = 2*PI*i/slices, c = cosf(a), s = sinf(a);
            glNormal3f(nr*c, ny, nr*s); // rotated to here
            glTexCoord2f(su*i/slices, tv*t0); // texture coord
            glVertex3f(p[k*2]*c, p[k*2+1], p[k*2]*s); // lower corner
            glTexCoord2f(su*i/slices, tv*(t0 + len));
            glVertex3f(p[(k+1)*2]*c, p[(k+1)*2+1], p[(k+1)*2]*s); // upper corner
        }
        glEnd(); // strip finished
        t0 += len;
    }
}

static void colour(float r, float g, float b) {
    GLfloat c[4] = { r, g, b, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, c);
}

// ground split into tiles so lighting varies across it
static void ground(void) {
    int i, j, n = 40;
    float s = 40.0f/n;
    glNormal3f(0, 1, 0); // faces up
    glBegin(GL_QUADS);
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            float x = -20 + i*s, z = -20 + j*s;
            float g = (i + j) % 2 ? 0.30f : 0.25f; // checker so motion is visible
            GLfloat c[4] = { g, g, g, 1 };
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, c);
            glVertex3f(x, 0, z); glVertex3f(x, 0, z+s);
            glVertex3f(x+s, 0, z+s); glVertex3f(x+s, 0, z);
        }
    glEnd();
}

static void label(float x, float y, float z, const char *s) {
    glRasterPos3f(x, y, z);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *s++);
}

// x red, y green, z blue
static void axes(void) {
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor3f(1, 0, 0); glVertex3f(0, 0.01f, 0); glVertex3f(3, 0.01f, 0);
    glColor3f(0, 1, 0); glVertex3f(0, 0.01f, 0); glVertex3f(0, 3, 0);
    glColor3f(0, 0.4f, 1); glVertex3f(0, 0.01f, 0); glVertex3f(0, 0.01f, 3);
    glEnd();
    glColor3f(1, 1, 1);
    label(3.1f, 0, 0, "X"); label(0, 3.1f, 0, "Y"); label(0, 0, 3.1f, "Z");
    glEnable(GL_LIGHTING);
}

// spinning test pillar, angle comes straight from t so pause/rewind just work
static void clockTest(void) {
    static const float prof[] = { 0.6f,0, 0.6f,0.2f, 0.25f,0.3f, 0.25f,2.0f, 0.5f,2.2f, 0,2.4f };
    glPushMatrix();
    glTranslatef(4, 0, -4);
    glRotatef(45*t, 0, 1, 0); // 45 deg per scene second
    glScalef(1, 1, 0.5f); // squashed so the spin is visible
    colour(0.2f, 0.7f, 0.3f);
    revolve(prof, 6, 32, 1, 1);
    glPopMatrix();
}

// clock and speed in the corner
static void hud(void) {
    char buf[64];
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    snprintf(buf, sizeof buf, "t = %.2f  %s", t, speed ? "playing" : "PAUSED");
    glColor3f(0.4f, 1, 0.4f);
    glRasterPos2i(10, 10);
    for (char *c = buf; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

static void projection(void) {
    float aspect = (float)glutGet(GLUT_WINDOW_WIDTH) / glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(55, aspect, dim/20, 4*dim + 100);
    glMatrixMode(GL_MODELVIEW);
}

static void draw(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    GLfloat light[] = { 5, 12, 8, 1 };

    glClearColor(0.02f, 0.04f, 0.03f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    gluLookAt(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a), 0, 1, 0,  0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, light); // fixed in world

    ground();
    axes();
    clockTest();
    hud();
    glutSwapBuffers();
}

// advance the clock by real elapsed time times speed
static void idle(void) {
    int ms = glutGet(GLUT_ELAPSED_TIME);
    t += speed*(ms - lastMs)/1000.0f;
    lastMs = ms;
    glutPostRedisplay();
}

static void special(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT)  azim -= 4;
    if (key == GLUT_KEY_RIGHT) azim += 4;
    if (key == GLUT_KEY_UP)    elev += 3;
    if (key == GLUT_KEY_DOWN)  elev -= 3;
    if (elev > 85) elev = 85; // gluLookAt needs up != view
    if (elev < -85) elev = -85;
}

static void keyboard(unsigned char key, int x, int y) {
    if (key == ' ') speed = speed ? 0 : 1; // pause / play
    if (key == '+' || key == '=') dim /= 1.1f;
    if (key == '-' || key == '_') dim *= 1.1f;
    if (key == 'r') { azim = 35; elev = 20; dim = 10; t = 0; speed = 1; }
    if (key == 'q' || key == 27) exit(0);
    projection(); // zoom changed
}

static void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    projection();
}

int main(int argc, char **argv) {
    GLfloat amb[] = { 0.15f, 0.15f, 0.15f, 1 };

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1100, 750);
    glutCreateWindow("Bullet Time");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE); // fix normals after scaling
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

    glutDisplayFunc(draw);
    glutReshapeFunc(reshape);
    glutSpecialFunc(special);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(idle);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
    return 0;
}
