# Bullet Time — a Matrix Rooftop Scene
Daniel Monteiro — CSCI 4229 Final Project

An interactive 3D recreation of the rooftop bullet-dodge scene from The Matrix.
Watch Neo dodge the agent's bullets, control the flow of time, and fly the
camera anywhere around the action. Everything is built in code: no imported
models, no GLU/GLUT objects.

## Build and run

    make
    ./final

The textures (`*.bmp`) must be next to `final`.

## Source files

| File | Contents |
|---|---|
| `final.c` | Scene clock, cameras, lighting, input, `main` |
| `bullet.h` | Shared includes, constants and declarations |
| `shapes.c` | Texture loading, materials, surfaces of revolution, boxes, bars |
| `rooftop.c` | Roof floor, parapet and railings, layout of the roof |
| `accessories.c` | AC units, turbine vents, mushroom vents, antennas |
| `water-tower.c` | Water towers on braced stilts |
| `neo.c` | The jointed figure and its keyframed dodge |

## Controls

| Key           | Action                          |
|---------------|---------------------------------|
| Space         | Pause / play the scene clock    |
| `1` `2` `3`   | Normal speed / bullet time / fast forward |
| `b`           | Rewind at the current speed     |
| `j`           | Jump to the dodge, in bullet time |
| `f`           | Toggle orbit / free camera      |
| Arrow keys    | Orbit the view (free: look)     |
| Mouse drag    | Orbit the view (free: look)     |
| `+` / `-`     | Zoom in / out (orbit)           |
| `w` `a` `s` `d` | Free camera: walk and strafe  |
| `e` / `c`     | Free camera: rise / sink        |
| `r`           | Reset                           |
| `q` or Esc    | Quit                            |

## Current state (review milestone)

Done: the jointed figure (hips, knees, ankles, shoulders, elbows, neck) with
planted feet, doing a keyframed dodge blended smoothly over the scene clock;
time control (pause, bullet time, fast forward, rewind, jump to the dodge);
the textured, lit rooftop (water towers on braced stilts, AC units with
spinning fans, vents, parapet with railings, antennas), orbit and free cameras, and the scene clock with pause/play.

## Remaining work

- City skyline around the roof
- The long coat
- The agent figure and pistol
- Bullets with see-through ripple trails, casings and muzzle flash
- First-person walk camera
- "Code vision" mode (scrolling green code on every surface) and falling code columns
- Shadows and lighting polish
- Stretch: rain on the rooftop
