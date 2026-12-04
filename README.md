# Bullet Time — a Matrix Rooftop Scene
Daniel Monteiro — CSCI 4229 Final Project

The rooftop bullet-dodge from The Matrix, in 3D. An agent fires four shots at Neo and he
bends back out of the way. You run the clock: pause, bullet time, fast forward, rewind.
Fly the camera anywhere, or sit back and watch the cinematic cut.

All of it is modelled in code with OpenGL 1.1: no imported models, no GLU/GLUT objects.

Also doing this project was super cool and fun. I enjoyed the fact that I could direct and create my own custom scene from scratch.

## Build and run

    make
    ./final

Builds on Linux (`-lglut -lGLU -lGL`) and on Windows with MSYS2 and freeglut. Keep the
`*.bmp` textures next to `final`. `code.bmp` is made-up glyphs (random strokes, not a font).

## What's in the scene

- **The face-off:** Neo in a long coat doing a keyframed dodge. The agent fires four shots with recoil, a muzzle flash that lights the roof, brass casings tumbling down, and bullets leaving see-through ripple trails.
- **The roof:** water towers on braced stilts, AC units with spinning fans, turbines, vents, blinking antennas, a parapet with railings.
- **Shadows:** everything on the roof casts one onto it.
- **The city:** masonry and glass towers reflecting the sky, fading into haze.
- **The helicopter:** lifts off the helipad next door, circles the building banking into the turn, lands as the scene loops. Three agents on the roof fire up at it.
- **Pigeons:** peck around the roof, scatter at the first shot.
- **Easter egg:** a rooftop chase on the glass tower in the back.
- **Rain** (`n`) and **code vision** (`v`): "code" projected on every surface, plus falling columns of it.
- **Cameras:** orbit, free-fly and walk. Walking keeps you on the roof at eye height. No camera goes through a building.
- **Cinematic mode** (`m`), widescreen:
  - swing round the helicopter as it lifts off
  - up past an agent's rifle
  - crane down out of the city
  - over the shooter's shoulder
  - dolly zoom on Neo
  - full circle of the dodge in bullet time
  - ride alongside a bullet
  - low shot by the casings, then pull away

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
| `m`           | Cinematic mode on / off         |
| `f`           | Next camera: orbit, free, walk  |
| Arrow keys    | Orbit the view (free/walk: look) |
| Mouse drag    | Orbit the view (free: look)     |
| `+` / `-`     | Zoom in / out (orbit)           |
| `w` `a` `s` `d` | Free/walk camera: move and strafe |
| `e` / `c`     | Free camera: rise / sink        |
| `r`           | Reset                           |
| `q` or Esc    | Quit                            |

## Key design decisions

**One scene clock.** Everything that moves is worked out from the time `t`, not stepped
frame to frame. So pause, bullet time and rewind just change how fast `t` moves, and nothing
drifts out of sync. Same reason motion uses formulas instead of simulation: casings fall by
the projectile formula and rain by `t` mod its fall time, so both run backwards with nothing
stored. Random values come from a fixed seed (`rnd`), so the city and the rain come out the
same every frame and every run.

**Keyframed dodge.** The figures are jointed (hips, knees, ankles, shoulders, elbows, fingers,
neck). The dodge is a few key poses blended with smoothstep, which is far fewer numbers to tune
than animating every joint. The agents' arms use two-bone IK (law of cosines) so both hands stay
on the rifle at any aim.

**Projected shadows.** GL 1.1 has no shadow maps, so everything on the roof gets drawn again,
flattened onto the floor along the key light in see-through black. The stencil buffer keeps the
shadows on the roof and stops overlaps darkening twice.

**Sphere-mapped glass.** The glass towers use `GL_SPHERE_MAP` on a sky texture made in code, so
reflections slide as the camera moves. Real reflections need render-to-texture, which 1.1
doesn't have.

**Code vision by texgen.** The glyph sheet is projected with eye-linear texgen set right after
the camera, so the code stays fixed in the world instead of swimming, and no model needs its
own texture coords for it.

## Source files

| File | Contents |
|---|---|
| `final.c` | Scene clock, cameras, cinematic shots, lighting, shadows, HUD, input, `main` |
| `bullet.h` | Shared includes, scene constants and declarations |
| `shapes.c` | Shared helpers (`ease`, `wrap`, `rnd`), BMP loading, materials, surfaces of revolution, tori, boxes, bars |
| `skyline.c` | City blocks, glass and masonry towers, sky map, helipad, street, camera collision boxes |
| `rooftop.c` | Roof floor, parapet and railings, prop layout |
| `accessories.c` | AC units, turbines, mushroom and gooseneck vents, antennas |
| `water-tower.c` | Water towers on braced stilts |
| `neo.c` | Jointed figures: Neo, shooter, agents, rooftop runners, poses and IK |
| `bullets.c` | Bullets and ripple trails, muzzle flash and light, casings |
| `helicopter.c` | Helicopter flight path and model |
| `pigeons.c` | Pigeon flock |
| `egg.c` | Easter egg chase |
| `rain.c` | Rain streaks and splash rings |
| `code.c` | Code vision: projected glyphs and falling columns |
