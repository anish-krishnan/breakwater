# Breakwater

Breakwater is an open-world driving game for iPhone built with Unreal Engine 5.9. We precompute how light interacts with the waterfront, then let the phone work out what changes as you drive.

## Fisherman’s Wharf

Start with `./Scripts/unreal.sh`. You face west on Jefferson Street opposite
Boudin. Turn left at Taylor to reach Beach, or continue past the plaza and
turn at Jones. Follow Beach east, turn at Mason and return on Jefferson.
Stop and press **E** or tap **Exit Car** to walk. Press **C** or tap
**Eyes** to see the streets at eye level. Press **C** again or tap **Follow**
to switch back to the chase camera. The Wharf buildings are
exterior sets. The two-block district is a playable reconstruction in progress.

[Map, sources, capture commands and accuracy limits](WHARF.md) ·
[Build and controls](DEVELOPMENT.md). Use `./Scripts/unreal.sh harbor` to
play the original Harbor.

## Reflections that follow the car

Storefronts slide across the hood as you turn. We capture the street from 128 points along the route, then blend the two nearest views in the [car paint](Content/Python/vehicle.py) and [wet asphalt](Content/Python/runoff.py) shaders. Both adjust for perspective as you steer. The coupe adds the two nearest vehicles as moving silhouettes in the paint and glass. Puddles also pick up two nearby vehicles and one pedestrian from their live positions, down to brake lights and foot placement.

## Moving through light and shade

An [offline baker](Scripts/ActorLight.inl) traces 48 rays at each of 193,563 points, then stores just three bytes of RGB lighting per point. The entire grid takes less than 570 KiB. The phone [blends eight neighboring samples](Source/Breakwater/LightProbes.h) so a pedestrian picks up warm light from a shop window as they walk past.

The [camera](Source/Breakwater/Optics.h) uses a depth map baked from the sun’s point of view to adjust glare behind buildings and palm leaves. Sixteen depth comparisons replace a per-frame visibility pass.

## One texture for skin, hair and cloth

The [close-up shader](Content/Python/crowd_material.py) reads four channels from a single 512 × 512 texture. Red carries fabric weave, green carries hair ridges, and blue and alpha encode the slopes of skin pores. Most pedestrians skip this extra texture sample.

## Keeping the HUD sharp

Quality mode targets 30 fps at 80–100% scene scale. Fast targets 60 fps at 65–90%. Every five seconds the phone checks frame times and thermal pressure and [adjusts the 3D scene](Source/Breakwater/PhoneQuality.h) while the HUD stays at display resolution.

[Build instructions, controls, tests and asset credits](DEVELOPMENT.md)
