# Breakwater development guide

[Back to the rendering overview](README.md)

This prototype uses Unreal Engine 5.9 with the iOS target. The Unity proposal in
the original plan predates the engine decision. The Mac and iPhone SceneKit
preview still targets the original Harbor. [Fisherman’s Wharf](WHARF.md) is the default Unreal district.
The full vehicle meshes, animated water, asphalt and glass are in the Unreal build.
The standalone SceneKit preview uses simple geometry for input and camera tests.

## Play in Unreal

Connect the Samsung SSD. In Epic Games Launcher, open **Develop → Projects**
and double-click **Breakwater**. Click **Play** in the editor. The empty
Entry level is intentional. The district and player spawn when play begins.
Use **W/S** for throttle and brake or reverse, **A/D** to steer, **R** to
restart, **B** for a repeatable hands-free drive, **Space** for the handbrake, and **C** while stopped for a pedestrian camera.
Drag with the left mouse button or use the arrow keys to orbit the car.
At speed, steer into a corner and press **S** to start a drift.

On a fresh copy, install Unreal 5.9 with Templates and Feature Packs and the
iOS platform. Run `./Scripts/setup-art.sh` before first launch and allow Unreal
to rebuild the project module. Setup creates the local `Config/DefaultEngine.ini`
from `Config/DefaultEngine.ini.example` if missing. Keep signing details in
the ignored local file and put shared rendering updates in the example.
Setup copies Epic's developer template sports car
and concrete textures from your own engine installation. It leaves existing
assets intact. The editor generates the material graphs on first launch. The walking meshes,
surface maps and sky bake are included in this working project.

## Drive on iPhone

Use landscape orientation. Start each thumb in a lower corner. Drag left or
right with the left thumb to steer. Slide the right thumb up to accelerate or
down to brake. Hold down after the stop to reverse. Each stick follows its own finger until release.

* **Drift** at about 20 mph or faster by steering into the corner, then
  pulling the right thumb firmly down. The pedal label changes to **Brake to
  Drift** when ready. Straighten up or ease off the brake to recover. A light
  brake holds grip. Sustained braking returns to normal after the initial slide.
* **Look around** by dragging the open scene above or between the controls.
  Stop dragging to hold that angle when parked. While moving, the camera eases
  back behind the car. A third finger can pan while both sticks are held.

The center readout shows mph, gear and an RPM bar. **Replay** runs a scripted
lap. **Street** while stopped follows a pedestrian. **Next** cycles through six
people. **Drive** returns to the car from this spectator camera.

## Racing

Stop the car in free drive and tap **Race** or press **F** on Mac. You start
fourth in the coupe against three computer drivers. Hold the accelerator
during the countdown to launch on green. Follow the orange arrows around
the waterfront for two laps. Your dot is orange. Each rival's dot matches
its paint. The HUD shows position, lap, elapsed time and braking cues.

The blue GT with white stripes hugs the inside. The red fastback launches
hardest and has the highest top speed. The lime track car with the rear
wing brakes later and carries the most speed through the turns.

Tap **Retry** (**R**) for a fresh grid or **Drive** (**B**) to reset to free
drive. Both choices are available during the race and on the results screen.
With an external display, the buttons stay on the phone and the race HUD
stays on the TV.

## Get out and explore

Stop with space beside the car. Tap **Exit Car** or press **E**. The
driver steps into third-person play, with the car parked and traffic still
running. If both sides are blocked, move the car to a clear area.

| On foot | iPhone in landscape | Mac |
| --- | --- | --- |
| Move or strafe | Drag the left stick | WASD |
| Run | Push the stick to its rim | Hold Shift |
| Look around | Drag the open scene | Mouse or arrows |
| Toggle first person at the Wharf | Tap Eyes or Follow | C |
| Greet someone | Tap Talk | Q |
| Take or reclaim a car | Tap Steal or Enter beside either door | E |

The two right-thumb buttons stay in the same places. A highlighted ring
shows when a person or vehicle is in range. A look drag can cross a button
without triggering it. Each new press performs one action. Release the stick
and drag the view to orbit without turning the character.

**On the Wharf**, tap **Eyes** or press **C** on foot for a first-person
view. The same movement and look gestures apply. Tap **Follow** or press
**C** to return. The stop-and-portrait camera remains available from the
car. Use `-WharfEyes` to start with first person selected for walking.

Look for the unattended sedan on the south side of
Beach east of Taylor. The other curbside vehicles outside the fleet are
fixed props. Both streetcars hold at their stops in free drive.

**In the original Harbor**, try the blue sedan first. Exit the orange coupe at the start and move
diagonally left across the street. The compass points toward a nearby car
you can take, or back to the last car you drove. Get beside a door. A car
must be parked, stopped or moving below 1.25 m/s and out of crash recovery.
A driver who stops for you waits while you approach the door. Taking an
occupied car puts its driver on the pavement or road beside you. They react
and head toward the curb. Entry and exit use a camera cut. Doors do not open.

The two traffic models have different acceleration from the coupe. Paint,
wheel angle and damage stay with each car. Walk back to a car you left and
use **Enter** to reclaim it. The fleet has one coupe, one unattended sedan and
fifteen occupied cars, including two taxis. There are no respawns. Taking them all leaves no moving
traffic until Reset or a restart. Replay uses the original scripted routes.

**Meet a local.** Face someone within about three metres and use Talk.
Walkers pause, turn and nod. Shoppers keep their place and acknowledge
you. Replies appear as short captions. Someone who was just startled may
ask for space. Dialogue is scripted and unvoiced.

Wharf entrances are exterior displays only. In the original Harbor the sidewalks, central pier, marked passage and freight yard are walkable.
Collision boundaries approximate visible geometry. Look for the LOBBY sign at Azure to enter on foot.

## Play on a TV

Use a fresh Unreal iOS build. On the iPhone, open Control Center and choose
**Screen Mirroring**, then select a compatible AirPlay receiver. With a separate
external display scene, the TV shows the game while the phone becomes a touch
controller. Drive, exit and walk with the same gestures. Stop mirroring to
return the game to the phone. If the controller stays onscreen, tap
**Play Here** to resume locally without restarting. A fresh external display
connection enables TV play again. A route that only mirrors can show the phone UI.

The game asks for the largest square-pixel landscape mode iOS offers,
checks again after the connection settles and responds to mode changes.
**Game** shows the Metal drawable, **iOS Mode** the active display mode and
**Max** the largest eligible mode iOS reports. If Max stays at 1920 × 1080,
the app cannot select 3840 × 2160 on that connection. A 4K display may
offer different modes over a wired USB-C connection. The readings cannot
measure the compressed stream or the TV’s final output. Actual receiver
resolution, compression and latency vary. See [TV verification](Tests/AppleTV.md) for the package and
hardware checks. Only the Unreal game contains these features.

## Explore the original Harbor waterfront

Use **Drive** for collisions. **Replay** follows a fixed path with contacts
disabled. **Reset** repairs the vehicles and returns people and props to
their starting positions.

* Steer toward the cones along the right shoulder to see them bounce, topple
  and knock one another aside. Poles, trees, buildings and railings stay fixed.
* Stop ahead of traffic. Drivers estimate stopping distance, yield to people at
  the crossing and pass parked cars when there is space. After a hard impact,
  watch for hazard lights, sliding and a gradual return to the lane.
* Compare a glancing hit with a square one. Contact position affects yaw and
  damage on both vehicles. Four damage regions each store nine deformation
  samples, so a panel can retain several dents until reset.
* Approach the crossing near the cinema and watch where people look and step.
  A close pass can trigger a sidestep. Physical contact transfers momentum.
  A low-speed nudge and a faster impact trigger different responses. A walker
  who falls can slide, sit up and walk around the stopped car. Nearby customers
  turn toward the disturbance but stay at their counters.

To reach the repair yard, follow the road through the two left bends at the east
end. On the back straight, slow down and turn right through either opening in
the railing. Look for the industrial sheds and crane. The gravel surface has
lower tire grip and more rolling resistance. The shoulder and promenade can
also be driven on. Each wheel samples the surface underneath it. Try braking
with two wheels on paving or sliding through the loose gravel. The tires leave
skids, throw grit and carry dust back onto the asphalt. The distant bridge and skyline are scenery outside the loop.

For the next device run, quit the editor, connect the trusted phone by USB,
run `./Scripts/prepare-iphone.sh`, and open Breakwater in Epic. This project
shortcut selects a single USB phone. It starts the Unreal iOS development
build and attempts installation and launch using the existing Xcode team.
Another Mac needs its own signing team and a unique bundle ID.

## Retina resolution

The Unreal build requests native display scale and 100% scene resolution on
iPhone 16, 17 and 18 Pro and Pro Max. Other phones keep Unreal's defaults.
In UE 5.9 the value 0 for `r.MobileContentScaleFactor` selects the display's
native scale. Going from 2× to 3× increases the pixel count by 125%.
The iOS renderer requests temporal anti-aliasing, ambient occlusion and
screen-space reflections. In a development build, tap
**Replay** to see the viewport size, game tick rate and 95th-percentile
frame time. Tap **Quality 30** during Replay on the phone to switch to
**Fast 60**. Tap again to restore native quality. **Drive** retains the choice
for this session. AirPlay uses the previously selected mode. Quality starts at
100% scene scale with three shadow cascades and can drop to 80%. Fast starts at 80% with two
cascades, disables the screen-space effects and adjusts by five points between
65% and 90%. Both modes use two slow or three fast five-second intervals,
checking GPU time when available. Serious thermal pressure sheds five points
per sample. Critical pressure goes straight to the mode minimum. Recovery
requires nominal thermal pressure or unsupported thermal readings. The HUD stays
at display scale. The HUD rasterizes the bold font at the final pixel size.
Its buttons and thumb pads use rounded contours with a one-pixel fade
along each edge. The tap zones extend above and below the visible buttons
and leave open space for camera drags. Start a performance comparison with `-Performance` or
leave that switch off to start in Quality. These rates are targets. The
viewport alone cannot confirm the internal render target.

With the editor closed, create only `Saved/BuildIOSOnce` and open Breakwater
through Epic for a fresh signed build without installing it. The older
`Saved/PackageIOSOnce` reuses cooked content. Run
`python3 Tests/RetinaTests.py --staged` after packaging to check profile
selection and staging. Use `--log DEVICE_LOG --panel WIDTHxHEIGHT` with the
phone's native dimensions to verify the full-screen viewport. Check the
`Breakwater view` line for AA and screen percentage limits. A Metal frame
capture can confirm the scene color dimensions. For timing, compare the same
Replay lap with the original `-mcsf=2` launch setting and native scale.

## Character and environment assets

The ten textured adult characters come from [Mint’s CC0 collection](https://mint.gg/free-3d-models/collection/realistic-humans).
They were fitted to a twelve-joint walking rig. Street follows six walkers.
Those six and the active crossing pedestrian also have localized facial motion.
The eyelids close on a different schedule for each person. Nearby incidents
affect the brows and mouth corners. The other people keep fixed expressions.
Five meshes have hands joined to clothing or to each other, so they keep those
poses. Clothing tints vary across the crowd and stay fixed for each person.
Falls use joint animation and clearance checks around the body. The player’s hand curls as a group. There are no individual finger bones or full-body ragdolls.
The resident materials use the original color, packed surface and normal
textures. The rig computes tangent frames once per mesh and rotates them
with the hands, body and head. The driver uses a 2048 normal map limit. The other characters use 1024.
To regenerate from the six original GLBs, run `python3 Scripts/fit-crowd.py`
and `python3 Scripts/extract-crowd.py`. Both use Downloads by default.
The sky mixes the [Rosendal Park sunset panorama](https://polyhaven.com/a/rosendal_park_sunset_puresky)
with the cloud bake from `Scripts/Sunset.cpp`. Compile the generator with C++17
and run it with `Build/T_Sunset.tga` as its sole argument. The [ambientCG](https://ambientcg.com)
CC0 material sets are Road015C, PavingStones149, Bricks094, Plaster001,
Bark015, Planks001 and [Gravel022](https://ambientcg.com/view?id=Gravel022). Each uses its own color, DirectX normal and roughness maps. The wheel, architecture and street
props are constructed in the game. The car and concrete come from Epic’s
installed template pack.

## Run from the project folder

| Command | What it does |
| --- | --- |
| `./Scripts/test.sh` | Checks the circuit, controls, gearbox, drift recovery, walker foot placement, scenery and timing. On Mac it also checks the camera over 72,000 frames. |
| `./Scripts/preview.sh` | Builds and opens the Mac preview without Unreal. |
| `./Scripts/unreal.sh check` | Locates the editor, build tools, Metal compiler, iOS engine binaries and iOS SDK. |
| `./Scripts/unreal.sh build` | Builds the Mac editor module and creates the material graphs. |
| `./Scripts/unreal.sh` | Builds and runs the Unreal game on Mac. |
| `./Scripts/unreal.sh benchmark 65` | Runs the automatic replay for 65 seconds. Use at least 80 seconds for a full Wharf lap. Omit the duration for 20 minutes. |
| `./Scripts/unreal.sh harbor` | Starts Unreal with `-OriginalHarbor`. |
| `./Scripts/unreal.sh ios` | Packages the Unreal game for iPhone using the configured signing identity and provisioning profile. |

The launcher script looks for `/Volumes/SamsungT7Blue/anish/UE_5.9` first and uses
`/Volumes/SamsungT7Blue/anish/BreakwaterCache` for the local Unreal data cache
when running this editor. Keep the SSD mounted while Unreal is running.
Set `UE_ROOT` to override the installation path on another Mac.
Project binaries, logs and build intermediates stay in the project folder.

The separate lightweight iPhone preview project is
`Preview/BreakwaterPreview.xcodeproj`. Choose a signing team and connected
iPhone in Xcode for a device run.

## Handling and animation notes

The car model resolves front and rear slip separately. The six forward ratios
multiply torque at the wheels and automatic shifts briefly cut torque.
Longitudinal load transfer affects the grip available at each axle. At parking
speeds and in reverse, the model uses rolling geometry. Handbrake input reduces
rear grip. On release, yaw assistance helps catch the slide. These parameters
are original arcade handling choices for this short course. Tire forces
are combined by axle. Four suspension samples drive chassis pitch, roll and
wheel travel, with a simpler ground plane for other cars. The model keeps
the tires grounded and does not simulate jumps or rollovers. The contact
shadows follow the terrain independently of the car body.

Each pedestrian uses a speed-matched stride and a two-link knee solution.
During stance, the foot goal stays fixed on the pavement while the body passes.
The head counter-rotates against the chest and occasionally glances sideways.
Harbor uses the original six textured body meshes. The Wharf uses four
additional adult looks. All ten source models are in the [Mint CC0
collection](https://mint.gg/free-3d-models/collection/realistic-humans).
See [Wharf production notes](WHARF.md) for the additional models,
generation steps and the 13 fixed guest positions. The player, the
portrait camera and the Harbor cast use the original fits. Distant walkers still move
each frame. Every walker gets a fresh pose inside 30 m. Farther out, skeleton
updates run every two to six frames. People outside the view keep their
last pose while their position advances, with extra room for shadows and pans. The walking
component carries the hips' sway and rise so Unreal can track that motion
between frames. The 43 original Harbor customers in the shops and marina use those
same six characters. Nearby customers shift weight and glance toward companions.
The close-up meshes subdivide the eye regions along shared edges. A second
mesh section fits moving corneal caps, irises and blinking lids to the six
heads. A fitted strip along each mouth adds lip separation, shaded teeth
and jaw motion during conversation. Lashes track each blink. The mouth
follows conversation timing without audio synchronization. To rebuild the eye texture, compile Scripts/Cornea.cpp with
C++17 and pass Build/Crowd/T_Cornea.tga as the output path.
Two captured walks and a jog drive 16 channels, including hip rotation,
head pitch, shoulder roll and foot lift. A procedural solver locks the
feet to the ground. Twelve pairs can walk together in free play. Three
additional customer and server pairs approach the market counters, stop,
face each other and go their separate ways. The data used in this
project was obtained from [Carnegie Mellon](https://mocap.cs.cmu.edu/).
The database was created with funding from NSF EIA-0196217.
Scripts/retarget-walk.py records the source takes and checksums. In Street the
component carries the movement of the eye midpoint to help temporal AA.
The fitting script separates the player’s left sleeve from the hip and
closes the seam. Each hand now follows its own arm. The other five models
retain the arm poses in the source meshes.

The detailed material uses a single 512 × 512 linear RGBA map for fabric,
hair ridges and two skin slopes. The mesh carries a hair mask, eye mask and
a projection fixed to the head. Vertex colours above the collar encode the
strand direction in the scan's tangent frame and variations in skin sheen.
These control highlights across the cheeks, nose and forehead. The beanie
stays fabric. The detailed material is used on the driver, the first crossing
character with a detailed face and the six Street subjects. The remaining
residents use the lighter three-texture material. On five detailed heads,
tapered groups of loose hairs follow their roots on the original
mesh. The groups reuse the same mesh section, UV sample and bone weights.
Loose locks respond to turns and crosswind as a group. The skin uses Unreal's Default Lit model.

To regenerate the detail map, run the following, then reimport T_Groom
in the editor if that texture already exists.

```sh
clang++ -std=c++17 -O2 Scripts/Groom.cpp -o BuildOutput/Groom
BuildOutput/Groom Build/Crowd/T_Groom.tga
```

## Rooms along the boulevard

Look up from the street at FORM or AZURE. There are 53 recessed rooms with
curtains, framed prints, pendant lights and beds or cabinets. A single mesh
holds the clear outer panes, whose reflections strengthen at grazing angles.
Seven hotel desks, tiled floors and merchandise displays occupy the ground
floor. The open central passage beneath the LOBBY sign at AZURE leads to
a walkable seating area and reception desk. The upper rooms remain scenery.
The street now includes shaded arcades, planted palm beds, balcony laundry,
a clock tower on the east terminal and a north-shore hotel. Cavity maps
from the matching ambientCG Bricks094, PavingStones149 and Bark015 scans
drive indirect occlusion on masonry, paving and trees.

## Waterfront construction

The three workshops in `Shipyard.h` share timber and brick scans with the
market. The repair bay has a raised shutter and a boat on trestles. The
other shutter heights vary to give the buildings distinct silhouettes.
These interiors are scenery. The original collision limits still apply.
Replay uses 12 traffic vehicles and 32 moving residents. Live play,
the 18-shot review and the sustained device test use 16 traffic vehicles
and 40 moving residents. Two crossovers carry surfboards on roof racks.

The repair apron has five drains and two marked loading pads. The coarse
stone geometry along the quay comes from eight height profiles reconstructed
from the normal map of [Gravel022](https://ambientcg.com/view?id=Gravel022),
which uses rubberduck’s CC0 photoscanned pebbles. Run
`python3 Scripts/scan-riprap.py` with NumPy and SciPy on macOS to regenerate
the profiles. The 104 shoreline rocks and 324 gravel-edge stones share a
single component. Each samples its original patch of the scan. The stones
are decorative and sit outside the driveways.

Along the boulevard, angled shutters and curved canvas hoods frame the
windows. Ginger beds, life rings, bags and small objects dress the promenade.
The pavement wear follows the slab corners and joints.

Static parts share vertices only when positions, normals, surface codes and
baked light match exactly. Deforming parts and the road material with
triangle-relative UVs retain their original indexing. The high byte of
the frond material code controls wind motion, from fixed bases to free tips.
The camera meters nearby probe samples and gradually adapts at the lobby door.

## Rendering and offline lighting

The street, shops, ferry terminals, repair yard, bridge and horizon all share
the geometry builders in Source/Breakwater. The baker traces directional sky
visibility, two diffuse bounces with sun visibility tests and local spill
from luminous geometry. The eight lighting files include a separate pass for façade details.
The versioned RGB multipliers can brighten or shade the static geometry.
A short-range term darkens cavities within 45 cm. Buildings now use 56
rays per sample, the island uses 48 and hardware uses 44.
The bake also writes `Content/Lighting/Sunset.bws`, a 1536 × 384 depth map
looking back from the sun. The camera filters 16 depth comparisons to
soften changes in bloom and exposure when the sun passes behind a roof or
a tree. This map sees static geometry only. The camera resets temporal
history on cuts, requests velocity blur at driving speed where supported,
and keeps it off for pedestrians. A second fog layer sits at water level.
The additional Actors.bwp field stores RGB light at 193,563 positions.
Characters and the coupe sample eight adjacent cells for a smooth local
tint. The body paint also interpolates 128 static street reflection views
in T_CarSky. The coupe adds approximate silhouettes for the two closest vehicles
within 18 metres. Its glass uses a separate translucent section. If the
source UV islands do not match the template, the original opaque body
remains in use. Editor setup disables Nanite on the project's coupe body
copy to keep the full 324 glazing triangles for the mobile renderer.
The modeled cabin shares the suspension transform and the
driver steers with the wheel. Pedestrians are absent from car reflections.
The sky has a solar disc and a halo aligned with the light at 24° azimuth
and 10° elevation. The Street portrait fill faces the pavement as the
camera orbits. The shader also samples a static panorama
of the boulevard for the windows. This is a local approximation shared across
the district. Passing cars and people are absent from that reflection image.
The two traffic models use tinted glass and original
interior meshes. The water normal field uses 196 periodic wave components.
The water material samples a separate shoreline panorama baked from the
bridge and skyline. Waves distort that reflection with viewing angle.
Moving boats are absent from the bake. The game adds wakes, hull shading
and view-dependent approximations of their reflections during play. Asphalt wear follows both tire paths
in each lane, with different roughness at braking zones and gutters.
The distant solid geometry is split into eight sectors after lighting,
with a separate section for triangles spanning wide angles.

After editing static geometry, run `./Scripts/bake-port.sh` and then
`./Scripts/test.sh`. The log in Unreal should show all eight lighting layers
loaded. Opening the project refreshes newer street, bay and marina reflection
maps. For other changed surface inputs, reimport the
corresponding texture from Build in the Content Browser. The editor creates
missing assets on initial launch and leaves existing assets intact. The Mac
viewport requests 100% primary and secondary scale with temporal AA.
On the Mac the street camera also uses shallow depth of field.
Use a separate signed iPhone
run to evaluate changes to GPU time and visibility on the mobile renderer.
After a fresh iOS package, run `python3 Tests/VisualPackage.py` to check
the original district. Include `--wharf --app BuildOutput/iOS/Breakwater.app` for both districts, the signature and packaged assets.
Add `--log PLAY_LOG` with an Unreal editor or device session to catch runtime
fallbacks, including a simplified coupe that loses its transparent windows.

## Reading a run

Unreal writes `Saved/Harbor-*.csv`. Each row holds cumulative statistics
and a separate interval, normally five seconds. The last interval may be
shorter. Compare the early and late intervals for changes in frame pacing.
Times are wall-clock game tick intervals, rounded to milliseconds for the
percentile histogram and capped at 250 ms. A Mac replay cannot establish
on-device performance. The CSV reports target fps (0 on Mac),
requested scene percentage, thermal level (−1 unknown, 0 nominal, 1 fair,
2 serious, 3 critical on iOS), GPU sample count and sampled p95 milliseconds.
A sample count of zero means GPU time was unavailable. These samples read
the last completed GPU frame and can repeat. Use a signed build on the target phone for GPU
timings, thermal measurements and presented frame rates. Run
`python3 Scripts/frame-report.py DEVICE_CSV` to compare the first and
last full intervals in each quality mode after 15 seconds of warm-up.
The script rejects editor captures and ignores incomplete samples.

For a full test on iPhone, tap **Replay**, choose a quality mode, then tap
**Test 20 Min** in a development build. **Cancel** returns to driving.
The test saves a dedicated CSV. It shows a countdown and leaves a summary
on screen at the end. The equivalent command-line launch uses
`-HarborBenchmark=1200` with optional `-Performance` and exits on completion.
The full cast runs throughout. The test records the viewport, the smallest
primary scene rectangle observed per interval, physical memory in MiB and
the requested benchmark duration.

For an iPhone 18 Pro in Quality mode, run
`python3 Scripts/frame-report.py DEVICE_CSV --verify --panel 2622x1206 --target 30`.
Use `--target 60` for Fast. The checks require at least 20 minutes without
resets, thermal readings no higher than fair and at least half of ticks
with GPU data after warm-up. Quality aims for native resolution, a 36 ms
p95 tick interval and a 27 ms p95 GPU time. Fast allows 80% scene scale,
19 ms and 14 ms respectively. These are test criteria. The report covers
game ticks and renderer timings. Verify presented frames in Instruments.


## Visual regression test

Close the editor first. From this directory run
`mkdir -p Saved && touch Saved/PlayOnce Saved/CaptureOnce`, then launch
Breakwater through Epic. The editor consumes both markers, starts a replay
and captures four driving views followed by six street-camera portraits.
Eight more frames show a staged damaged vehicle in the gravel yard,
the bridge, the east and west terminals, the back straight, the rear plate
and the marina stalls. The editor sets the pose and damage directly
for these rendering checks. The timings in `ReplayStill.h` keep full-density
traffic clear of the car during each exposure. Tests of the underlying collision response are
in `Tests/HandlingTests.cpp` and `Tests/DistrictTests.cpp`. Files run from
`Saved/Chase-1.png` through `Saved/Chase-18.png`. Subsequent tests replace these
frames. The regular run also captures five views of the upper floors,
furniture, street displays and lobby in `Saved/Room-1.png` through `Saved/Room-5.png`.
Use `--waterfront --compact` with the earlier four-room run and the new
five-room run to compare the same cameras and inspect the lobby.
Use `--golden --compact` with the comparison script below for a gallery
including these views. Use a separate run without screenshots for performance comparisons.
For a 42-second timed editor drive, use only `Saved/PlayOnce` and
`Saved/TimedDriveOnce`. Leave the viewport in the foreground. The editor
stops its own play session and records the replay in `Saved/Harbor-*.csv`.
Compare complete five-second windows after startup at the same viewport size.

Add one of the following markers to the play and capture markers before launch.

| Optional marker | Additional captures |
| --- | --- |
| `Saved/InteractionsOnce` | Six more stills, numbered 19–24 |
| `Saved/InteractionsOnce` plus `Saved/SampleMotionOnce` | The tracking views, nine intermediate samples and a half-second blink sequence |
| `Saved/MotionOnce` | The same six stills and a sequence of `Saved/Motion-*.png` files, about 1 GB |

The six scenes cover a cone strike, a rear-end collision, loose gravel, a
cluster of drums, a near miss and a fall with recovery. Each scene starts
with a known pose, speed and control input from `InteractionRun.h`. The
simulation determines the result. The capture clock advances in 1/60 s
steps and usually saves every other step. On Mac, run `./Scripts/clips.sh`
after the motion capture to encode and verify a silent WebM using the engine's
libvpx. The clip reproduces simulation time. Screenshot readback slows the
editor, so use a separate run without capture to measure performance.

For a shorter retake, write one scene number or a range such as `20-22` into
`Saved/MotionOnce` instead of leaving it empty. The first replay frame warms
up the scene. The selected frames replace the previous ones and the filename
of the final frame is written to `Saved/LastTake.txt`. Keep the other captures
from the same setup if encoding the full sequence.

For unattended tests, also create `Saved/StopAfterCaptureOnce` before launch.
This ends the test play session 12 seconds after the last expected image is
written. The still capture stops after three minutes without a new shot or
ten minutes total. Motion captures time out after six minutes.
The editor stays open. For a self-contained comparison, pass two folders
of matching captures and the destination HTML path to
`python3 Scripts/compare-replays.py`. Use `--district --compact` on Mac for
twelve views of the shipyard, market, coupe, residents and interiors.
Use `--full --compact` to review all 18 outdoor views and five rooms.
Use `--promenade --compact` for
seven JPEG comparisons covering the paving, lighting and crossing. For two
2027 × 1090 SampleMotionOnce runs, pass the same three arguments to
`python3 Scripts/compare-motion.py` to step through matching simulation ticks.

## Review on-foot actions

For a deterministic Mac capture, close the editor and run
`mkdir -p Saved && touch Saved/PlayOnce Saved/EncounterOnce Saved/StopAfterCaptureOnce`.
Open Breakwater through Epic with other capture markers absent. The test
displays the mobile HUD in the Mac viewport. It records 396 frames across
three separate starts using the normal simulation. The first greets a walker
and waits for their reply. The second reaches the parked sedan from spawn.
The third starts between two stopped cars and takes the occupied one.
Run `./Scripts/clips.sh BuildOutput/Breakwater-Encounters.webm --encounters`
for a silent review at 30 fps. This is simulation time. Use a separate,
uncaptured phone session for performance measurements.

### Design references

* [Apple game controls](https://developer.apple.com/design/human-interface-guidelines/game-controls)
  informed the spacing of the thumb buttons and visible press feedback.
* [Epic AI perception](https://dev.epicgames.com/documentation/en-us/unreal-engine/ai-perception-in-unreal-engine)
  informed the field-of-view test, occlusion and short-lived reactions.
* [Epic mobile optimization](https://dev.epicgames.com/documentation/unreal-engine/optimization-and-development-best-practices-for-mobile-projects-in-unreal-engine)
  informed the choice to shape reflections with vertex normals. The sedan
  and crossover each use fewer than 12,000 body triangles, excluding wheels.
  The glass and body normals update when a panel dents. Occupants use
  simplified seated silhouettes, with a distinct jacket for the player.

## Interaction checks

Run `./Scripts/test.sh` for physics and visual geometry regressions. The
interaction suite exercises the same six scenarios as the editor. It follows
the last pedestrian beyond the recorded clip to check that the walker gets
past the car. The mixed-input test runs six 100-second simulations with all
street fixtures present and checks for non-finite motion, excessive displacement
and movement of anchored objects. ArmTests checks skinned hand height over
the hood footprint and through recovery. PeopleTests also checks how quickly
witnesses turn after a brief impact at three different sampling rates.
These tests do not measure rendering speed.

### Facial motion review

Use the SampleMotionOnce option to capture the second Street walker
at 30 samples per simulated second. The files Saved/Blink-*.png use the
60 Hz physics tick as the number. Use a fresh folder for each comparison.
Run Scripts/compare-replays.py with the two capture folders, an output HTML
filename and `--portraits --compact` for the six portraits and two
crossing scenes. A 23-24 motion retake can be encoded separately with
`./Scripts/clips.sh BuildOutput/Crossing.webm --crossing`.


### Repeat the on-foot review

With the editor closed, run
`mkdir -p Saved && touch Saved/PlayOnce Saved/WalkOnce Saved/StopAfterCaptureOnce`
and open Breakwater. Use this on its own, with the other capture markers absent.
It records 348 viewport frames from the same movement and interaction inputs
used by manual play. Run `./Scripts/clips.sh BuildOutput/Breakwater-Orbit.webm --walk`
to encode the silent 11.6-second clip on Mac. Use
`Scripts/compare-replays.py` with `--boulevard --compact` for the driving views.
Use `--orbit --compact` with a previous driving capture and a new folder
containing both sequences to inspect the player and compare vehicle and market details.

To see the driver’s animated shadow, add `Saved/ShadowOnce` to that same
marker set before opening Unreal. This replaces the video capture with four
third-person shots facing away from the sun, named `Saved/Footlight-*.png`.
The body hides temporarily if the camera is pressed against the player.

## Wet streets

The Seafront update uses the original driving model. Puddles gather in
the wheel paths and beside the curbs. The shader reads the local road
wear, a fine drainage map and two neighboring views of the street. Each
view was baked by tracing rays into the game's static meshes. The lookup
adjusts for the camera angle and lateral position on the road. A simplified
street width estimates reflection distance, so nearby reflections can slide.
The separate `M_RunoffLive` shader projects two nearby vehicle silhouettes
and one pedestrian onto wet patches in Quality at 90% scale and above.
It uses their current position, paint, brake state and foot placement.
These are analytic approximations. The static bake supplies the background.
Lower quality tiers reduce the number of moving reflections. A missing
live material falls back to the original `M_Runoff` shader.

Player and traffic tires sample the road as they travel. A shared pool
of 72 spray particles limits the work in wet areas. The CPU estimates
the film at each contact, so drops can begin or end a little away from
the visible water edge. This effect has no impact on grip or braking.

The source archive includes the two baked maps. To reproduce just those
maps after changing the scene, run these commands from the project root.

```sh
mkdir -p BuildOutput Build/Lighting
clang++ -std=c++17 -O3 -ISource/Breakwater Scripts/BakePort.cpp -o BuildOutput/bake-port
BuildOutput/bake-port --road-only
```

Reimport T_Depressions and T_StreetSky under Materials/Surfaces in an
existing editor project. A clean project imports both on first launch.
The material generator leaves existing assets intact. Changes to runoff.py
require rebuilding M_Runoff and M_RunoffLive. Use the standard 18-shot replay and pass
`--seafront --compact` to Scripts/compare-replays.py to review the street.
Shots 12–16 use fixed camera positions. Shot 3 is a moving camera.
