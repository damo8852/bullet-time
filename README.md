# Bullet Time — a Matrix Rooftop Scene
Daniel Monteiro — CSCI 4229 Final Project

An interactive 3D recreation of the rooftop bullet-dodge scene from The Matrix.
Watch Neo dodge the agent's bullets, control the flow of time, and fly the
camera anywhere around the action. Everything is built in code: no imported
models, no GLU/GLUT objects.

## Build and run

    make
    ./final

The textures (`*.bmp`) must be next to `final`. `code.bmp` is a sheet of made-up glyphs
(random strokes, not a font) used by code vision.

## Source files

| File | Contents |
|---|---|
| `final.c` | Scene clock, cameras, lighting, input, `main` |
| `bullet.h` | Shared includes, constants and declarations |
| `shapes.c` | Texture loading, materials, surfaces of revolution, tori (rings and pipe bends), boxes, bars |
| `skyline.c` | City blocks of tall glass towers (sphere-mapped reflections of a generated sky) and masonry towers with windows, the street below |
| `rain.c` | Rain streaks and splash rings, run off the scene clock |
| `code.c` | Code vision: falling code projected on every surface, and glowing columns of code |
| `rooftop.c` | Roof floor, parapet and railings, layout of the roof |
| `accessories.c` | AC units, turbine vents, mushroom vents, gooseneck vents, antennas |
| `water-tower.c` | Water towers on braced stilts |
| `neo.c` | The jointed figures (fingers, face, boots): the hero in a long coat with collar, lapels and belt, doing the keyframed dodge; the shooter; and the suited agents aiming up at the helicopter |
| `bullets.c` | Bullets with see-through ripple trails, muzzle flash and light, spent casings |
| `helicopter.c` | The helicopter: lifts off its helipad next door, circles the building banking into the turn, lands again each loop |
| `egg.c` | Easter egg: a rooftop chase on the glass tower to the south-west |
| `pigeons.c` | A flock of pigeons pecking on the roof and parapet, scattering into the air at the first shot |

## Controls

| Key           | Action                          |
|---------------|---------------------------------|
| Space         | Pause / play the scene clock    |
| `1` `2` `3`   | Normal speed / bullet time / fast forward |
| `b`           | Rewind at the current speed     |
| `j`           | Jump to the dodge, in bullet time |
| `v`           | Code vision on / off            |
| `n`           | Rain on / off                   |
| `h`           | Show / hide the controls panel (top right) |
| `m`           | Cinematic mode on / off: scripted camera shots with their own speeds |
| `f`           | Next camera: orbit, free (flies where you look), walk |
| Arrow keys    | Orbit the view (free/walk: look) |
| Mouse drag    | Orbit the view (free: look)     |
| `+` / `-`     | Zoom in / out (orbit)           |
| `w` `a` `s` `d` | Free/walk camera: move and strafe |
| `e` / `c`     | Free camera: rise / sink        |
| `r`           | Reset                           |
| `q` or Esc    | Quit                            |

## Current state (review milestone)

Done: two figures facing off across the roof. The hero (long coat that parts over
the knees and swings out in the dodge) and the shooter, who raises a pistol and fires
four shots with recoil, muzzle flash lighting the scene, brass casings tumbling to the
roof, and bullets leaving rippling see-through trails. The hero is a jointed figure (hips, knees, ankles, shoulders, elbows, neck) with
planted feet, doing a keyframed dodge blended smoothly over the scene clock;
time control (pause, bullet time, fast forward, rewind, jump to the dodge);
the textured, lit rooftop (water towers on braced stilts, AC units with
spinning fans, vents, parapet with railings, antennas), a city of towers around the roof fading into haze; shadows of the figures and everything on the roof, cast by the key light onto the roof
(projected flat, kept on the roof and from darkening twice with the stencil buffer);
a controls panel in the top right corner; orbit, free and first-person walk
cameras (walking keeps you on the roof at eye height, inside the parapet). A helicopter lifts off a helipad next door and circles the building, with three agents on the roof firing up at it. Cinematic mode runs an original scripted
sequence in widescreen: swing round the helicopter lifting off, up past an agent's gun at it, crane down out of the city, over the shooter's shoulder, a dolly
zoom on the hero's face, the clock slamming to a crawl as the gun fires while the camera
makes a full circle of the dodge (green tint, a jolt on each shot), riding alongside a
bullet, a low shot by the casings, and a pull-away.

## Remaining work

- Stretch goal done: rain on the rooftop (`n`)
