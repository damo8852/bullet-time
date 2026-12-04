# Bullet Time — a Matrix Rooftop Scene
Daniel Monteiro — CSCI 4229 Final Project

An interactive 3D take on the rooftop bullet-dodge from The Matrix. A gunman fires four
shots at the hero, who bends back out of the way. You control time: pause, slow to
bullet time, fast forward or rewind. You can fly the camera anywhere, or watch a
scripted cinematic cut.

Everything is modelled in code with OpenGL 1.1. There are no imported models and no
GLU/GLUT objects.

## Build and run

    make
    ./final

Builds on Linux (`-lglut -lGLU -lGL`) and on Windows with MSYS2 and freeglut. The
`*.bmp` textures must be next to `final`. `code.bmp` is a sheet of made-up glyphs:
random strokes, not a font.

## What's in the scene

- **The face-off:** the hero in a long coat does a keyframed dodge. The shooter fires
  four shots with recoil, a muzzle flash that lights the roof, brass casings tumbling
  down, and bullets leaving see-through ripple trails.
- **The roof:** water towers on braced stilts, AC units with spinning fans, turbine,
  mushroom and gooseneck vents, blinking antennas, and a parapet with railings.
- **Shadows:** everything on the roof casts a shadow onto it.
- **The city:** masonry and glass towers that reflect the sky and fade into haze.
- **The helicopter:** lifts off a helipad next door, circles the building banking into
  the turn, and lands as the scene loops. Three agents on the roof fire up at it.
- **Pigeons:** they peck around the roof and scatter at the first shot.
- **Easter egg:** a rooftop chase on the glass tower to the south-west.
- **Rain** (`n`) and **code vision** (`v`): glyphs projected on every surface, plus
  falling columns of code.
- **Cameras:** orbit, free-fly and first-person walk. Walking keeps you on the roof at
  eye height. No camera can pass through a building.
- **Cinematic mode** (`m`), in widescreen:
  - a swing round the helicopter as it lifts off
  - up past an agent's rifle
  - a crane down out of the city
  - over the shooter's shoulder
  - a dolly zoom on the hero
  - a full circle of the dodge in bullet time
  - riding alongside a bullet
  - a low shot by the casings, then a pull-away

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

**Everything runs off one scene clock.** Every moving thing works out its state from
the time `t` each frame instead of stepping it forward. That includes the dodge, the
bullets, the casings' fall, the rain, the pigeons and the helicopter. Pause, bullet time,
fast forward and rewind then only change how fast `t` moves, and nothing can drift or
get out of sync. The scene loops every 16 s. The helicopter lands as the loop ends, so
the restart has no jump.

**Closed-form motion instead of simulation.** Casings fall with the projectile formula,
and their landing time is solved directly. Rain drops are placed by `t` modulo their fall
time. This is what makes rewind work: a simulation would need its history stored to run
backwards.

**Seeded randomness, no stored state.** The city, rain, code columns and pigeon timings
all come from a small seeded random generator (`rnd` in `shapes.c`). Re-seeding gives the
same values every frame and every run. So the city is the same each time, and the
drops don't need to be kept in an array.

**Keyframed poses for the dodge.** The figures are jointed: hips, knees, ankles,
shoulders, elbows, fingers and neck. The dodge is a short list of keyframe poses, blended
with smoothstep. Tuning a handful of poses is easier than animating each joint on its own
curve. The agents' arms use two-bone IK (law of cosines), so both hands stay on the rifle
at any aim.

**Bullets leave the real gun.** The pistol reports its muzzle position while it is drawn.
The camera is undone from the modelview matrix to get world coordinates. That way bullets,
flash and light start exactly at the barrel, whatever pose the arm is in.

**Projected shadows with the stencil buffer.** OpenGL 1.1 has no shadow maps. So everything
on the roof is drawn a second time, flattened onto the floor along the key light, in
see-through black. The stencil buffer keeps the shadows on the roof floor and stops
overlapping shadows from darkening twice.

**Sphere-mapped glass.** The glass towers use `GL_SPHERE_MAP` on a sky texture generated in
code, so reflections slide as the camera moves. Real reflections would need
render-to-texture, which 1.1 doesn't have. Each pane is a little lighter or darker, so the
facade reads as rooms and blinds, not one big mirror.

**Code vision by texture generation.** Code vision projects the glyph sheet with eye-linear
texgen, set right after the camera. The pattern stays fixed in the world instead of
swimming, and no model needed extra texture coordinates. One switch in `use()` and
`colour()` turns the whole scene into code.

**See-through parts drawn last.** Bullet trails, the muzzle flash and the code columns are
drawn after everything solid, with depth writes off, so they don't hide each other. The
flash is blended additively, like light.

**Display list for the city.** The city never moves and is made of many small panes, so it is
recorded once in a display list. There are two lists, one normal and one for code vision.

**Simple boxes for camera collision.** Every building and big prop is also recorded as an
axis-aligned box. The cameras are kept 30 cm outside the boxes. This is simple, fast, and
good enough for a city of boxes.

**Lighting per vertex.** The fixed pipeline lights per vertex, so large flat surfaces like the
roof are split into tiles. Otherwise they would light flat. There are three lights (key,
fill and bounce), plus a point light at the muzzle during each shot.

## Source files

| File | Contents |
|---|---|
| `final.c` | Scene clock, cameras, cinematic shots, lighting, shadows, HUD, input, `main` |
| `bullet.h` | Shared includes, scene constants and declarations |
| `shapes.c` | Shared helpers (`ease`, `wrap`, `rnd`), BMP loading, materials, surfaces of revolution, tori, boxes, bars |
| `skyline.c` | City blocks, glass and masonry towers, the sky map, helipad, street, camera collision boxes |
| `rooftop.c` | Roof floor, parapet and railings, prop layout |
| `accessories.c` | AC units, turbine, mushroom and gooseneck vents, antennas |
| `water-tower.c` | Water towers on braced stilts |
| `neo.c` | Jointed figures: hero, shooter, agents and rooftop runners, with poses and IK |
| `bullets.c` | Bullets and ripple trails, muzzle flash and light, casings |
| `helicopter.c` | Helicopter flight path and model |
| `pigeons.c` | The pigeon flock |
| `egg.c` | Easter egg chase |
| `rain.c` | Rain streaks and splash rings |
| `code.c` | Code vision: projected glyphs and falling columns |
