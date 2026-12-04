// Bullet Time: scene clock, cameras, lighting, input, main
#include "bullet.h"

// scene clock: everything that moves is worked out from t, so pause and rewind just change t
float t = 0;             // scene time, seconds
static float rate = 1;   // 1 normal, <1 slow, negative rewinds
static int paused = 0;   // keeps the rate while stopped
static int lastMs = 0;   // wall clock last frame, ms

// same order as the enum in bullet.h
static const char *texFile[NTEX] = { "roof.bmp", "concrete.bmp", "brick.bmp", "metal.bmp", "louver.bmp", "wood.bmp", "code.bmp" };
GLuint tex[NTEX];

// starting view, also for reset
#define AZIM0 35 // orbit angle round, degrees
#define ELEV0 25 // orbit angle up, degrees
#define DIM0  14 // half the orbit distance

// time key rates
#define SLOWMO 0.15f // bullet time
#define FAST   3     // fast forward

// camera speeds
#define TURN 90      // arrow keys, degrees/s
#define WALK_SPEED 3 // walk camera, m/s
#define FLY_SPEED 10 // free camera, m/s (towers are 170 m, walking pace felt stuck)
#define DRAG 0.3f    // mouse, degrees per pixel
#define ZOOM 1.1f    // orbit distance per + or - press
#define MAXPITCH 85  // gluLookAt breaks looking straight up or down
#define EYE 1.7f     // walking eye height
#define EDGE (ROOF - WALL - 0.3f) // walking stops short of the parapet

// view settings
#define LENS 55 // normal field of view, degrees
static float azim = AZIM0, elev = ELEV0, dim = DIM0; // orbit
static float fov = LENS;                     // cinematic mode zooms it
enum { ORBIT, FREE, WALK, CINEMA };          // camera modes, f cycles the first three
static int mode = ORBIT;
static float cx, cy, cz, cyaw, cpitch;       // free camera position, heading, pitch
#define ARROW 256                            // arrow keys stored after the ASCII keys
static unsigned char held[2*ARROW];          // held keys: ASCII, then arrows
static int mouseX, mouseY;                   // last drag position

// p = a + u*(b - a), u eased in and out
static void glide(float *p, const float *a, const float *b, float u) {
    int i;
    u = ease(u);
    for (i = 0; i < 3; i++) p[i] = a[i] + u*(b[i] - a[i]);
}

// cinematic shot ends, seconds (each shot starts where the last one ended)
#define HELI_END   2.2f           // round the helicopter
#define AGENT_END  (DODGE - 3)    // past an agent
#define CRANE_END  (DODGE - 1)    // crane down
#define OVER_END   (DODGE - 0.6f) // over the shoulder, then the dolly zoom to DODGE
#define CIRCLE_END (DODGE + 2.6f) // bullet time circle
#define RIDE_END   (DODGE + 3.9f) // beside the bullet
#define LOW_END    (DODGE + 6)    // by the casings, then pull away to LOOP
#define JOLT       0.12f          // camera shake per shot, seconds
#define SCOPE      2.39f          // cinema widescreen, width:height

// cinematic mode: a scripted shot per stretch of the clock. sets eye and target, returns the clock
// speed for the shot (scripting off t means the shots replay exactly every loop)
static float cinema(float *eye, float *at) {
    static const float craneA[] = { 45, 35, 40 }, craneB[] = { 9, 2.5f, 7 }, mid[] = { -1, 1.2f, 0 };
    static const float shoulderA[] = { -7.4f, 1.8f, 0.7f }, shoulderB[] = { -7.0f, 1.75f, 0.55f }, hero[] = { HERO_X, 1.3f, 0 };
    static const float lowA[] = { -6.3f, 0.2f, 2.8f }, lowB[] = { -5.6f, 0.3f, 2.4f }, lowAt[] = { HERO_X, 0.9f, 0 };
    static const float pullA[] = { 6, 1.5f, 4 }, pullB[] = { 25, 30, 25 }, pullAt[] = { 0, 0.5f, 0 };
    static const float agentA[] = { -2.2f, 0.9f, 9.6f }, agentB[] = { -1.9f, 1.3f, 9.0f }; // behind the agent at (-1,8)
    float p[3], u;
    fov = LENS;
    if (t < HELI_END) { // round the helicopter lifting off, 13 m out
        float a = (60 + 50*t/HELI_END)*PI/180;
        heliAt(at);
        eye[0] = at[0] - 13*cosf(a); eye[1] = at[1] + 1.0f + 0.6f*t; eye[2] = at[2] + 13*sinf(a);
        fov = 45;
        return 1;
    }
    if (t < AGENT_END) { // up past an agent's gun at it
        glide(eye, agentA, agentB, (t - HELI_END)/(AGENT_END - HELI_END));
        heliAt(at);
        return 0.6f;
    }
    if (t < CRANE_END) { // crane down onto the roof
        glide(eye, craneA, craneB, (t - AGENT_END)/(CRANE_END - AGENT_END));
        glide(at, mid, mid, 0);
        return 1;
    }
    if (t < OVER_END) { // over the shooter's shoulder
        glide(eye, shoulderA, shoulderB, (t - CRANE_END)/(OVER_END - CRANE_END));
        glide(at, hero, hero, 0);
        return 0.35f;
    }
    if (t < DODGE) { // dolly zoom: pull back while zooming in, face holds its size, background stretches
        float s = (t - OVER_END)/(DODGE - OVER_END), d = 1.2f + 2.6f*s*s;
        eye[0] = HERO_X - d; eye[1] = 1.74f; eye[2] = 0.05f;
        at[0] = HERO_X; at[1] = 1.72f; at[2] = 0;
        fov = 2*atanf(0.32f/d)*180/PI; // 0.32 m of face fills the frame
        return 0.5f;
    }
    if (t < CIRCLE_END) { // bullet time: full circle round the dodge
        float s = (t - DODGE)/(CIRCLE_END - DODGE), a = (-180 + 360*s)*PI/180, h = 1.5f - 0.6f*s, r = 3.2f - 0.6f*s, shake = 0;
        int i;
        for (i = 0; i < NSHOTS; i++) // jolt per shot
            if (t >= shotT[i] && t < shotT[i] + JOLT) shake = 0.03f*(1 - (t - shotT[i])/JOLT);
        eye[0] = HERO_X + 0.3f + r*cosf(a); eye[1] = h + shake*sinf(t*170); eye[2] = r*sinf(a) + shake*cosf(t*130);
        at[0] = HERO_X + 0.3f; at[1] = 1.3f - 0.45f*s; at[2] = 0; // follow him down (he falls back 0.3 m)
        return s < 0.06f ? 0.5f - 6.5f*s : 0.11f; // slam to a crawl as the gun fires
    }
    if (t < RIDE_END && bulletAt(NSHOTS - 1, p)) { // ride beside the last bullet
        eye[0] = p[0] - 0.5f; eye[1] = p[1] + 0.15f; eye[2] = p[2] + 0.45f;
        at[0] = p[0] + 1; at[1] = p[1] - 0.1f; at[2] = p[2];
        return 0.3f;
    }
    if (t < LOW_END) { // low by the casings
        glide(eye, lowA, lowB, (t - RIDE_END)/(LOW_END - RIDE_END));
        glide(at, lowAt, lowAt, 0);
        return 1;
    }
    u = (t - LOW_END)/(LOOP - LOW_END); // pull away over the city
    glide(eye, pullA, pullB, u);
    glide(at, pullAt, pullAt, 0);
    return 1;
}

// everyone on the roof: hero, shooter, agents at the helicopter
static void people(void) {
    figure(HERO_X, 0, -90, HERO);
    figure(SHOOTER_X, 0, 90, SHOOTER);
    figure(-1, 8, 0, AGENT);
    figure(-3, -7, 0, AGENT);
    figure(7, -8, 0, AGENT);
}

int shadowing = 0;
static const GLfloat keyDir[] = { -0.5f, 1, 0.4f, 0 }; // key light, directional

// projected shadows: roof things drawn again flattened along the key light in see-through black.
// stencil keeps them on the floor and stops overlaps darkening twice (GL 1.1 has no shadow maps)
static void shadows(void) {
    GLfloat m[16], plane[] = { 0, 1, 0, -0.002f }; // just above the floor
    float dot = plane[1]*keyDir[1];
    int i, j;
    for (i = 0; i < 4; i++) // shadow matrix dot*I - light*plane, column-major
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
    glPolygonOffset(-1, -1); // win against the floor
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // black even in code vision
    glColor4f(0, 0, 0, codeVision ? 0.65f : 0.55f); // darkness
    glPushMatrix();
    glMultMatrixf(m);
    roofProps();
    people();
    pigeons();
    glPopMatrix();
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, codeVision ? GL_ADD : GL_MODULATE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    shadowing = 0;
}

static int showHelp = 1; // controls panel, h hides
#define MARGIN 10           // text in from the window edge, pixels
#define GREEN 0.4f, 1, 0.4f  // terminal green

// controls panel top right, or a one-line hint
static void help(int w, int h) {
    static const char *lines[][2] = { // key, action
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
    int i, k, n = showHelp ? sizeof lines / sizeof *lines : 1, lh = 16, pw = 250, col = 90; // line height, panel width, action column
    int x = w - pw - MARGIN, top = h - MARGIN - (mode == CINEMA ? (h - w/SCOPE)/2 : 0); // below the cinema bar
    if (top > h - MARGIN) top = h - MARGIN;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0.05f, 0, 0.6f); // see-through panel
    glRecti(x - 8, top - n*lh - 8, w - MARGIN, top + 2);
    glDisable(GL_BLEND);
    glColor3f(GREEN);
    for (i = 0; i < n; i++)
        for (k = 0; k < 2; k++) { // key column, action column
            const char *c = showHelp ? lines[i][k] : hint[k];
            glRasterPos2i(x + col*k, top - (i + 1)*lh + 3);
            for (; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
}

// clock and camera mode bottom left, cinema bars and slow-mo tint
static void hud(void) {
    char buf[80], *c;
    float eye[3], at[3], r = mode == CINEMA ? cinema(eye, at) : rate; // shots set their own speed
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT), bar = (h - w/SCOPE)/2;
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST); // always on top
    glDisable(GL_FOG); // would wash out the text
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT)); // pixels
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    if (mode == CINEMA) { // green cast while time crawls, widescreen bars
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
             fabsf(r), (const char*[]){ "orbit", "free camera", "walk", "cinematic" }[mode]);
    if (codeVision) strcat(buf, "  CODE");
    help(w, h);
    glColor3f(GREEN);
    glRasterPos2i(MARGIN, MARGIN);
    for (c = buf; *c; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

// perspective to fit the window
static void projection(void) {
    float aspect = (float)glutGet(GLUT_WINDOW_WIDTH) / glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, aspect, mode != ORBIT ? 0.05f : dim/20, 4*dim + 400); // close near plane when flying, far enough for the city
    glMatrixMode(GL_MODELVIEW);
}

// draw one frame
static void draw(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    GLfloat fill[] = { 30, 12, -25, 1 }; // cool light off the city, fades across the roof
    GLfloat bounce[] = { 0, -1, 0, 0 }; // up off the roof

    if (codeVision) glClearColor(0, 0, 0, 1); // black void
    else glClearColor(SKY, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    if (mode == CINEMA) { // shot may zoom the lens
        float eye[3], at[3];
        cinema(eye, at);
        projection();
    }
    glLoadIdentity();
    if (mode == CINEMA) { // scripted shot
        float eye[3], at[3];
        cinema(eye, at);
        gluLookAt(eye[0], eye[1], eye[2], at[0], at[1], at[2],  0, 1, 0);
    } else if (mode != ORBIT) { // heading and pitch
        float y = cyaw*PI/180, p = cpitch*PI/180;
        gluLookAt(cx, cy, cz, cx + cosf(p)*sinf(y), cy + sinf(p), cz - cosf(p)*cosf(y),  0, 1, 0);
    } else // orbit the roof middle
        gluLookAt(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a), 0, 1, 0,  0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, keyDir); // after the camera: fixed in the world
    glLightfv(GL_LIGHT1, GL_POSITION, fill);
    glLightfv(GL_LIGHT2, GL_POSITION, bounce);
    codeSurfaces(); // needs the camera in place
    saveView(); // for the gun's muzzle
    muzzleLight();

    skyline();
    rooftop();
    people();
    pigeons();
    easterEgg();
    helicopter();
    shadows();
    shots(); // see-through, last
    rain();
    codeRain();
    hud();
    glutSwapBuffers();
}

// keep pitch off straight up or down
static void clampPitch(float *p) {
    if (*p > MAXPITCH) *p = MAXPITCH;
    if (*p < -MAXPITCH) *p = -MAXPITCH;
}

// free camera starts at the orbit view, so switching doesn't jump
static void enterFree(void) {
    float a = azim*PI/180, e = elev*PI/180, d = 2*dim;
    cx = d*cosf(e)*sinf(a);
    cy = d*sinf(e);
    cz = d*cosf(e)*cosf(a);
    cyaw = atan2f(-cx, cz)*180/PI; // face the roof middle
    cpitch = atan2f(1 - cy, sqrtf(cx*cx + cz*cz))*180/PI;
}

// every frame: clock on by real time x rate, camera moved by held keys (smooth, not key repeat)
static void idle(void) {
    int ms = glutGet(GLUT_ELAPSED_TIME);
    float dt = (ms - lastMs)/1000.0f; // seconds since last frame
    float turn = TURN*dt;
    float lr = held[ARROW + GLUT_KEY_RIGHT] - held[ARROW + GLUT_KEY_LEFT]; // -1, 0, 1
    float ud = held[ARROW + GLUT_KEY_UP] - held[ARROW + GLUT_KEY_DOWN];
    if (mode == CINEMA) { // shots set the speed
        float eye[3], at[3];
        if (!paused) t += cinema(eye, at)*dt;
    } else if (!paused) t += rate*dt;
    if (t >= LOOP) t -= LOOP; // loop both ways
    if (t < 0) t += LOOP;
    lastMs = ms;
    if (mode != ORBIT) { // arrows look, WASD move (free: forward is where you look), E/C up/down
        float y = cyaw*PI/180, p = cpitch*PI/180, step = (mode == FREE ? FLY_SPEED : WALK_SPEED)*dt;
        float fw = held['w'] - held['s'], side = held['d'] - held['a'], up = held['e'] - held['c'];
        float flat = mode == FREE ? cosf(p) : 1, nx, ny, nz; // walking stays level
        cyaw += lr*turn;
        cpitch += ud*turn;
        clampPitch(&cpitch);
        nx = cx + step*(fw*flat*sinf(y) + side*cosf(y));
        nz = cz + step*(-fw*flat*cosf(y) + side*sinf(y));
        ny = cy + step*(up + (mode == FREE ? fw*sinf(p) : 0));
        if (mode == WALK) { // walking: eye height, inside the parapet
            ny = EYE;
            nx = nx > EDGE ? EDGE : nx < -EDGE ? -EDGE : nx;
            nz = nz > EDGE ? EDGE : nz < -EDGE ? -EDGE : nz;
        }
        // each axis only if clear, so you slide along walls instead of sticking
        if (!solid(nx, cy, cz)) cx = nx;
        if (!solid(cx, ny, cz)) cy = ny;
        if (!solid(cx, cy, nz)) cz = nz;
    } else { // arrows orbit
        static float okA = AZIM0, okE = ELEV0, okD = DIM0; // last clear orbit
        float a, e, d;
        azim += lr*turn;
        elev += ud*turn;
        clampPitch(&elev);
        a = azim*PI/180; e = elev*PI/180; d = 2*dim; // keys, drag and zoom all checked here, undone if inside
        if (solid(d*cosf(e)*sinf(a), d*sinf(e), d*cosf(e)*cosf(a))) { azim = okA; elev = okE; dim = okD; }
        else { okA = azim; okE = elev; okD = dim; }
    }
    glutPostRedisplay();
}

// arrow pressed / released
static void special(int key, int x, int y) { held[ARROW + key] = 1; }
static void specialUp(int key, int x, int y) { held[ARROW + key] = 0; }

// key released
static void keyUp(unsigned char key, int x, int y) { held[tolower(key)] = 0; }

// key pressed
static void keyboard(unsigned char key, int x, int y) {
    key = tolower(key); // W same as w
    held[key] = 1;
    if (key == ' ') paused = !paused;
    if (key == '1') rate = 1;             // normal
    if (key == '2') rate = SLOWMO;        // bullet time
    if (key == '3') rate = FAST;          // fast forward
    if (key == 'b') rate = -fabsf(rate);  // rewind at current speed
    if (key == 'j') { t = DODGE - 0.5f; rate = SLOWMO; paused = 0; } // to the dodge in bullet time
    if (key == '+' || key == '=') dim /= ZOOM;
    if (key == '-' || key == '_') dim *= ZOOM;
    if (key == 'v') codeVision = !codeVision;
    if (key == 'h') showHelp = !showHelp;
    if (key == 'n') raining = !raining;
    if (key == 'm') { // cinematic on/off, from the top
        mode = mode == CINEMA ? ORBIT : CINEMA;
        fov = LENS;
        t = 0;
        paused = 0;
    }
    if (key == 'f') { // orbit, free, walk
        mode = (mode + 1) % CINEMA; // cinematic is left out of the cycle
        fov = LENS;
        if (mode == FREE) enterFree();
        if (mode == WALK) { cx = 0; cz = 9; cy = EYE; cyaw = -5; cpitch = 0; } // side-on to the face-off
    }
    if (key == 'r') { azim = AZIM0; elev = ELEV0; dim = DIM0; t = 0; rate = 1; paused = 0; mode = ORBIT; fov = LENS; }
    if (key == 'q' || key == 27) exit(0); // 27 is Esc
    projection(); // zoom or mode changed
}

// drag start
static void mouse(int button, int state, int x, int y) {
    mouseX = x;
    mouseY = y;
}

// drag: look (free) or orbit
static void motion(int x, int y) {
    float dx = DRAG*(x - mouseX), dy = DRAG*(y - mouseY);
    if (mode != ORBIT) {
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
    glViewport(0, 0, w, h);
    projection(); // fix aspect
}

int main(int argc, char **argv) {
    // overcast green day: key, fill and bounce over low ambient so shapes still read
    GLfloat amb[] = { 0.07f, 0.11f, 0.07f, 1 };
    GLfloat key[] = { 0.95f, 1.08f, 0.86f, 1 }, keySpec[] = { 0.9f, 1.0f, 0.85f, 1 }; // bright enough to glint on glass
    GLfloat fill[] = { 0.2f, 0.32f, 0.26f, 1 }, bounce[] = { 0.1f, 0.13f, 0.09f, 1 };
    int i;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL); // stencil for shadows
    glutInitWindowSize(1100, 750);
    glutCreateWindow("Bullet Time");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0); // key
    glEnable(GL_LIGHT1); // fill
    glEnable(GL_LIGHT2); // bounce
    glEnable(GL_NORMALIZE); // normals stay unit after scaling
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // texture x lighting
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1); // highlights from the real eye
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR); // highlights not dimmed by textures
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key);
    glLightfv(GL_LIGHT0, GL_SPECULAR, keySpec);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.02f); // fill fades
    glEnable(GL_FOG); // sky-coloured haze hides the city edge
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 60);
    glFogf(GL_FOG_END, 300); // tall towers still read
    glFogfv(GL_FOG_COLOR, (GLfloat[]){ SKY, 1 });
    glLightfv(GL_LIGHT2, GL_DIFFUSE, bounce);
    noTint();
    for (i = 0; i < NTEX; i++) tex[i] = loadBMP(texFile[i]);

    glutDisplayFunc(draw);
    glutReshapeFunc(reshape);
    glutSpecialFunc(special);
    glutSpecialUpFunc(specialUp);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyUp);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutIgnoreKeyRepeat(1); // movement from held keys, not repeats
    glutIdleFunc(idle);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
    return 0;
}
