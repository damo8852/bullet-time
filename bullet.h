// shared includes, scene constants and declarations
#pragma once
#include <GL/glut.h>
#include <GL/glext.h> // GL 1.2+ names (Windows gl.h stops at 1.1)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#define PI 3.14159265f

// roof 30x30 m, floor at y = 0, parapet 1 m tall, 0.3 m thick
#define ROOF 15.0f
#define WALL 0.3f
#define PARA 1.0f
#define STREET 40.0f            // roof height above the street
#define SKY 0.56f, 0.67f, 0.56f // overcast green: sky, fog

// face-off along x, 10 m apart
#define HERO_X 4.0f
#define SHOOTER_X -6.0f

enum { ROOFTEX, CONCRETE, BRICK, METAL, LOUVER, WOOD, CODE, NTEX };
extern GLuint tex[NTEX]; // final.c
extern float t;          // scene clock, final.c
extern int codeVision;   // code on every surface, shapes.c
extern int shadowing;    // drawing shadow copies, final.c
#define DODGE 7.0f       // shot fired (helicopter and agents open the scene first)
#define LOOP 16.0f       // scene repeats
#define NSHOTS 4         // shots at the hero
extern const float shotT[NSHOTS]; // shot times, bullets.c

// shapes.c
float ease(float u);
float wrap(float a, float b);
float rnd(unsigned *seed);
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

// helicopter.c, helipad on the low tower one block east
#define PAD_X 38.0f  // pad tower middle
#define PAD_Y -6.0f  // pad roof, below ours
void heliAt(float *p);
void helicopter(void);

// egg.c, chase on the glass tower one block south-west
#define EGG_X    -38.0f // tower middle
#define EGG_Z    -38.0f
#define EGG_HALF 12.0f  // half width
#define EGG_TOP  18.0f  // its roof, above ours
void easterEgg(void);

// pigeons.c
void pigeons(void);
