# Fisherman’s Wharf

The Unreal game starts on Jefferson near Boudin, looking toward Taylor.
Continue west to Jones, south to Beach, east to Mason and north to Jefferson.
That is a 776.83 m circuit measured on the game's centreline. Taylor connects
both halves. Some corners are rounded for driving. The model uses local
metres, positive X east along Jefferson, positive Y inland. Taylor and
Jefferson are the origin. See [the controls](DEVELOPMENT.md#drive-on-iphone).

**Walk** by stopping, pressing E or tapping Exit Car. Toggle the first-person
camera on foot with C or **Eyes** and return with C or **Follow**. Drag to
look around. On a keyboard, use the existing movement and look controls.
The first-person lens uses the walking animation, smooths steps off curbs
and hides the player body. See `Tests/WharfCameraTests.cpp`. The corner at Taylor
opens onto the crab wheel, seafood counters and Alioto’s Plaza. Stay on the
public paths. The display windows have depth, but all buildings are
exteriors. Return to a door to get back in. The 19 cars parked on the curb,
cars inside lots, streetcars at the two platforms and bicycles are set
dressing. The regular fleet remains interactive. Traffic signals follow a
shared gameplay cycle. The streetcars do not run a timetable. Racing closes
Taylor and removes the trams. Replay is a separate non-colliding demo.

To launch the original map on Mac run `./Scripts/unreal.sh harbor` or pass
`-OriginalHarbor` to the game. The game constructs the district at startup.
Restart after rebuilding so an existing editor session does not use an old
module or old materials.

## Build and check

The baked files and generated headers are included in this working project.
After changing static scenery run the following from the project root on Mac.

```sh
./Scripts/bake-port.sh --wharf
./Scripts/test.sh
./Scripts/unreal.sh build
./Scripts/wharf-review.sh
WHARF_WIDTH=1744 WHARF_HEIGHT=800 ./Scripts/wharf-tour.sh
WHARF_WIDTH=1744 WHARF_HEIGHT=800 ./Scripts/wharf-tour.sh --loop
```

* The district test constructs the complete scene, checks for degenerate
  geometry and validates its baked light layers. The gameplay test starts
  by driving, then uses two continuous walks or runs with live traffic.
  One reaches the boats and the bakery. The longer one follows Jones,
  Beach and Mason, crosses on Jefferson, walks Taylor in both directions
  and ends at the parked car. The loop test also drives all six crossings.
* Review checks the five Wharf lighting layers and saves timestamp-checked
  views in a fresh directory under `BuildOutput/Wharf`. It prints the path first.
* The tour drives west, stops, exits and walks to the wheel over 42 seconds.
  Append
  `-WharfEyes` to the tour command for the walking lens. The loop drives
  through live traffic for 121 seconds. Both use 30 input
  ticks per second and the 60 Hz simulation. They save one PNG each second
  by default. Set `WHARF_BITMAP=1` for uncompressed BMP frames on fast
  scratch storage with at least 24 GB free for the full circuit at 1440 × 810.
  Both formats carry the original viewport colors. To record every frame, add `--film` after the optional `--loop`
  argument. For a focused review, `--frames 450 750` saves the 300 images
  from seconds 15 through 25 (end excluded). It still simulates the full
  route, records the full audio and logs the same checkpoints. Keep both
  recordings when comparing revisions. The encoder takes a contiguous
  full sequence. Set `WHARF_CAPTURE_ROOT` to a writable folder on a larger
  volume to send the raw screenshots and synchronized audio straight to a
  separate run directory. Allow several GB. Use
  `./Scripts/wharf-film.sh CAPTURE_DIRECTORY NEW_OUTPUT.mp4` to mux video
  and the 48 kHz synthesized game mix. To drop the first second while the sky,
  signs and foliage stream in, append `--skip-startup` to the encoder command.
  This cuts the image and audio together and preserves the source frames.
  For an export with the pixel dimensions
  of the [iPhone 18 Pro panel](https://www.apple.com/iphone-18-pro/specs/),
  use `WHARF_WIDTH=2622 WHARF_HEIGHT=1206 ./Scripts/wharf-tour.sh --film`.
  Allow about 7 GB for the individual frames. These are deterministic editor runs
  with the HUD hidden. The encoded frame rate does not measure device speed.
* The bake generates the sky, glyph atlas, foliage, street wear, reflections,
  lamp and shade samples, moving-subject light probes and solar depth map.
  Bake before building materials. The editor imports changed source textures.
  Graph generation skips existing materials. When editing a material recipe,
  back up and move just its generated material outside Content with the editor
  closed, then build it again. Keep the other district's assets in place.
* `Scripts/wharf-map.py --fetch` and `Scripts/wharf-hills.py --fetch` are
  optional source refreshes via Python 3. The latter needs NumPy, SciPy,
  rasterio and Shapely. Compare changes with manual landmark overrides
  before accepting a new vintage. Rebuild lighting if geometry changes.

### iPhone

Run `./Scripts/unreal.sh ios` with the configured local signing identity.
The Development app is `BuildOutput/iOS/Breakwater.app`. The wrapper checks
the signature and offline containers before replacing a prior verified build.
Use the same engine root for compilation and package verification.

```sh
python3 Tests/VisualPackage.py --wharf --app BuildOutput/iOS/Breakwater.app --log PATH_TO_GAME_LOG
```

Verify a cold launch on the target phone away from the development host.
Start Quality mode, check gestures around the screen cutout, exit the car
on both sides of Taylor and try the closed-course race. Drive at least 20
minutes for each graphics setting, comparing early and warmed-up frame
times, GPU time, internal resolution, memory and thermal state. Check
reflections, canopy cutouts, lettering, streetcar clearance and moving
shadows at phone scale. Use [frame reports](DEVELOPMENT.md#reading-a-run).
The frame targets are 30 fps in Quality and 60 fps in Fast. Signing,
cooking, desktop play and Mac feature-level emulation cannot establish
those results on a phone.

### Metal preview on Mac

Run `Scripts/wharf-review.sh -FeatureLevelES31 -trace=frame` to capture the
same camera positions using the mobile shading path. A walking preview
uses `Scripts/wharf-tour.sh -WharfEyes -FeatureLevelES31`. Check for
`shaderplatform="METAL_ES3_1"` in the corresponding game log. This is a
Mac render. The iOS shaders, cooked texture compression, native pixel cost
and sustained thermal behavior still require a device.

During this pass the editor reported nine shader failures under
`Engine/Content/BufferVisualization`. The affected debug views require
buffers the mobile forward renderer lacks. Check any other failure
individually. The initial preview showed a blank vehicle plate. The
warmed repeat and the subsequent tour displayed its lettering. Check
first launch and shader hitches on a freshly installed phone build.

## Evidence and limits

The goal is a December 2026 exterior study. This is an interpretation
built from mixed vintages. The old building survey is particularly weak at
changed piers. The locations of signs, heights, door offsets and material
colours need new field photography and measurements. Business registration
does not prove occupancy or visibility. A permit may describe work that has
not happened yet. Temporary installations such as the [seasonal ice rink](https://sanfranciscoonice.com/) are omitted. Furniture, window displays, parked vehicles,
people and displays of food are artistic placements.

| Feature | Sources and use |
| --- | --- |
| Scale and terrain | [SF street network](https://data.sf.gov/d/3psu-pn9h) and [building footprints](https://data.sf.gov/d/ynuv-fyni), 2010-derived. USGS 2023 ground returns near six intersections for relative grade. [3DEP](https://data.usgs.gov/datacatalog/data/USGS%3A3a81321b-c153-416f-98b7-cc8e5f0e17c3) for distant relief. |
| Public realm | [Public Works](https://sfpublicworks.org/jefferson), [trees](https://data.sf.gov/d/tkzw-k3nq), [signals](https://data.sf.gov/d/ybh5-27n2), [racks](https://data.sf.gov/d/hn4j-6fx5), [bins](https://data.sf.gov/d/5buk-jp7b), [meter locations](https://data.sf.gov/d/8vzz-qzz9), [curb uses](https://data.sf.gov/d/atn5-adnf). Some positions moved to match model curbs. |
| Beach Street | [SFMTA Figure 2, p. 31](https://www.sfmta.com/media/41738/download#page=31) and 2023 lidar returns. About 12.8 m curb to curb east of Jones. The F line is on the south side. The loading strip is on the north. The two general traffic lanes shift back toward the previous alignment at each end to preserve the driving circuit. The raised boarding platform, approach and stop near Mason are scenery with collision. Furniture and rail transitions are estimates. |
| Streetcars | [F Market & Wharves](https://www.sfmta.com/routes/f-market-wharves), [1040 dimensions](https://www.streetcar.org/streetcars/1040-1040-muni/), [1059 colours](https://www.streetcar.org/boston-is-back/). Shared original body geometry. |
| Retail | [Registered locations](https://data.sf.gov/d/g8m3-pdis), [building permits](https://data.sf.gov/d/i98e-djp9), [Wharf leasing](https://www.fishermanswharf.org/fwcbd/district-projects-data/retail-strategy-leasing/). [Ripley’s closure](https://www.ripleys.com/general/ripleys-san-francisco) and permit 202611120688 support a closed unit. Removal of the sign remains inferred. [Corner photo](https://www.foxnews.com/us/pro-ice-billboard-lights-san-francisco-streets-super-bowl-lx) and permit 202506269517 support the $10 Hoodies storefront. The billboard carries no ad. |
| Waterfront | [Alioto’s Plaza](https://www.sfport.com/about/news/mayor-lurie-unveils-aliotos-plaza-fishermans-wharf-bringing-vibrant-new-public-space), [Grotto reference](https://www.sfport.com/media/10614/download?inline=#page=6), [Port leasing update](https://www.sfport.com/sites/default/files/2026-02/item_12a_info_on_fishermans_wharf_forward_leasing_and_activation_update.pdf#page=8), [historic pier description](https://www.sfport.com/files/2022-12/EmbarcaderoRegisterNominationSec7.pdf), [SkyStar](https://www.skystarwheel.com/). Beyond the street perimeter these are simplified background models. |

### Materials

The Wharf additions use original mesh construction, procedural texture
data and [Poly Haven CC0](https://polyhaven.com/license) assets.
The [sky](https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky)
is an outdoor lighting reference from South Africa. `Scripts/WharfSky.cpp`
aligns the sun with the game's 148° local azimuth and 28.29° elevation.
The Wharf's clear afternoon uses the original cloud highlights over a
blue sky gradient with shallow sea haze. Rebuild with
`Scripts/bake-port.sh --wharf` after editing the sky. The bay, marina,
pavement and vehicle reflections sample the same sky texture. A change to
sun direction also needs matching shadow, material and dome alignment.
The project includes the 4K `Build/Surfaces/Kloofendal.hdr` source.
Its SHA-256 is `257fa01e23f33197156c4d69234a89111b143f747c8f1a356846256b747d150e`. Surface inputs include
[asphalt](https://polyhaven.com/a/asphalt_01),
[paving stones](https://polyhaven.com/a/pavement_04),
[concrete pavement](https://polyhaven.com/a/concrete_pavement_02),
[metal](https://polyhaven.com/a/blue_metal_plate),
[concrete wall](https://polyhaven.com/a/concrete_wall_003),
[dirty concrete](https://polyhaven.com/a/dirty_concrete) and
[worn concrete](https://polyhaven.com/a/worn_concrete_floor).
The original car, crowd and other surfaces retain the
[existing credits](DEVELOPMENT.md#character-and-environment-assets).
Lettering uses a locally rendered glyph atlas. No Street View imagery,
Google map tiles, press photos or extracted storefront logos are shipped.
Before public distribution review lettering rights, commercial marks,
signage and third-party assets. This build is a private development study.

### Lettering and menus

The signs are visual interpretations. The brand design material and street
photos establish scale, case, approximate colour, style and placement. They
do not identify the original foundry files or every custom-painted letter.
The source artwork, type and menu compositions in this build are original
or use open fonts. The real businesses have not approved the work.

| Place | What informed the model | What is approximate |
| --- | --- | --- |
| 2801–2809 Taylor | The [Wharf directory](https://www.fishermanswharfsf.com/seafood-stands), [corner photograph](https://assets.simpleviewinc.com/simpleview/image/upload/c_fill%2Ch_396%2Cq_75%2Cw_704/v1/crm/fishermanswharfca/guardino-s_E6BFCF6C-A7DB-7D21-998B8A27676943C9-e6bfc813b0827e8_e6bfd9bd-aeaa-ae1f-88885902cbf102ef.jpg), [city photograph](https://media.api.sf.gov/original_images/Sabella_and_La_Torre_Picture_006_Kurylo_Small.jpg) and [Sabella menu](https://sabellalatorre.com/menu/) give the sequence, blue roof lettering, diagonal conjunction, awning text and selected menu prices. | Three signs share two working passes. Nick’s is outside this compressed row. Arvo, Cinzel, Yellowtail, Lora Italic and Libre Baskerville approximate the different lettering. The printed menus are rearranged and prices can change. |
| 160 Jefferson | [Studio Scott](https://www.studio-scott.com/work/boudin-bakery), [Studio Hinrichs](https://www.studio-hinrichs.com/boudin), [Freas](https://freasplastering.net/portfolio/boudin-bakery-san-francisco-wharf/) and the [Bakers Hall menu](https://boudinbakery.com/bakers-hall-menu/) informed canopy lettering, silo, kitchen equipment and offerings. | The main letters are custom geometry, with estimated dimensions. Seal, projecting signs and displays are reconstructed. |
| 145 Jefferson | [Entrance photograph](https://images.squarespace-cdn.com/content/v1/56ba5a722eeb81df69a2c57b/f1b28b31-54de-4e1c-a44b-8f786fae39b4/ITSUGAR%2BSF%2Bstore.jpg?format=1000w) and [neighbouring suite](https://cdn.sanity.io/images/7wq2j6fk/production/feb7e0f38f11668e7c7a8117f6ac9ff5bc529a4a-4080x3072.jpg) show the stadium truss, side blade, window arches and dark bulb fascia. | Original rounded monoline strokes and poster art. Reference images may show different years of the storefront. |
| Taylor and Jefferson | A [corner photo](https://s.hdnux.com/photos/01/66/33/00/31043584/3/ratio3x2_1920.jpg) and [restaurant listing](https://restaurants.applebees.com/en-us/ca/san-francisco/2770-taylor-st-77043) inform mixed case and the upper arcade. [Darren’s](https://dynamic-media-cdn.tripadvisor.com/media/photo-o/14/9e/0f/d0/darren-s-cafe.jpg?h=800&s=1&w=1400) and [Chennai Kings](https://dynamic-media-cdn.tripadvisor.com/media/photo-o/0e/92/8d/49/shop.jpg?h=1200&s=1&w=1200) show hanging signs on the other block. | The Applebee’s menu has sample offerings. The cafe cup and restaurant roundels are new artwork. |
| No. 9 | [Historical Grotto sign](https://www.roadarch.com/20/7/fishw2.jpg) shows the curved fascia, ornate type and lamps. | Rye, a manually outlined 9 and a new dockside illustration stand in for the historical design. This is a closed frontage. |
| Crab wheel | [2013 restoration](https://www.fishermanswharfsf.com/easyblog/entry/new-fishermans-wharf-sign-a-near-replica-of-old-crab-wheel) and [lighting account](https://www.ledinside.com/lighting/2014/4/ge_illuminates_san_francisco_fisherman_warf) inform the double face and retained wooden grips. | Arvo Bold with hand adjusted spacing. The small plaque summarizes the history. Its wording, rope and relief are interpretations. |
| Muni F | [Car 1040](https://www.streetcar.org/streetcars/1040-1040-muni/), [car 1059](https://www.streetcar.org/streetcars/1059-1059-Boston-Elevated-Railway/) and [1059 roll signs](https://barp.ca/bus/usa/muni/f-line/muni_f1059-1.jpg) inform fleet, route and destination lettering. | Cars use a shared PCC base. The paint, markings and proportions are estimates. |

#### Reproducing the lettering

The 16 original font files, licenses, upstream URLs and SHA-256 checksums
are in `Build/Type`. Source files come from [Google Fonts](https://github.com/google/fonts).
Yellowtail is Apache 2.0. The other families use the SIL Open Font License.
`Scripts/check-wharf-type.py` verifies sources offline before baking or
testing. After reviewing a deliberate font change update the manifest and
use `python3 Scripts/check-wharf-type.py --credits` to regenerate the
packaged notices. No font installation, network access or runtime font
lookup is needed to render these signs.

`Scripts/WharfFonts.h` opens the bundled cuts at explicit weights.
`Scripts/WharfType.cpp` supplies coverage, bevel and outline masks in a
4096 × 4096 atlas. It generates `WharfMetrics.inl` with cap height units,
pair corrections and selected closed contours. Glyph triangles and side
walls use the same advances. Keep the face order consistent with
`WharfType.h`. Use `print::text` for a flat print, `print::relief` for a
rim, and supply the final mesh argument for side walls only when the face
has contours. The profile table contains capital sets for selected faces
and mixed case for Rye. Rebuild the static lighting after geometry changes.
The atlas is resident. The larger texture and additional vertices need a
physical device memory and thermal test.

### Street-level production notes

* `Scripts/wharf-helm.py` checks the sign against a [2023 USGS
  tile](https://s3-us-west-2.amazonaws.com/usgs-lidar-public/CA_SanFrancisco_1_B23/ept-data/8-135-198-125.laz).
  In game metres the support cluster is at (9.53, −10.69) with a face
  rotation of 0.746 radians. The piling heights and sign diameter are
  estimates from airborne returns. The line art and lettering were drawn
  for the game.
* To check the road cross sections run
  `python3 Scripts/wharf-curbs.py DIRECTORY --csv observations.csv`
  with the 35 local 2023 EPT nodes listed in the script. Positive Y is
  inland. The script finds the strongest elevation step per 10 m and
  side in class 2 returns. It flags crossing areas and rises outside
  8–24 cm. On the current inputs the median absolute model difference
  is 0.52 m across 21 remaining north candidates and 0.10 m across 24
  south candidates. The largest is 2.46 m by the Jones curve. These are
  residuals against candidate edges from the same source used to model
  the streets. A field survey would be an independent check.
* Height breaks in classified road returns constrain the curb model.
  The south side steps from 4.75 to 3.30 m across Taylor. The north side
  tapers around the seafood counters and widens toward both ends. The
  game leaves space for curb hardware, tree grates and pedestrian paths.
  The F-line curve interpolates this model. It is an estimate. The
  [published routes](https://data.sf.gov/d/9exe-acju) are too sparse to
  position individual rails. The [Boston 1059](https://www.streetcar.org/streetcars/1059-1059-Boston-Elevated-Railway/)
  and 1040 have fixed stops, transparent glazing and modeled seats.
* The [bakery](https://boudinbakery.com/boudin-at-the-wharf/) informed
  the glazed demonstration window, hanging baskets and café. The
  [critter breads](https://store.boudinbakery.com/sourdough-critter-breads-c7.aspx)
  informed the loaf silhouettes. [Zephyr Walk](https://bcvarch.com/projects/commercial-community/retail-centers/zephyr-walk/)
  informed the containers, and [Anchor’s Landing](https://anchorslandingsf.com/)
  informed the garage update. The [Taylor leasing packet](https://eliopoulosgroup.com/wp-content/uploads/2021/01/2737_Taylor_Flyer.pdf#page=7)
  shows the clock tower. A sign in a leasing photograph is evidence of
  a past facade. It does not verify a tenant today.
* The [SkyStar operator](https://www.skystarwheel.com/faq/) and
  [wheel drawings](https://commissions.sfplanning.org/hpcpackets/2019-022126COA-04.pdf#page=64)
  inform cabin count and support structure. The drawings concern a prior
  installation. Deck access, booth, queue layout and rotation speed are
  illustrative. The [Pier 39](https://www.pier39.com/pier-info/directions-parking/)
  shops, [Fort Mason](https://www.nps.gov/goga/learn/historyculture/upload/SCREEN-RES-FORT-MASON-CLR.pdf#page=164)
  and [downtown towers](https://www.som.com/projects/555-california-street/)
  are simplified backgrounds beyond gameplay bounds.
* `Scripts/WharfMirror.inl` traces ten facade views and two tree strips
  into a 4096 × 2048 texture. `Content/Python/wharf_glass.py` projects
  the reflected ray into those views. This gives windows and vehicles
  changing reflections with movement. Hidden surfaces remain approximations.
* Shop windows add up to three nearby figures in Quality or one in fast
  mode. `WharfWindow.h` selects by range and sends root, heading, body
  scale and gait phase. `Scripts/WharfFigures.cpp` draws the ten supplied
  rigs in eight directions with a standing pose and eight walking phases.
  Follow the compile command in the source, run from the project root and
  rebuild the generated materials after changing the atlas. The virtual
  camera projects a flat image for each figure. The reflections use the
  original model colors and omit carried items, individual clothing dyes
  and gestures. They can show through an intervening object. They do not
  extend to the vehicle paint, upper sashes or the water.
* Only the two closest visible customers in the Wharf get the highest
  pose budget. Approach the bakery windows and crab counters in first person
  and turn away and back to check pose continuity. Close facial detail uses fitted
  landmarks. A scan with sunglasses needs no exposed-eye overlay.
* `Scripts/WharfScuff.cpp` creates a 2048² packed damage texture. The
  surface shader combines it with local contact, wetness and dirt,
  including around trees and sidewalk fittings. The scene uses one
  light state. There is no weather or time-of-day cycle.
* [Mint](https://mint.gg/free-3d-models) supplies the additional CC0 adult
  models [6](https://mint.gg/free-3d-models/middle-aged-man),
  [7](https://mint.gg/free-3d-models/realistic-young-black-woman),
  [8](https://mint.gg/free-3d-models/realistic-bald-man) and
  [9](https://mint.gg/free-3d-models/gray-haired-woman). The four fits
  are used for passersby and customers. The fitted eye and mouth detail varies by scan. The extra rigs and 12 textures are in
  the project. To reproduce them use
  `python3 Scripts/wharf-cast.py BuildOutput/Wharf/Mint --fetch --check`.
  The script checks the original file hashes. `Scripts/Tailor.cpp`
  generates the shared garment texture. Its material uses clothing
  masks, seams, cloth relief and cap details.
* On foot, `WharfAmbience.h` layers filtered traffic, breeze, a short
  bell and distant gull calls over the engine and footsteps. These are
  original mono synthesizer voices. They follow position, vehicle motion
  and distance. They are not recordings of San Francisco.

## Street detail and activity

The quick visual check now visits 135 viewpoints. In addition to the two
ordinary gameplay routes, you can record a separate moving close-up reel.

```sh
WHARF_WIDTH=1920 WHARF_HEIGHT=1080 WHARF_BITMAP=1 Scripts/wharf-tour.sh --film -WharfReel
```

Use the path printed on the first line as the first argument to
`Scripts/wharf-film.sh`. Supply the desired MP4 path and `--skip-startup`.
Budget 8 GB for the raw reel. The editor drives the normal simulation and
uses 15 explicit inspection shots, with the ambient sound listener following
the lens. This option changes the view. Omit `-WharfReel` for gameplay video.
Tests for steering, pedestrian access and player camera clearance use the
ordinary routes.

### Where to look

* At Jefferson and Taylor inspect the two baskets, fire plugs, curb domes
  and signal housings. [SFPUC](https://waterpowersewer.wordpress.com/2019/06/27/hearing-what-the-citys-fire-hydrants-tell-us/)
  and [street photography](https://www.loupiote.com/photos/blue-and-white-fire-hydrant-san-francisco-5827530053.shtml)
  informed the auxiliary hydrant. The bin model is an interpretation of the
  older hooded design. [City collection designs](https://sfpublicworks.org/index.php/trashcanredesign)
  vary. The truncated-dome relief draws on [section 705](https://www.access-board.gov/aba/chapter/ch07/).
  These details are illustrative. Their placement is not a utility survey.
* On Taylor and near Jones, inspect the two commuter bikes, bent tubular
  racks and pay stations. `WharfCraft.h` builds closed sections, guided
  tube sweeps, folds and turned castings. `WharfFixturesTests.cpp` checks
  small feature normals, object envelopes and the slat origin regression.
  `M_WharfMetalwork` reads the high byte of the finish as roughness, with
  a higher metallic response for exposed alloys. Keep fittings at the end
  of the hardware stream through the light bake and split them only after
  applying `WharfHardware.bwl`. The fixture material also samples the local
  marina panorama. A reflected glint can differ from the actual object
  opposite the camera.
* At the seafood counters the steam uses two crossed translucent surfaces,
  one 256-pixel periodic noise map and time in the material. `WharfSteam.cpp`
  generates the map. The illustrated menu and table settings are art direction.
  [California Fish and Wildlife](https://wildlife.ca.gov/Fishing/Ocean/Dungeness-Crab)
  informed the claws and carapace. [Sabella & La Torre](https://sabellalatorre.com/menu/)
  and [Bakers Hall](https://boudinbakery.com/location/boudin-bakery-bakers-hall/)
  provide food context. Their menus and signage can change.
* The [F line](https://www.sfmta.com/routes/f-market-wharves) has two stationary
  examples. Both share an underlying PCC body. The nose hardware and paint
  draw on [1040](https://www.streetcar.org/streetcars/1040-1040-Muni/) and
  [1059](https://www.streetcar.org/streetcars/1059-1059-Boston-Elevated-Railway/).
  The road fleet uses seven original profiles, including a compact hatchback,
  a wagon, a van and an SUV. Sidewalk traffic, player vehicle ownership and
  parked scenery are separate systems.
* Compare the [Longshoremen’s Hall](https://commons.wikimedia.org/wiki/Category:Longshoremen%27s_Hall,_San_Francisco)
  roof, [Franciscan](https://www.franciscanrestaurant.com/) frontage and
  [SS Jeremiah O’Brien](https://ssjeremiahobrien.org/visit-us/) skyline.
  [The leasing material for 245 Jefferson](https://images1.showcase.com/d2/NIH2OO-XL53BIfBv3ujvF_NxIhQun6pYf49Q93dz0ws/document.pdf)
  is historical. The hall combines an estimated outline with the local
  point-cloud roof height. Distant ships and infill remain scenic models.
* In free roam, the 40 walkers and 36 stationary people share ten underlying street
  rigs. Five sit, and two work at the counters. `WharfVisitors.h` schedules actions
  and conversation turns at authored locations. Two nearby visible guests
  receive priority updates. These are animated vignettes, with recognizable
  repeated faces, finite motion cycles and approximate finger contact.
* Along the water, seven perched and six flying birds use original models.
  Adult [Western Gull](https://www.allaboutbirds.org/guide/Western_Gull/id)
  field marks informed their plumage and bill. The flight paths in
  `WharfGulls.h` model bank and separate shoulder and wrist phases. They do
  not simulate collisions with the player.
* The Pier 45 portal draws on the Port’s [historic district nomination](https://npgallery.nps.gov/GetAsset/4c6a6e19-0ed1-4ce4-9dda-2a32a6a65081#page=95)
  and [Musée Mécanique entrance photographs](https://travelingwithrob.com/locations/california/museummechanical.jsp).
  The [Chowder Hut](https://tableagent.com/san-francisco/chowder-hut-fresh-grill/)
  roof and dining enclosure use original geometry. The artwork, furnishings
  and temporary banners are approximations.
* The [Port’s Harbor Walk](https://www.sfport.com/wharfharborwalk) and
  [Wharf charter fleet](https://www.fishermanswharfsf.com/sport-fishing)
  informed the fishing boats. The bollards and fairleads locate the rigging.
  Boat names, colors and berth order are fictional. Moored boats are fixed.
* The souvenir spinner on Taylor uses original illustrations. The build
  generates the 16 prints in `WharfPrints.cpp` and the contour-feather
  relief in `WharfPlumage.cpp`. Run `Scripts/bake-port.sh --wharf`
  after changing either source, then rebuild the materials.
* The dishes use the [Chennai Kings listing](https://menupages.com/chennai-kings/418-beach-st-san-francisco)
  and [Wok Express reviews](https://www.restaurantji.com/ca/san-francisco/wok-express-/)
  as references. Menu boards, serving stations and work areas are invented
  arrangements. Characters are fictional. None of the shops can be entered.

### Details to inspect from the sidewalk

* At Jefferson and Taylor, check the upper wheel against the white
  street-name blades. The latter use Barlow Semi Condensed for the
  name, suffix and block. [Fog City Gothic](https://www.fogcitytype.com/faq)
  revives an earlier era of SF signs and requires separate game licensing.
  It is absent from this build.
* Compare the stock in the Taylor souvenir windows with the Woods counter.
  `WharfKnitwear.inl` and `WharfScreenprint.inl` vary the fabric shapes,
  cuffs, prints and tags. The new beer menu and bottle labels are original.
  The [Port notes](https://www.sfport.com/meetings/fishermans-wharf-advisory-committee-fwac-september-2-2026)
  and [September plaza coverage](https://sfist.com/2026/09/02/aliotos-plaza-unveiled-at-fishermans-wharf-with-new-seating-beer-concession/)
  inform the outdoor location. Verify a later move to [Woods Grotto](https://www.woodsbeer.com/grotto)
  before treating it as current.
* In the close views of the people, compare the two vendors with phone
  users, coffee drinkers and people talking. The grips reuse hand slots.
  `Grasp.h` varies finger joints with activity and grip radius. The facial
  work adds local topology near the nose and lips, adjusts the resting
  eyelids of selected people and varies gaze within a conversation. No
  additional physical scans were acquired. Hair contours, fingers and
  facial movement still show simplifications. `M_Inhabitant` and
  `M_Cornea` need to match the current Python generator.
