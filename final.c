// Bullet Time: scene clock, cameras, lighting, keyboard and mouse, and main
#include "bullet.h"

// scene clock: everything that moves is worked out from t, so pausing or rewinding just changes t
float t = 0;             // scene time in seconds
static float rate = 1;   // clock rate: 1 normal, below 1 slow motion, negative rewinds
static int paused = 0;   // 1 stops the clock without forgetting the rate
static int lastMs = 0;   // wall clock at the last tick, in milliseconds

// texture files, in the same order as the enum in bullet.h
static const char *texFile[NTEX] = { "roof.bmp", "concrete.bmp", "brick.bmp", "metal.bmp", "louver.bmp", "wood.bmp" };
GLuint tex[NTEX];

// starting view, also used by the reset key
#define AZIM0 35 // orbit angle around the roof, degrees
#define ELEV0 25 // orbit angle above the roof, degrees
#define DIM0  14 // orbit distance is twice this

// clock rates for the time keys
#define SLOWMO 0.15f // bullet time
#define FAST   3     // fast forward

// camera speeds
#define TURN 90      // arrow keys turn this many degrees per second
#define WALK 3       // free camera moves this many metres per second
#define DRAG 0.3f    // mouse drag turns this many degrees per pixel
#define MAXPITCH 85  // never look straight up or down: gluLookAt breaks along the up vector

// view settings
static float azim = AZIM0, elev = ELEV0, dim = DIM0; // orbit angles and zoom
static int freeCam = 0;                      // 1: fly freely instead of orbiting
static float cx, cy, cz, cyaw, cpitch;       // free camera position, heading and pitch in degrees
static unsigned char held[512];              // 1 while a key is held: normal keys at their ASCII code, arrows at 256 + code
static int mouseX, mouseY;                   // last mouse position while dragging

// print the clock and camera mode in the bottom left corner
static void hud(void) {
    char buf[64], *c;
    glDisable(GL_LIGHTING); // flat text, no shading
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST); // always on top
    glMatrixMode(GL_PROJECTION); // edit projection matrix
    glPushMatrix(); // save the 3D projection
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT)); // one unit per pixel
    glMatrixMode(GL_MODELVIEW); // back to modelview
    glPushMatrix(); // save the camera
    glLoadIdentity();
    snprintf(buf, sizeof buf, "t = %.2f  %s x%.2f  %s", t, paused ? "PAUSED" : rate < 0 ? "rewind" : "play",
             fabsf(rate), freeCam ? "free camera" : "orbit");
    glColor3f(0.4f, 1, 0.4f); // Matrix green
    glRasterPos2i(10, 10); // where the text starts
    for (c = buf; *c; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glPopMatrix(); // restore the camera
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(); // restore the 3D projection
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST); // back to normal 3D drawing
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

// perspective projection that fits the window
static void projection(void) {
    float aspect = (float)glutGet(GLUT_WINDOW_WIDTH) / glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION); // edit projection matrix
    glLoadIdentity(); // clear it first
    gluPerspective(55, aspect, freeCam ? 0.05f : dim/20, 4*dim + 100); // free camera gets close to things
    glMatrixMode(GL_MODELVIEW); // back to modelview
}

// draw one frame
static void draw(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    GLfloat key[] = { -0.5f, 1, 0.4f, 0 }; // directional, from the bright patch of sky
    GLfloat fill[] = { 30, 12, -25, 1 }; // positional, cool light off the city; fades across the roof
    GLfloat bounce[] = { 0, -1, 0, 0 }; // from below: light reflected up off the roof

    glClearColor(0.56f, 0.67f, 0.56f, 1); // overcast daytime sky
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // wipe colour and depth
    glLoadIdentity(); // reset the modelview
    if (freeCam) { // look along the heading and pitch from the camera position
        float y = cyaw*PI/180, p = cpitch*PI/180;
        gluLookAt(cx, cy, cz, cx + cosf(p)*sinf(y), cy + sinf(p), cz - cosf(p)*cosf(y),  0, 1, 0);
    } else // circle around the middle of the roof
        gluLookAt(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a), 0, 1, 0,  0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, key); // place lights after the camera so they stay fixed in the world
    glLightfv(GL_LIGHT1, GL_POSITION, fill);
    glLightfv(GL_LIGHT2, GL_POSITION, bounce);
    saveView(); // lets the gun report its muzzle in world coordinates
    muzzleLight();

    rooftop();
    figure(4, 0, -90, HERO); // hero, facing the shooter
    figure(-6, 0, 90, SHOOTER); // shooter, 10 m away
    shots(); // see-through, so last
    hud();
    glutSwapBuffers(); // show the finished frame
}

// keep a pitch angle short of straight up or down
static void clampPitch(float *p) {
    if (*p > MAXPITCH) *p = MAXPITCH;
    if (*p < -MAXPITCH) *p = -MAXPITCH;
}

// start the free camera where the orbit camera is, looking at the same spot
static void enterFree(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    cx = d*cosf(e)*sinf(a); // same position as the orbit camera
    cy = d*sinf(e);
    cz = d*cosf(e)*cosf(a);
    cyaw = atan2f(-cx, cz)*180/PI; // turn to face the middle of the roof
    cpitch = atan2f(1 - cy, sqrtf(cx*cx + cz*cz))*180/PI; // and tilt down to it
}

// runs every frame: move the clock on by real time times speed, and move the camera by held keys
static void idle(void) {
    int ms = glutGet(GLUT_ELAPSED_TIME);
    float dt = (ms - lastMs)/1000.0f; // seconds since last frame
    float turn = TURN*dt; // degrees to turn this frame
    float lr = held[256+GLUT_KEY_RIGHT] - held[256+GLUT_KEY_LEFT]; // -1, 0 or 1
    float ud = held[256+GLUT_KEY_UP] - held[256+GLUT_KEY_DOWN];
    if (!paused) t += rate*dt;
    if (t >= LOOP) t -= LOOP; // run round and round, both ways
    if (t < 0) t += LOOP;
    lastMs = ms;
    if (freeCam) { // arrows look, WASD walk, E/C rise and sink
        float y = cyaw*PI/180, step = WALK*dt; // metres to move this frame
        float fw = held['w'] - held['s'], side = held['d'] - held['a'], up = held['e'] - held['c'];
        cyaw += lr*turn;
        cpitch += ud*turn;
        clampPitch(&cpitch);
        cx += step*(fw*sinf(y) + side*cosf(y)); // forward and sideways along the heading
        cz += step*(-fw*cosf(y) + side*sinf(y));
        cy += step*up;
    } else { // arrows orbit
        azim += lr*turn;
        elev += ud*turn;
        clampPitch(&elev);
    }
    glutPostRedisplay(); // ask for a redraw
}

// arrow key pressed / released
static void special(int key, int x, int y) { held[256 + key] = 1; }
static void specialUp(int key, int x, int y) { held[256 + key] = 0; }

// normal key released
static void keyUp(unsigned char key, int x, int y) { held[tolower(key)] = 0; }

// normal key pressed
static void keyboard(unsigned char key, int x, int y) {
    key = tolower(key); // W and w do the same thing
    held[key] = 1;
    if (key == ' ') paused = !paused; // pause / play
    if (key == '1') rate = 1;             // normal speed
    if (key == '2') rate = SLOWMO;        // bullet time
    if (key == '3') rate = FAST;          // fast forward
    if (key == 'b') rate = -fabsf(rate);  // rewind at the current speed
    if (key == 'j') { t = DODGE - 0.5f; rate = SLOWMO; paused = 0; } // jump to the dodge in bullet time
    if (key == '+' || key == '=') dim /= 1.1f;
    if (key == '-' || key == '_') dim *= 1.1f;
    if (key == 'f') { // switch camera, starting the free one from the current view
        freeCam = !freeCam;
        if (freeCam) enterFree();
    }
    if (key == 'r') { azim = AZIM0; elev = ELEV0; dim = DIM0; t = 0; rate = 1; paused = 0; freeCam = 0; }
    if (key == 'q' || key == 27) exit(0);
    projection(); // zoom or camera mode changed
}

// mouse button pressed: remember where the drag starts
static void mouse(int button, int state, int x, int y) {
    mouseX = x;
    mouseY = y;
}

// mouse dragged: look around (free camera) or orbit
static void motion(int x, int y) {
    float dx = DRAG*(x - mouseX), dy = DRAG*(y - mouseY);
    if (freeCam) {
        cyaw += dx;
        cpitch -= dy;
        clampPitch(&cpitch);
    } else {
        azim -= dx;
        elev += dy;
        clampPitch(&elev);
    }
    mouseX = x;
    mouseY = y;
}

// window resized
static void reshape(int w, int h) {
    glViewport(0, 0, w, h); // draw over whole window
    projection(); // fix the aspect ratio
}

int main(int argc, char **argv) {
    // overcast day, green like the film: key, fill and bounce lights over a low ambient so shapes read
    GLfloat amb[] = { 0.07f, 0.11f, 0.07f, 1 };
    GLfloat key[] = { 0.82f, 1.0f, 0.74f, 1 }, keySpec[] = { 0.6f, 0.7f, 0.58f, 1 };
    GLfloat fill[] = { 0.2f, 0.32f, 0.26f, 1 }, bounce[] = { 0.1f, 0.13f, 0.09f, 1 };
    int i;

    glutInit(&argc, argv); // start GLUT
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH); // ask for depth buffer
    glutInitWindowSize(1100, 750); // initial window size
    glutCreateWindow("Bullet Time"); // open the window

    glEnable(GL_DEPTH_TEST); // hidden surface removal
    glEnable(GL_LIGHTING); // shade with lights
    glEnable(GL_LIGHT0); // key light
    glEnable(GL_LIGHT1); // fill light
    glEnable(GL_LIGHT2); // bounce light
    glEnable(GL_NORMALIZE); // fix normals after scaling
    glEnable(GL_TEXTURE_2D); // textures on
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // texture times lighting
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb); // dim light everywhere
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1); // highlights from the real eye position
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR); // highlights not dimmed by textures
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key);
    glLightfv(GL_LIGHT0, GL_SPECULAR, keySpec);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.02f); // fill fades with distance
    glLightfv(GL_LIGHT2, GL_DIFFUSE, bounce);
    noTint(); // start with no tint
    for (i = 0; i < NTEX; i++) tex[i] = loadBMP(texFile[i]);

    glutDisplayFunc(draw); // callback: draw frame
    glutReshapeFunc(reshape); // callback: window resized
    glutSpecialFunc(special); // callback: arrow pressed
    glutSpecialUpFunc(specialUp); // callback: arrow released
    glutKeyboardFunc(keyboard); // callback: key pressed
    glutKeyboardUpFunc(keyUp); // callback: key released
    glutMouseFunc(mouse); // callback: mouse button
    glutMotionFunc(motion); // callback: mouse drag
    glutIgnoreKeyRepeat(1); // movement comes from held keys, not repeats
    glutIdleFunc(idle); // callback: every frame
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop(); // run until quit
    return 0;
}
