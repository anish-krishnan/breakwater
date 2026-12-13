# Breakwater

Breakwater is an open-world driving game for iPhone built with Unreal Engine 5.9. We precompute how light interacts with the waterfront, then let the phone work out what changes as you drive.

## Reflections that follow the car

Storefronts slide across the hood as you turn. We capture the street from 128 points along the route, then blend the two nearest views in the [car paint](Content/Python/vehicle.py) and [wet asphalt](Content/Python/runoff.py) shaders. Both adjust for perspective as you steer. The tradeoff is that passing traffic never appears in these baked reflections.

## Moving through light and shade

An [offline baker](Scripts/ActorLight.inl) traces 48 rays at each of 193,563 points, then stores just three bytes of RGB lighting per point. The entire grid takes less than 570 KiB. The phone [blends eight neighboring samples](Source/Breakwater/LightProbes.h) so a pedestrian picks up warm light from a shop window as they walk past.

## One texture for skin, hair and cloth

The [close-up shader](Content/Python/crowd_material.py) reads four channels from a single 512 × 512 texture. Red carries fabric weave, green carries hair ridges, and blue and alpha encode the slopes of skin pores. Most pedestrians skip this extra texture sample.

## Keeping the HUD sharp

Quality mode targets 30 fps at 100% scene scale. Fast mode targets 60 fps and [adjusts the 3D scene](Source/Breakwater/PhoneQuality.h) between 65% and 90% while the HUD stays at display resolution. The phone checks frame times every five seconds. Two slow intervals lower resolution and three fast ones raise it. A single hitch won’t trigger a change.

[Build instructions, controls, tests and asset credits](DEVELOPMENT.md)
