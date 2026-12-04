// shared by every source file: includes, scene constants, and the functions each file provides
#pragma once
#include <GL/glut.h>
#include <GL/glext.h> // GL 1.2+ constants: Windows gl.h stops at GL 1.1
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#define PI 3.14159265f

// roof is 30x30 m, floor at y = 0, parapet 1 m tall and 0.3 m thick
#define ROOF 15.0f
#define WALL 0.3f
#define PARA 1.0f

enum { ROOFTEX, CONCRETE, BRICK, METAL, LOUVER, WOOD, CODE, NTEX };
extern GLuint tex[NTEX]; // final.c
extern float t;          // scene clock, final.c
extern int codeVision;   // 1: every surface shows falling code, shapes.c
extern int shadowing;    // 1 while drawing the flattened shadow copies, final.c
#define DODGE 7.0f       // scene time the shot is fired: the helicopter and agents open the scene before it
#define LOOP 16.0f       // the scene repeats after this many seconds
#define NSHOTS 4         // shots fired at the hero
extern const float shotT[NSHOTS]; // scene time of each shot, bullets.c

// shapes.c
GLuint loadBMP(const char *file);
void use(int t);
void plain(int on);
void colour(float r, float g, float b);
void noTint(void);
void shine(float s, float e);
void revolve(const float *p, int np, int slices, float su, float tv);
void torus(float R, float r, float arc, int slices, int sides, float su, float tv);
void cylinder(float r, float h, int slices);
void ball(float r);
void blob(float x, float y, float z, float rx, float ry, float rz);
void bar(float x0, float y0, float z0, float x1, float y1, float z1, float r);
void walls(float x0, float y0, float z0, float x1, float y1, float z1, float s);
void box(float x0, float y0, float z0, float x1, float y1, float z1, float s);

// accessories.c
void acUnit(float x, float z, float rot);
void turbine(float x, float z, float rate);
void vent(float x, float z);
void antenna(float x, float z, float h);
void gooseneck(float x, float z, float rot);

// water-tower.c
void waterTower(float x, float z, float r, float h, float legs);

// skyline.c
void skyline(void);
int solid(float x, float y, float z);

// rain.c
extern int raining;
void rain(void);

// code.c
void codeSurfaces(void);
void codeRain(void);

// rooftop.c
void rooftop(void);
void roofProps(void);

// neo.c
enum { HERO, SHOOTER, AGENT, TRINITY, CHASER };
void figure(float x, float z, float yaw, int who);
void runner(int kind, float phase);

// bullets.c
void saveView(void);
void markMuzzle(float x, float y, float z);
void muzzleLight(void);
void shots(void);
int bulletAt(int i, float *p);

// helicopter.c: takes off from a helipad on the lower tower next door to the east, circles our building, lands
#define PAD_X 38.0f  // middle of the helipad tower (one block east)
#define PAD_Y -6.0f  // its roof, below ours
void heliAt(float *p);
void helicopter(void);

// egg.c: an easter egg on the glass tower one block south-west of ours
#define EGG_X    -38.0f // middle of the tower
#define EGG_Z    -38.0f
#define EGG_HALF 12.0f  // half its width
#define EGG_TOP  18.0f  // its roof, above ours
void easterEgg(void);

// pigeons.c: a flock on the roof that takes off at the first shot
void pigeons(void);
