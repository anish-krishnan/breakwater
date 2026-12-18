# Fisherman’s Wharf: code assessment and production plan

Research date: December 17, 2026. This is a planning deliverable; it does not change gameplay or certify geographic accuracy or device performance.

**Recommendation**

Build Fisherman’s Wharf, starting with Jefferson between Jones and Mason, both sides of the street, Taylor’s waterfront connection, and the Beach Street return. Preserve real scale. Treat a convincingly photorealistic, playable corner as the first production gate, then complete the two-block pilot before extending toward Ghirardelli Square and Pier 39.

The project already contains a useful Wharf prototype. The work is to integrate it into Unreal, replace approximations with evidence-backed assets, and establish a repeatable production pipeline. An accurate, highly realistic mobile environment is a credible goal. Full-district AAA quality at close walking distance, dense crowds, extensive interiors, dynamic weather and unrestricted camera movement is a much larger production commitment. None of those outcomes is established by the current code or previews.

Pending user answers, this plan assumes native iOS remains primary, 30 fps is the quality target, the first release focuses on exterior accuracy with shallow visible shop interiors, and we reproduce a dated late-2026 snapshot. These are planning assumptions, not accepted product decisions.

**What the code actually contains**

The review traced Unreal startup and rendering, shared geometry and simulation, the Wharf importer and builders, lighting and reflection generation, material setup, pedestrian and vehicle systems, quality controls, packaging checks, tests, existing documentation, and two existing Wharf preview images. This is a source/asset-pipeline assessment, not a line-by-line certification of every file or a fresh packaged-device visual review. Binary Unreal assets have not been inspected in the editor.

| Area | Evidence in the project | Consequence |
| --- | --- | --- |
| Engine/runtime | `Breakwater.uproject` targets UE 5.9. `Config/DefaultEngine.ini` uses mobile forward rendering. The Entry map spawns the district in `AHarborCar::BeginPlay()` in `Source/Breakwater/Harbor.cpp`. | Keep Unreal; no engine migration is justified for this map change. |
| Existing Wharf | `Scripts/wharf-map.py`, `WharfMap.h`, `Wharf.h`, `WharfBakery.h`, `WharfShops.h`, `WharfLagoon.h`, `WharfWheel.h`, `WharfPCC.h`. | Reuse the spatial seed and landmark blockout. The crab-wheel sign and the PCC streetcar are already represented. |
| Geographic import | The importer uses DataSF streets and footprints, anchors at Jefferson/Taylor, rotates X along Jefferson, uses local meters, and imports median building heights. | A good starting convention; preserve the reversible geographic transform and add vertical datum metadata. |
| Geographic limitations | Only polygon outer rings are used; certain small/degenerate shapes are omitted; eleven footprint IDs are manually replaced. Detailed mesh selection intersects roughly X ±425 m and Y −275 to +340 m. | This is neither complete district coverage nor a surveyed façade model. Preserve courtyards/holes and record omissions and replacement provenance. |
| Façades | `Wharf.h::massing()` selects colors and window patterns from building IDs. `westShops()` explicitly calls unit boundaries approximate. Bakery proportions are estimated from public views. Shop interiors are patterned templates. | “Real building footprint” does not mean “accurate building/storefront.” Each foreground elevation needs independent verification. |
| Movement | `Drive.h` has `wharf=false` by default. `WharfRoutes.inl` adds a roughly 776.8 m rounded loop, a Taylor connector, flat road/curb heights, and corridor-based collision. Traffic, on-foot play, cameras and races have Wharf branches. | Reusable driving foundation, but not a general real-city street network. |
| Unreal integration | `Harbor.cpp` does not reference the Wharf builders or select the Wharf simulation. It loads the original Harbor lighting and constructs the original district. | A standalone Wharf preview and passing simulation tests do not establish a playable Unreal Wharf build. This is the first engineering milestone. |
| Preview | `Scripts/WharfPreview.cpp` is an offline software renderer with its own shading, reflections, camera set and simple car. | Existing `BuildOutput/Wharf/*.png` are geometry reviews, not Unreal/iPhone quality or performance evidence. The inspected views show recognizable architecture but visible procedural repetition and coarse surface/sign treatment. |
| Geometry pipeline | `Street.h::Vertex` contains position, normal, color and irradiance. `Harbor.cpp::Upload()` creates movable procedural meshes with engine collision disabled, deriving UVs/material behavior from material names. | Fine for rapid iteration; production buildings need explicit UVs, tangents, material sections, authored normals, collision proxies, LODs and culling. Engine collision is disabled because gameplay supplies its own approximations; enabling collision alone will not fix them. |
| Lighting | `BakePort.cpp --wharf` produces five static layers plus Wharf actor probes and solar depth. `LightProbes.h` has a Wharf layout spanning 320 × 200 m between sample centers, with just three vertical layers. | Useful for the pilot; full district, slopes and interiors require tiled bounds and explicit ground-relative heights. The previous HTML proposal describes the older Harbor probe span. |
| Reflections | `StreetLight.inl` samples the original `route()`. The Wharf bake branch returns before the original reflection generation. `vehicle.py`, `runoff.py` and `scenery.py` depend on precomputed images. | Reusing Harbor reflection atlases would produce the wrong scenery. Add district-specific generation, lookup and material bindings. |
| Bake validity | `PortLight.h::topology()` hashes ordered material IDs, not vertex positions. | Moving geometry without changing material/order can leave a stale bake looking valid. Hash geometry, transforms, materials, bake settings and district identity. |
| People and polish | Existing scanned characters, CPU-updated posing, gait, reactions, vehicle damage, touch controls and AirPlay support are substantial reusable work. | Retain gameplay. Profile crowd deformation and improve nearby animation/variety after the environment proof; a photorealistic street will expose repetitive or stiff people. |
| Verification | `WharfDriveTests.cpp` exercises routes, traffic, walking and racing. `VisualPackage.py` checks original Harbor packages. `frame-report.py` rejects editor timing as phone evidence. | Extend package/runtime checks for the Wharf and keep accuracy, image quality and hardware performance as separate gates. |

`Fishermans-Wharf.html` is an existing December 16 proposal. It contains useful survey concepts but says no scene has been built and predates portions of the current prototype. Its 27–59 person-day estimate is not a reliable commitment for the user's full AAA objective.

Validation during this review: `./Scripts/test.sh` completed with exit code 0. This included the Wharf tests reporting 16 cars and 40 walkers through 110 simulated seconds without contacts or off-path pedestrians, race completion, and the chase-camera suite. These are simulation/source regressions; no new Unreal build, iPhone benchmark, or geographic survey was performed. Source code was not changed.

**What research establishes—and what it does not**

| Source | Use | Limitation |
| --- | --- | --- |
| [DataSF building footprint metadata](https://catalog.data.gov/dataset/building-footprints-05482) | Plan geometry and source IDs; published under PDDL. | Derived from a 2010 Pictometry model. A recently updated catalog date does not mean recently surveyed buildings. |
| [DataSF street network](https://data.sf.gov/Geographic-Locations-and-Boundaries/Streets-Active-and-Retired/3psu-pn9h) | Existing importer’s street reference. | Road centerlines cannot determine doorway locations, exact sidewalks or vehicle access by themselves. |
| [2023 USGS LiDAR metadata](https://www.fisheries.noaa.gov/inport/item/73386/full-list) and [0.25 m DEM metadata](https://www.fisheries.noaa.gov/inport/item/73506) | Candidate sources for roof geometry and terrain. | Actual Wharf tile coverage and downloaded coordinate/vertical systems still need validation. Grid spacing is not a claim of positional accuracy. Bare-earth terrain cannot reconstruct elevated pier decks or storefronts. |
| [SF Public Works Jefferson project](https://sfpublicworks.org/jefferson) | Street narrowing, paving, sidewalk, furnishing and railing references; substantial completion reported in 2021. | Plans and renderings must be checked against what was built and subsequently changed. |
| [SFMTA F Market & Wharves](https://www.sfmta.com/routes/f-market-wharves) | Establishes the Jefferson–Jones–Beach streetcar route. | Do not infer private-car permissions or exact track geometry from the transit route. |
| [SFMTA Digital Curb](https://www.sfmta.com/digital-curb) | Parking/loading/transit inventory. | SFMTA reports approximately five-foot accuracy and a typical two-to-four-week update lag. Use survey measurements for collision edges. |
| [Ripley’s closure notice](https://www.ripleys.com/general/ripleys-san-francisco) | Confirms closure on December 1, 2026. | Does not establish which signs, window displays or neighboring businesses remain today. |
| [NPS current park information](https://www.nps.gov/safr/planyourvisit/basicinfo.htm) | Reports Hyde Street Pier closure and temporary relocation of historic ships to Mare Island. | Older tourist imagery is unsuitable as proof of a current waterfront skyline. |
| [Port September 2026 advisory meeting](https://www.sfport.com/meetings/fishermans-wharf-advisory-committee-fwac-september-2-2026) | Evidence of ongoing waterfront change and the Alioto’s Plaza opening context. | Verify completed configuration with current photographs. The linked Port opening article encountered a browser-verification wall during this research; its exact opening-date claim is not independently relied upon here. |

There is no verified, complete, current storefront survey in the reviewed project. Internet directories and business registrations are leads, not proof of façade dimensions or even the exact occupied bay. We should not advertise “all storefronts accurate” until the inventory is complete.

Google’s Photorealistic 3D Tiles are not an asset-export shortcut for this offline game. Its published policies restrict extraction and offline usage. Use original capture or assets explicitly licensed for the intended use. Keep a source/license record for each dataset, photograph, texture and sign graphic; public GIS rights do not automatically resolve rights in branding or artwork. This is a production provenance requirement, not a conclusion that every real sign needs individual permission. [Google Map Tiles policies](https://developers.google.com/maps/documentation/tile/policies).

**Scope and accuracy definition**

Pilot: both Jefferson blocks from Jones through Taylor to Mason, Beach return, visible side streets and the immediate lagoon/plaza edge. Finish every visible frontage in this boundary, including vacancies, service doors and unremarkable units. Capture backdrop buildings exposed by turns. Do not equate the rectangular race route with real access rules.

Expansion: extend west toward Hyde, the Cannery, Aquatic Park and Ghirardelli Square, then east through Powell and the Pier 39 approach. Treat Pier 39’s pedestrian structures, pier decks, attractions and interiors as a separate work package. Use North Point as a candidate southern boundary to discuss, not a committed scope. Locate Alcatraz, bridges and distant shores from real bearings and visibility; do not carry over the fictional Harbor skyline.

Choose a snapshot date before modeling temporary conditions. Maintain separate states for historically present, current, proposed and unknown objects. A nostalgic version with historic ships and former storefronts is possible, but should be intentionally dated.

For every building and storefront bay, maintain: stable ID; geographic geometry; address/unit; frontage order; dimensions; floor/roof heights; door/window offsets; materials; awning and sign shape/text; occupancy; observation date; source/license; confidence; asset path; and outstanding questions. Mark values as measured, observed, inferred or unknown. “100% inventoried” means every frontage is accounted for, not that every measurement is proven.

**Capture and asset production**

1. Establish geographic controls and independent check points. Record horizontal CRS, vertical datum, local origin, axis rotation and unit conversion. Check at least three non-collinear controls and separate held-out points. Convert meters to Unreal centimeters once at the engine boundary.
2. Walk both sides of every pilot block. Capture straight-on and oblique elevations, roof edges, corners, storefront returns, pavement and fixtures. Use consistent exposure/focal length and approximately 70–80% overlap as a starting capture protocol; adjust based on alignment and occlusion. Add independently measured scale references. Use diffuse-light material captures and a separately dated sunlit validation pass.
3. Use photographs/photogrammetry for irregular opaque detail; rebuild glass, thin wires, moving boats, vegetation and obscured areas deliberately. Epic’s guidance emphasizes coverage/overlap, and identifies shiny/transparent surfaces as reconstruction problems. [Capture principles](https://dev.epicgames.com/community/learning/courses/blA/unreal-engine-realityscan-photogrammetry-basics-by-quixel/GXLq/unreal-engine-realityscan-principles-of-camera-scanning), [RealityScan FAQ](https://forums.unrealengine.com/t/faq-about-realityscan-application/712415).
4. Create high-resolution source meshes, then retopologized runtime meshes, texture bakes, collision proxies and LODs. Preserve source masters independently of mobile reductions. Use calibrated albedo, normals and roughness; avoid painting permanent sunlight into base color.
5. Author landmarks individually. Reuse trim sheets, masonry and common window/door pieces, while preserving each building’s bay rhythm, asymmetry and silhouette. Replace generic stroke lettering with accurate, mip-safe sign graphics and geometry where silhouette demands it. Use measured shallow interiors where players can look through windows; fully enterable interiors require separate scope and references.
6. Dress the actual observed scene: rail grooves, overhead wires, curb ramps, loading zones, utility covers, benches, maritime fittings, weathering and vacancy signs. Build distance-based variants. AI-generated detail may assist iteration, but cannot establish real-world accuracy or fill unknown storefronts as fact.

If field access is unavailable, commission a local survey or license an appropriate photographic set. Without recent street-level evidence, the achievable deliverable is an approximation with disclosed unknowns.

**Engineering sequence**

First integrate a district selector and a district-owned bundle: geometry, spawn positions, collision, road queries, pedestrian routes, lighting, reflections, sky and test cameras. Keep the existing Harbor district as a regression fixture. Do not accumulate more unrelated `if (wharf)` branches across rendering code.

Introduce a world-query interface for ground height/normal/material, lane projection, traversable area and camera obstruction. Route tire contact, wheel placement, foot planting, effects, audio surface choice and collision through it. The current mostly planar physics will need graded-road support before a broader district is truthful. Support decks over water and multiple walkable levels explicitly when expanding onto piers/interiors.

Replace the fixed rectangle with directed lane and pedestrian graphs, including turn connectivity, lane widths, gradients, crossing priority, stop locations, streetcar conflicts and access rules. Define races as ordered graph paths/checkpoints; nearest-road projection alone can miscount progress at junctions. Preserve intentional gameplay exceptions as configuration.

Move finished static environments to cooked static meshes with explicit material/UV data. Keep procedural code for authoring and appropriate dynamic objects. Start with block-sized streaming cells, instanced repeated props and simplified distant clusters; measure whether World Partition or explicit level streaming is the simpler fit for the chosen district. Prefetch by speed and sightline, not only a fixed radius. Test turns and fast returns for stalls, LOD swaps and texture pop-in.

Make baking district-aware and tileable. Include neighboring shadow casters, overlap probe boundaries, use correct ground-relative heights, and regenerate solar visibility plus car/window/road/water reflections for the Wharf. Store a manifest with bounds, district revision, settings and content hashes. Detect stale results after moving geometry. Add repeatable material updates rather than relying on “create only when missing.”

**Rendering approach and the AAA target**

Epic’s UE 5.9 mobile table excludes Nanite, Lumen, hardware ray tracing and virtual shadow maps on the mobile forward/deferred paths. It supports conventional LOD/HLOD, texture streaming, baked lighting and reflection captures. This is a platform-path constraint, not an assertion that realistic mobile graphics are impossible. [Epic mobile rendering reference](https://dev.epicgames.com/documentation/unreal-engine/rendering-features-reference).

For iOS, begin with 30 fps, one controlled lighting condition, baked indirect light, carefully bounded dynamic shadows, localized reflection data and accurate materials. Evaluate overcast daylight before dramatic sunset: broad daylight reveals shape and material errors. Add a geographically consistent low sun as a second validation condition. Defer a full time/weather cycle until the fixed condition succeeds.

For high-end PC/console, a separate render configuration can explore richer dynamic lighting and geometry after verifying the target renderer and hardware. High-resolution source art can be shared, but mobile outputs and lighting need their own validation. A desktop screenshot cannot promise phone parity.

The current images do not demonstrate AAA photorealism. The largest gains should come from accurate proportions, unique material response, glazing depth, authentic signs, good animation, coherent lighting and convincing motion—not simply adding polygons or increasing texture resolution everywhere. Add location-specific ambience and crowd activity once the visual foundation holds.

**Acceptance gates**

| Gate | Proposed evidence and target |
| --- | --- |
| Coverage | Every pilot frontage/door/vacancy recorded in correct order; publish verified/provisional/unknown counts; no undocumented gaps. |
| Geometry | At least 20 independent check points; provisional median horizontal error ≤0.5 m and p95 ≤1 m. Key surveyed doorway/curb offsets within 0.2 m. Report reference uncertainty; tighten hero geometry based on visible mismatch. |
| Visual match | Twelve matched cameras spanning walking/driving heights, with lens/pose/light recorded; hold out a quarter from authoring. Compare silhouette, bay spacing, signs, surface scale and occlusion, not just a subjective beauty score. |
| Motion | Continuous drive, turn, park, exit, walk past glass, and return. Reject floating contact, conspicuous reflection sliding, unstable wires/signs, popping LODs and repetitive foreground animation. |
| Gameplay | Original and Wharf routes, race progress, legal graph connectivity, turning clearance, pedestrian crossings, car entry/exit, camera collision, ramps and deck boundaries. |
| Package | Wharf-specific geometry, textures, five static light layers, probe/solar fields and reflection assets present and current; district identity and bake hashes logged. |
| Device | Three repeatable uncaptured runs on named minimum and target phones; a sustained 20-minute run per shipping quality mode. Record presented-frame pacing, CPU/GPU timing, internal resolution, memory, streaming stalls and thermal state. |

Aim for p95 presented frame intervals within 33.3 ms at 30 fps (16.7 ms at 60 fps), with pre-agreed hitch allowances and recorded scene resolution. Do not silently change resolution to claim a pass. The existing reporter’s Quality thresholds (36 ms tick and 27 ms GPU) are a different measure; reconcile them with actual presentation timing. Set memory/package-size ceilings after baseline measurements on the chosen minimum device. Identify the CPU/GPU critical path rather than adding their frame times together.

**Milestones and planning estimate**

These are my initial production allowances, not vendor quotes or measured throughput. Assume 3–5 experienced contributors covering environment art, technical art/lighting, Unreal engineering and capture/QA, with usable field access. Roles can overlap. Calendar durations are not person-days and phases may overlap.

| Milestone | Allowance | Reviewable result / stop condition |
| --- | --- | --- |
| Evidence and baseline | 1–2 weeks | Chosen snapshot/device/scope, source register, survey gaps, camera references, current performance baseline. |
| Unreal Wharf integration | 2–4 weeks | Drive and walk the existing Wharf geometry in a packaged build with correct district assets. No Harbor reflection contamination. |
| One finished corner | 4–6 weeks | Bakery/crab-sign-facing frontage and water view compared with references, in motion, on the target device. Reassess visual feasibility here. |
| Complete two-block pilot | 4–8 weeks | Every frontage addressed, street/lagoon detail, stable gameplay and sustained performance. |

Use approximately 3–5 months as a first planning envelope for a serious two-block pilot with that small team, subject to survey and quality iteration. The full Ghirardelli-to-Pier-39 district could require roughly 9–18+ months with a similarly capable dedicated team; uncertainty is high until the storefront count and pilot throughput exist. A solo effort will be substantially slower. Extensive enterable interiors, advanced crowd overhaul and dynamic weather are additional work.

Estimate money after staffing and asset counts are known: total loaded person-months × agreed rates, plus capture/equipment, licensed assets, outsourcing and a 25–40% contingency allowance. Do not invent a dollar budget from an uncounted district. Record hours per unique storefront, landmark, repeated bay, intersection and finished block in the pilot, then replace these rough ranges with a bottom-up estimate.

The next concrete deliverable should be one matched real photograph, its accurately aligned graybox, and a short packaged Unreal drive-and-walk sequence through that corner. Expand only after that corner passes geographic, visual and device checks.

**Questions that change the plan**

Which iPhone/iPad is the minimum device, and is 30 fps acceptable for the highest visual quality? Is a high-end desktop version also important? Is the two-block pilot acceptable before the complete waterfront? What team, budget and timeline are available? Can we perform or commission local photography? Should the world reproduce present-day December 2026, an earlier recognizable Wharf, or another date? Are accurate real signs required? Which interiors, if any, need to be enterable? How much authentic traffic/access behavior should free driving preserve?
