# Breakwater — an open-world driving game for iPhone

**Feasibility and build plan · December 12, 2026 · Working title**

**First decision.** Build a single waterfront intersection that looks convincing at walking speed and feels good at 45 mph. Spend the first two weeks proving this on an iPhone 18 Pro. Expand to a playable district only after the car, camera and lighting work together. A small map cuts the cost of creating streets. The hardest frame still contains a car, animated people, reflections, traffic and a view across the bay.

## The first playable minute

You step out of a hillside film lab carrying the last reel for an outdoor screening. A low sun breaks through the mist. Down the hill, a ferry crosses the gap between two warehouses. Your coupe is parked against the curb. Open the door, climb in, start the engine and pull into a gap in traffic. At the crest, the camera settles as the suspension unloads and the harbor comes into view.

The boulevard is fast but has lights. A narrow service road cuts under the tracks and rejoins by the pier. Brake on wet concrete, park, walk the reel to the projection booth and watch the screen light up. Then stay in the district, retry for a cleaner run or drive the other route. Score time and smoothness separately so driving well matters. Keep the first run untimed until the player starts the car.

**Scope for one polished playable demo**

| Element | First proof | Complete demo |
| --- | --- | --- |
| Streets | One finished 100–150 m stretch, an intersection and a rough return loop | About 600 × 400 m or 0.24 km², 6–8 irregular blocks, two routes and a roughly 1.5 km circuit |
| Player | One driveable coupe with chase camera and touch controls | One animated driver, walking, running, door and seat transitions, free roam |
| Street life | One moving traffic car, one crossing pedestrian, parked cars | Start with 6 moving cars and 10 pedestrians nearby, tune from measurements |
| Light | Fixed late sun after rain | Same light throughout, sea haze, animated water, shop lights and a passing ferry |
| Activity | Repeatable drive with a reset button | One replayable 3–5 minute delivery with checkpoints, recovery and local bests |

The waterfront, rail cutting and steep grade form natural boundaries. Use bends and buildings to hide transitions. Distant skyline and boats provide depth without simulating another neighborhood. Defer interiors beyond the booth, multiplayer, dynamic weather, a continuous day cycle, large crowds and vehicle destruction.

## Engine decision

| Candidate | What matters here | Decision |
| --- | --- | --- |
| Unity 6.7 LTS, C#, URP, Metal | iOS support, integrated MetalFX Spatial and Temporal, scriptable editor and command-line tests. HDRP does not support iOS. [1–4] | **Start here.** Pin an exact editor patch and packages after an iPhone smoke test. |
| Unreal Engine, Mobile Forward | Strong scene authoring. Epic’s standard mobile paths omit Nanite, Lumen and hardware ray tracing. [5] | Viable if we acquire an outstanding Unreal-specific environment or have strong Unreal experience. Evaluate on the same phone and route before switching. |
| Native Swift and Metal | Direct GPU control, plus the work of integrating animation, physics, scene authoring, asset import and profiling tools. | Keep native code for specific gaps such as thermal telemetry. |

The development Mac has an M4, 16 GB memory, Xcode 27.2 and the iOS 27.2 SDK. Unity was absent from Applications at inspection. **Aim for 80–120 GB free before bringing in the full art kit**, a working allowance for editor modules, source art, imported copies, lighting data, Xcode builds and caches. Measure actual usage after the first export. No cleanup is needed for planning. The earlier starter archive was unavailable for inspection. Review its contents and licenses before reusing anything. No milestone relies on it.

## How to get the look

1. **Compose three views first.** At eye level by the car, check door seams, the curb, contact shadows and scale. Behind the car, check paint reflections and road grain in motion. At the hilltop, check the skyline silhouette, layered haze and readable road. Capture all three from gameplay on the phone with repeatable camera markers.
2. **Spend detail where the camera lives.** Use one unbranded coupe with a proper cabin, separate wheels, working lights, door pivots and a fitted driver. Use one compatible modular street kit. Give the nearest storefronts recessed windows, awnings, custom signage and visible interiors behind glass. Reuse facade pieces with distinct ground floors.
3. **Light one exceptional moment.** Bake indirect lighting for the static street, use light probes on moving objects, a single shadowed sun nearby and localized reflection probes for the bodywork. Vary roughness in tire tracks, patched asphalt and shallow puddles. Keep most pavement matte. Try one reduced-resolution reflection effect only if probe transitions fail a moving camera test and GPU time allows.
4. **Make distance inexpensive.** Prepare three mesh detail levels, simplified collisions and compressed ASTC textures. Start with 2K textures for close assets and smaller shared sets for props. Use instancing on repeated objects. Keep the first street resident. Add asynchronous loading by block only if memory measurements justify it, preloading in the direction of travel.
5. **Build a coherent art library.** Start with Poly Haven materials and skies [9], placeholder humanoid motion from Mixamo [10] and original or licensed models. Track the source, terms, receipt, scale and import settings per asset. Verify the car rig and URP compatibility before paying for a pack. Use custom animation for the door, steering and foot placement.

## How to get the feel

- **Car.** Use a fixed 60 Hz physics step as the first experiment. Interpolate the body for display. Tune suspension travel, damping, grip, weight transfer, brake bias and speed-sensitive steering on a slalom, a hill crest and a hard stop. Record speed, stopping distance and slip. Adjust one variable per run. Check reverse, curb impacts and recovery after flipping.
- **Camera and input.** In landscape, put continuous steering under the left thumb and analog throttle and brake under the right. Support simultaneous steering and braking, drag to look and an optional controller. Use a collision-aware spring camera with speed-based look-ahead. Keep the horizon stable. Check the driver can see the next turn with both thumbs down.
- **On foot.** Use acceleration, turning animations, stride matching and foot placement on slopes. Align the hand, door and seat to authored anchors. Test curbside, downhill and blocked-door exits. Choose another safe exit or keep the driver seated if both sides are blocked.
- **Street life and sound.** Drive traffic on lanes with explicit intersection reservations. Pedestrians follow sidewalks and cross at designated points. Simulate nearby actors at full fidelity and update distant traffic less often. Layer engine load and RPM, wet tire noise, suspension, harbor ambience and subtle haptics. Let the sound change inside the car and under the rail bridge.

## Performance contract

Apple lists a seven-core A20 Pro GPU and hardware ray tracing. In GSMArena’s iPhone 18 Pro tests, Assassin’s Creed Mirage sustained its 30 fps cap on high, while maximum ray tracing in Control dropped below 30. These are useful reference points for an initial target. All figures below are proposed tests for Breakwater. [6–8]

| Check | Starting target and response |
| --- | --- |
| Frame pacing | 30 rendered fps, 33.3 ms budget. Aim for p95 GPU ≤ 27 ms and p95 CPU critical path ≤ 25 ms. These stages overlap. Measure presented frames separately. |
| Resolution | Compare 60%, 67% and 75% of each screen dimension. At 67%, roughly 1,757 × 808 on a 2,622 × 1,206 display, about 45% of native pixels. Composite the HUD at display resolution. |
| Upscaling | Compare MetalFX Temporal against Spatial on the identical route. For Temporal, use one Universal Renderer camera with post-processing on, MSAA off, camera stacking off and Allow Dynamic Resolution off. Switch URP Render Scale presets. Inspect wires, spinning wheels, tail lights and newly exposed scenery. [2–3] |
| Stability | After warm-up, aim for fewer than one frame above 50 ms per minute, no recurring hitch at a particular corner and no increasing memory trend over repeated laps. Log memory warnings and thermal state. |
| Upgrade path | If the final five minutes hold the target, try 40 fps with a 25 ms budget. Retain the better-looking stable preset. Keep ray tracing outside the baseline. |

**Repeatable test.** On the unplugged phone, log build ID, OS, settings, battery, brightness and starting thermal state. Use an optimized build with a fixed traffic seed. Run 20 minutes of hill descents, quick camera pans, congested turns, braking, parking and exits. Compare minutes 2–5 with 16–20. Save a frame-time histogram, worst hitches, peak memory and thermal transitions. Diagnose problems with Metal HUD and Instruments, then confirm in a clean run without screen recording. Run a separate hands-on pass for steering latency and comfort.

If GPU-bound, lower render scale first, then reflection cost and shadow distance. If CPU-bound, inspect traffic, physics and animation update time. If only one corner stutters, check first-use shaders, allocations and loading before reducing visual settings. If the late run slows down, lower sustained workload and repeat from a comparable starting temperature.

## Delivery sequence and cost

Planning estimate for one experienced developer using coding assistance, working roughly 20 focused hours per week and adapting existing art. Re-estimate after week two. Custom production art or extensive animation work can extend this substantially.

| Time | Output | Gate before expanding |
| --- | --- | --- |
| First 1–2 sessions | Install the editor with iOS support, initialize Git and large-file handling, export a small URP scene via Xcode, enable touch and performance logging | Launch twice on the phone, verify orientation, safe areas and repeatable builds |
| Weeks 1–2 | One finished street, basic handling, chase camera, first uphill and downhill lap, moving traffic and a crossing pedestrian | Compare three gameplay views and the 20-minute test. Rework this street if motion or lighting falls short |
| Weeks 3–4 | Character movement, entry and exit, tuned car, collision recovery and synchronized audio | Complete ten walk–drive–park–exit cycles on slopes and tight curbs without getting stuck |
| Weeks 5–8 | Remaining blocks, alternative route, traffic rules, pedestrians, delivery state and restart | Both routes work on touch. Missed turns, collisions and retries never require restarting the app |
| Weeks 9–12 | Art and audio pass, motion cleanup, memory and heat tuning, regression tests | Complete three runs on each route and pass the sustained performance test with final art |

**Working budget.** Target $0 incremental spend for the first build using existing hardware, free assets and Unity Personal if eligible. Set aside an optional $150–500 for the demo’s car, street kit, sound and animation after verifying representative samples. This is a spending estimate, excluding labor, bespoke commissions and storage. Personal Team signing allows on-device testing with seven-day provisioning. Apple’s $99/year program is relevant when sharing via TestFlight. [11–13]

**Coding workflow.** Have the coding agent create a repeatable test scene from editable prefabs, input bindings, telemetry CSV export, tests and an iOS build command. Keep vehicle parameters in a tuning asset. Separate player state, vehicle control, traffic, mission logic and presentation. Protect hand-placed scenery from scene regeneration. Run edit-mode tests for route and mission state, then play-mode tests for transitions and recovery. Review short on-device clips after each change. Human attention goes to composition, motion, audio, steering and whether the street feels alive.

**First deliverable to judge:** one uncut phone recording of the car pulling away, cresting the hill, braking for a pedestrian and parking beside the pier, paired with the warm-device performance report.

## Research links

1. [Unity 6.7 LTS release and CLI](https://unity.com/blog/unity-6.7-lts-is-now-available)
2. [Unity URP upscalers and platform support](https://docs.unity.com/en-us/engine/6000.7/manual/cameras/urp/change-resolution-scale-urp/upscaling-introduction)
3. [Unity temporal upscaler requirements](https://docs.unity.com/en-us/engine/6000.7/manual/cameras/urp/change-resolution-scale-urp/upscaling-requirements)
4. [Unity render pipeline comparison](https://docs.unity.com/en-us/engine/6000.7/manual/render-pipelines/choose-a-render-pipeline/feature-comparison) and [iOS build workflow](https://docs.unity.com/en-us/engine/6000.7/manual/platform-specific/iphone/ios-introducing/how-unity-builds-ios-applications)
5. [Epic mobile renderer feature matrix](https://dev.epicgames.com/documentation/unreal-engine/rendering-features-reference)
6. [Apple iPhone 18 Pro technical specifications](https://support.apple.com/en-la/148590)
7. [GSMArena game testing on iPhone 15 Pro and 18 Pro](https://www.gsmarena.com/gaming_performance_evolution_iphone_15_pro_to_iphone_18_pro-news-75486.php)
8. [Apple on sustained performance, resolution and thermal testing](https://developer.apple.com/videos/play/meet-with-apple/242/)
9. [Poly Haven asset license](https://polyhaven.com/license)
10. [Adobe Mixamo FAQ](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html)
11. [Unity Personal eligibility](https://unity.com/products/unity-personal)
12. [Apple Personal Team provisioning limits](https://developer.apple.com/help/account/basics/about-your-developer-account)
13. [Apple Developer Program and TestFlight](https://developer.apple.com/programs/whats-included/)
