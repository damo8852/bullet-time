# Bullet Time — a Matrix Rooftop Scene
Daniel Monteiro — CSCI 4113 Final Project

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
| `neo.c` | The figure (and, later, its keyframed animation) |

## Controls

| Key           | Action                          |
|---------------|---------------------------------|
| Space         | Pause / play the scene clock    |
| `f`           | Toggle orbit / free camera      |
| Arrow keys    | Orbit the view (free: look)     |
| Mouse drag    | Orbit the view (free: look)     |
| `+` / `-`     | Zoom in / out (orbit)           |
| `w` `a` `s` `d` | Free camera: walk and strafe  |
| `e` / `c`     | Free camera: rise / sink        |
| `r`           | Reset                           |
| `q` or Esc    | Quit                            |

## Current state (review milestone)

Done: the textured, lit rooftop (water towers on braced stilts, AC units with
spinning fans, vents, parapet with railings, antennas), a first version of the
standing figure, orbit and free cameras, and the scene clock with pause/play.

## Remaining work

- City skyline around the roof
- Jointed figures: linked joints, planted feet, the long coat
- The agent figure and pistol
- Keyframed dodge: key poses blended smoothly over the scene clock
- Bullets with see-through ripple trails, casings and muzzle flash
- Full time control: slow-mo (bullet time), fast forward and rewind
- First-person walk camera, and a key that jumps straight to the dodge
- "Code vision" mode (scrolling green code on every surface) and falling code columns
- Shadows and lighting polish
- Stretch: rain on the rooftop
