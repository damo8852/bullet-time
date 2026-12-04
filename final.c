// Bullet Time: scene clock, cameras, lighting, keyboard and mouse, and main
#include "bullet.h"

// scene clock: everything that moves is worked out from t, so pausing or rewinding just changes t
float t = 0;             // scene time in seconds
static float rate = 1;   // clock rate: 1 normal, below 1 slow motion, negative rewinds
static int paused = 0;   // 1 stops the clock without forgetting the rate
static int lastMs = 0;   // wall clock at the last tick, in milliseconds

// texture files, in the same order as the enum in bullet.h
static const char *texFile[NTEX] = { "roof.bmp", "concrete.bmp", "brick.bmp", "metal.bmp", "louver.bmp", "wood.bmp", "code.bmp" };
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
#define WALK 3       // walk camera moves this many metres per second
#define FLY  10      // free camera flies this many metres per second
#define DRAG 0.3f    // mouse drag turns this many degrees per pixel
#define MAXPITCH 85  // never look straight up or down: gluLookAt breaks along the up vector
#define EYE 1.7f     // walking eye height
#define EDGE (ROOF - WALL - 0.3f) // walking stops this far out, short of the parapet

// view settings
static float azim = AZIM0, elev = ELEV0, dim = DIM0; // orbit angles and zoom
static float fov = 55;                       // field of view, degrees: cinematic mode zooms it
static int freeCam = 0;                      // 0 orbit, 1 fly freely, 2 walk on the roof at eye height, 3 cinematic
static float cx, cy, cz, cyaw, cpitch;       // free camera position, heading and pitch in degrees
static unsigned char held[512];              // 1 while a key is held: normal keys at their ASCII code, arrows at 256 + code
static int mouseX, mouseY;                   // last mouse position while dragging

// p = a + u*(b - a), with u eased in and out over 0..1
static void glide(float *p, const float *a, const float *b, float u) {
    int i;
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    u = u*u*(3 - 2*u);
    for (i = 0; i < 3; i++) p[i] = a[i] + u*(b[i] - a[i]);
}

// cinematic mode: a scripted camera for each stretch of the scene clock. Sets the eye and the point
// looked at, and returns how fast the clock runs during that shot
static float cinema(float *eye, float *at) {
    static const float craneA[] = { 45, 35, 40 }, craneB[] = { 9, 2.5f, 7 }, mid[] = { -1, 1.2f, 0 };
    static const float shoulderA[] = { -7.4f, 1.8f, 0.7f }, shoulderB[] = { -7.0f, 1.75f, 0.55f }, hero[] = { 4, 1.3f, 0 };
    static const float lowA[] = { -6.3f, 0.2f, 2.8f }, lowB[] = { -5.6f, 0.3f, 2.4f }, lowAt[] = { 4, 0.9f, 0 };
    static const float pullA[] = { 6, 1.5f, 4 }, pullB[] = { 25, 30, 25 }, pullAt[] = { 0, 0.5f, 0 };
    static const float agentA[] = { -2.2f, 0.9f, 9.6f }, agentB[] = { -1.9f, 1.3f, 9.0f }; // low behind the agent at (-1,8)
    float p[3], u;
    fov = 55; // normal lens unless a shot says otherwise
    if (t < 2.2f) { // opening: swing round the helicopter as it holds over the roof, rotors chopping
        float a = (60 + 50*t/2.2f)*PI/180;
        heliAt(at);
        eye[0] = at[0] - 13*cosf(a); eye[1] = at[1] - 1.5f + 0.8f*t; eye[2] = at[2] + 13*sinf(a);
        fov = 45;
        return 1;
    }
    if (t < DODGE - 3) { // up past an agent's raised gun at the helicopter, creeping in
        glide(eye, agentA, agentB, (t - 2.2f)/(DODGE - 5.2f));
        heliAt(at);
        return 0.6f;
    }
    if (t < DODGE - 1) { // crane down out of the city onto the roof
        glide(eye, craneA, craneB, (t - DODGE + 3)/2);
        glide(at, mid, mid, 0);
        return 1;
    }
    if (t < DODGE - 0.6f) { // over the shooter's shoulder as the gun comes up, creeping in
        glide(eye, shoulderA, shoulderB, (t - DODGE + 1)/0.4f);
        glide(at, hero, hero, 0);
        return 0.35f;
    }
    if (t < DODGE) { // dolly zoom on the hero's face: the camera pulls back while the lens zooms in,
                     // so his face holds its size while the world behind him stretches away
        float s = (t - DODGE + 0.6f)/0.6f, d = 1.2f + 2.6f*s*s;
        eye[0] = 4 - d; eye[1] = 1.74f; eye[2] = 0.05f;
        at[0] = 4; at[1] = 1.72f; at[2] = 0;
        fov = 2*atanf(0.32f/d)*180/PI; // 0.32 m of face fills the frame at any distance
        return 0.5f;
    }
    if (t < DODGE + 2.6f) { // bullet time: all the way round him as he goes back
        float s = (t - DODGE)/2.6f, a = (-180 + 360*s)*PI/180, h = 1.5f - 0.6f*s, r = 3.2f - 0.6f*s, shake = 0;
        int i;
        for (i = 0; i < NSHOTS; i++) // each shot jolts the camera
            if (t >= shotT[i] && t < shotT[i] + 0.12f) shake = 0.03f*(1 - (t - shotT[i])/0.12f);
        eye[0] = 4.3f + r*cosf(a); eye[1] = h + shake*sinf(t*170); eye[2] = r*sinf(a) + shake*cosf(t*130);
        at[0] = 4.3f; at[1] = 1.3f - 0.45f*s; at[2] = 0; // follow him down as he goes back
        return s < 0.06f ? 0.5f - 6.5f*s : 0.11f; // slam the brakes as the gun goes off, then crawl
    }
    if (t < DODGE + 3.9f && bulletAt(NSHOTS - 1, p)) { // ride alongside the last bullet as it skims over him
        eye[0] = p[0] - 0.5f; eye[1] = p[1] + 0.15f; eye[2] = p[2] + 0.45f;
        at[0] = p[0] + 1; at[1] = p[1] - 0.1f; at[2] = p[2];
        return 0.3f;
    }
    if (t < DODGE + 6) { // down on the roof by the casings, looking across at him
        glide(eye, lowA, lowB, (t - DODGE - 3.9f)/2.1f);
        glide(at, lowAt, lowAt, 0);
        return 1;
    }
    u = (t - DODGE - 6)/(LOOP - DODGE - 6); // he stands; pull up and away over the city
    glide(eye, pullA, pullB, u);
    glide(at, pullAt, pullAt, 0);
    return 1;
}

// everyone on the roof: the hero, the shooter facing him 10 m away, and the agents firing up at the helicopter
static void people(void) {
    figure(4, 0, -90, HERO);
    figure(-6, 0, 90, SHOOTER);
    figure(-1, 8, 0, AGENT);
    figure(-3, -7, 0, AGENT);
    figure(7, -8, 0, AGENT);
}

int shadowing = 0;
static const GLfloat keyDir[] = { -0.5f, 1, 0.4f, 0 }; // key light: directional, from the bright patch of sky

// shadows on the roof: draw the figures and everything on the roof again, squashed flat onto the floor
// along the key light, in see-through black. The stencil keeps them on the floor (1) and stops overlapping
// shadows darkening twice (each pixel goes to 2 once shadowed)
static void shadows(void) {
    GLfloat m[16], plane[] = { 0, 1, 0, -0.002f }; // just above the floor
    float dot = plane[1]*keyDir[1];
    int i, j;
    for (i = 0; i < 4; i++) // shadow matrix: dot*I - light * plane, column-major
        for (j = 0; j < 4; j++)
            m[j*4 + i] = (i == j ? dot : 0) - keyDir[i]*plane[j];
    shadowing = 1;
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 1, ~0u);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1, -1); // win against the floor it lies on
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // texture times black is black, even in code vision
    glColor4f(0, 0, 0, codeVision ? 0.65f : 0.55f); // shadow darkness
    glPushMatrix(); // save the camera
    glMultMatrixf(m);
    roofProps();
    people();
    pigeons();
    glPopMatrix(); // restore the camera
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, codeVision ? GL_ADD : GL_MODULATE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    shadowing = 0;
}

static int showHelp = 1; // controls panel in the top right corner, h hides it

// list of keys in the top right corner on a dark panel, or a one-line hint when hidden
static void help(int w, int h) {
    static const char *lines[][2] = { // key, what it does
        { "h", "hide controls" },
        { "space", "pause / play" },
        { "1  2  3", "normal / bullet time / fast" },
        { "b", "rewind" },
        { "j", "jump to the dodge" },
        { "m", "cinematic mode" },
        { "v", "code vision" },
        { "n", "rain" },
        { "f", "camera: orbit, free, walk" },
        { "arrows, drag", "look / orbit" },
        { "w a s d", "move (free: fly where you look)" },
        { "e  c", "rise / sink (free)" },
        { "+  -", "zoom (orbit)" },
        { "r   q", "reset, quit" },
    };
    static const char *hint[2] = { "h", "show controls" };
    int i, k, n = showHelp ? sizeof lines / sizeof *lines : 1, lh = 16, pw = 250;
    int x = w - pw - 10, top = h - 10 - (freeCam == 3 ? (h - w/2.39f)/2 : 0); // below the cinema bar
    if (top > h - 10) top = h - 10;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0.05f, 0, 0.6f); // dark see-through panel
    glRecti(x - 8, top - n*lh - 8, w - 10, top + 2);
    glDisable(GL_BLEND);
    glColor3f(0.4f, 1, 0.4f);
    for (i = 0; i < n; i++)
        for (k = 0; k < 2; k++) { // key column, then description column
            const char *c = showHelp ? lines[i][k] : hint[k];
            glRasterPos2i(x + 90*k, top - (i + 1)*lh + 3);
            for (; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
}

// print the clock and camera mode in the bottom left corner
static void hud(void) {
    char buf[80], *c;
    float eye[3], at[3], r = freeCam == 3 ? cinema(eye, at) : rate; // cinematic shots set their own speed
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT), bar = (h - w/2.39f)/2;
    glDisable(GL_LIGHTING); // flat text, no shading
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST); // always on top
    glDisable(GL_FOG); // the haze would wash the text out
    glMatrixMode(GL_PROJECTION); // edit projection matrix
    glPushMatrix(); // save the 3D projection
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT)); // one unit per pixel
    glMatrixMode(GL_MODELVIEW); // back to modelview
    glPushMatrix(); // save the camera
    glLoadIdentity();
    if (freeCam == 3) { // cinematic: a green cast while time crawls, and widescreen bars
        if (r < 0.3f) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.1f, 0.9f, 0.3f, 0.13f);
            glRecti(0, 0, w, h);
            glDisable(GL_BLEND);
        }
        glColor3f(0, 0, 0);
        if (bar > 0) {
            glRecti(0, 0, w, bar);
            glRecti(0, h - bar, w, h);
        }
    }
    snprintf(buf, sizeof buf, "t = %.2f  %s x%.2f  %s", t, paused ? "PAUSED" : r < 0 ? "rewind" : "play",
             fabsf(r), (const char*[]){ "orbit", "free camera", "walk", "cinematic" }[freeCam]);
    if (codeVision) strcat(buf, "  CODE");
    help(w, h);
    glColor3f(0.4f, 1, 0.4f); // Matrix green
    glRasterPos2i(10, 10); // where the text starts
    for (c = buf; *c; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glPopMatrix(); // restore the camera
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(); // restore the 3D projection
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST); // back to normal 3D drawing
    glEnable(GL_FOG);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

// perspective projection that fits the window
static void projection(void) {
    float aspect = (float)glutGet(GLUT_WINDOW_WIDTH) / glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION); // edit projection matrix
    glLoadIdentity(); // clear it first
    gluPerspective(fov, aspect, freeCam ? 0.05f : dim/20, 4*dim + 400); // free camera gets close to things; far enough for the city
    glMatrixMode(GL_MODELVIEW); // back to modelview
}

// draw one frame
static void draw(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    GLfloat fill[] = { 30, 12, -25, 1 }; // positional, cool light off the city; fades across the roof
    GLfloat bounce[] = { 0, -1, 0, 0 }; // from below: light reflected up off the roof

    if (codeVision) glClearColor(0, 0, 0, 1); // code vision: black void
    else glClearColor(0.56f, 0.67f, 0.56f, 1); // overcast daytime sky
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); // wipe colour, depth, stencil
    if (freeCam == 3) { // the scripted shot may zoom the lens too
        float eye[3], at[3];
        cinema(eye, at);
        projection();
    }
    glLoadIdentity(); // reset the modelview
    if (freeCam == 3) { // scripted shot
        float eye[3], at[3];
        cinema(eye, at);
        gluLookAt(eye[0], eye[1], eye[2], at[0], at[1], at[2],  0, 1, 0);
    } else if (freeCam) { // look along the heading and pitch from the camera position
        float y = cyaw*PI/180, p = cpitch*PI/180;
        gluLookAt(cx, cy, cz, cx + cosf(p)*sinf(y), cy + sinf(p), cz - cosf(p)*cosf(y),  0, 1, 0);
    } else // circle around the middle of the roof
        gluLookAt(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a), 0, 1, 0,  0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, keyDir); // place lights after the camera so they stay fixed in the world
    glLightfv(GL_LIGHT1, GL_POSITION, fill);
    glLightfv(GL_LIGHT2, GL_POSITION, bounce);
    codeSurfaces(); // code vision on or off, set up while the camera is in place
    saveView(); // lets the gun report its muzzle in world coordinates
    muzzleLight();

    skyline();
    rooftop();
    people();
    pigeons();
    easterEgg();
    helicopter();
    shadows();
    shots(); // see-through, so last
    rain();
    codeRain();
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
    if (freeCam == 3) { // cinematic: each shot sets its own speed
        float eye[3], at[3];
        if (!paused) t += cinema(eye, at)*dt;
    } else if (!paused) t += rate*dt;
    if (t >= LOOP) t -= LOOP; // run round and round, both ways
    if (t < 0) t += LOOP;
    lastMs = ms;
    if (freeCam) { // arrows look, WASD move (flying: forward goes where you look), E/C rise and sink
        float y = cyaw*PI/180, p = cpitch*PI/180, step = (freeCam == 1 ? FLY : WALK)*dt; // metres this frame
        float fw = held['w'] - held['s'], side = held['d'] - held['a'], up = held['e'] - held['c'];
        float flat = freeCam == 1 ? cosf(p) : 1, nx, ny, nz; // walking stays level whatever the pitch
        cyaw += lr*turn;
        cpitch += ud*turn;
        clampPitch(&cpitch);
        nx = cx + step*(fw*flat*sinf(y) + side*cosf(y)); // forward and sideways along the heading
        nz = cz + step*(-fw*flat*cosf(y) + side*sinf(y));
        ny = cy + step*(up + (freeCam == 1 ? fw*sinf(p) : 0));
        if (freeCam == 2) { // walking: feet on the roof, kept inside the parapet
            ny = EYE;
            nx = nx > EDGE ? EDGE : nx < -EDGE ? -EDGE : nx;
            nz = nz > EDGE ? EDGE : nz < -EDGE ? -EDGE : nz;
        }
        // slide along walls: take each part of the move only if it keeps the camera out of things
        if (!solid(nx, cy, cz)) cx = nx;
        if (!solid(cx, ny, cz)) cy = ny;
        if (!solid(cx, cy, nz)) cz = nz;
    } else { // arrows orbit
        static float okA = AZIM0, okE = ELEV0, okD = DIM0; // last orbit that was clear of everything
        float a, e, d;
        azim += lr*turn;
        elev += ud*turn;
        clampPitch(&elev);
        a = azim*PI/180; e = elev*PI/180; d = 2*dim; // keys, drag and zoom all land here: undo any that went inside
        if (solid(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a))) { azim = okA; elev = okE; dim = okD; }
        else { okA = azim; okE = elev; okD = dim; }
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
    if (key == 'v') codeVision = !codeVision; // see the code
    if (key == 'h') showHelp = !showHelp;     // controls panel
    if (key == 'n') raining = !raining;       // rain on / off
    if (key == 'm') { // cinematic mode on / off, from the top
        freeCam = freeCam == 3 ? 0 : 3;
        fov = 55;
        t = 0;
        paused = 0;
    }
    if (key == 'f') { // next camera: orbit, free, walk
        freeCam = (freeCam + 1) % 3;
        fov = 55;
        if (freeCam == 1) enterFree(); // start from the current view
        if (freeCam == 2) { cx = 0; cz = 9; cy = EYE; cyaw = -5; cpitch = 0; } // stand side-on to the face-off
    }
    if (key == 'r') { azim = AZIM0; elev = ELEV0; dim = DIM0; t = 0; rate = 1; paused = 0; freeCam = 0; fov = 55; }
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
    GLfloat key[] = { 0.95f, 1.08f, 0.86f, 1 }, keySpec[] = { 0.9f, 1.0f, 0.85f, 1 }; // bright enough to glint off the glass
    GLfloat fill[] = { 0.2f, 0.32f, 0.26f, 1 }, bounce[] = { 0.1f, 0.13f, 0.09f, 1 };
    int i;

    glutInit(&argc, argv); // start GLUT
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL); // depth buffer, and stencil for the shadows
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
    glEnable(GL_FOG); // haze over the city, the colour of the sky
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 60);
    glFogf(GL_FOG_END, 300); // far enough that the tall towers still read
    glFogfv(GL_FOG_COLOR, (GLfloat[]){ 0.56f, 0.67f, 0.56f, 1 });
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
