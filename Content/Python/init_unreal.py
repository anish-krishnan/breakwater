"""Create the game materials on first open through Epic's project browser."""
from pathlib import Path
import runpy
import time
import unreal

# Keep a readable rest mesh for localized deformation in cooked builds.
for key in ("SM_SportsCar", "SM_SportsCar_Glass"):
    mesh = unreal.EditorAssetLibrary.load_asset("/Game/Vehicles/SportsCar/" + key)
    if mesh and not mesh.get_editor_property("allow_cpu_access"):
        mesh.set_editor_property("allow_cpu_access", True)
        if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
            unreal.log_error("Unable to enable deformation for " + key)

runpy.run_path(str(Path(__file__).with_name("crowd_material.py")))

if any(not unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/" + name)
       for name in ("M_Quay", "M_Asphalt", "M_Tide", "M_Contact", "M_Dust", "M_Plaster", "M_Glazing", "M_Twilight")):
    runpy.run_path(str(Path(__file__).with_name("build_material.py")))

runpy.run_path(str(Path(__file__).with_name("scenery.py")))
runpy.run_path(str(Path(__file__).with_name("vehicle.py")))

# Optional one-shot viewport smoke test for launches through Epic.
def start_viewport_test():
    marker = Path(__file__).resolve().parents[2] / "Saved" / "PlayOnce"
    if not marker.is_file():
        return
    marker.unlink()
    elapsed = 0.0
    stop = marker.with_name("StopAfterCaptureOnce")
    capture = marker.with_name("CaptureOnce").is_file()
    timed = marker.with_name("TimedDriveOnce")
    timing = timed.is_file() and not capture
    if capture and timed.is_file():
        timed.unlink()
    walk = marker.with_name("WalkOnce").is_file() and not (capture or timing)
    encounter = marker.with_name("EncounterOnce").is_file() and not capture
    bounded = timing or (stop.is_file() and (capture or walk or encounter))
    if stop.is_file():
        stop.unlink()
    last = marker.with_name("Chase-24.png" if marker.with_name("InteractionsOnce").exists() else "Room-5.png")
    if walk:
        last = marker.with_name("Footlight-136.png" if marker.with_name("ShadowOnce").is_file() else "Walk-347.png")
    if encounter:
        last = marker.with_name("Encounter-395.png")
    recording = encounter or walk or marker.with_name("MotionOnce").is_file()
    if recording and not (walk or encounter):
        selected = marker.with_name("MotionOnce").read_text().strip()
        single = selected.partition("-")[0] in {str(n) for n in range(19, 25)}
        last = marker.with_name("LastTake.txt" if single else "Motion-24-240.png")
    previous = last.stat().st_mtime_ns if last.exists() else None

    def begin_play(delta):
        nonlocal elapsed
        elapsed += delta
        if elapsed < 3.0:
            return
        unreal.unregister_slate_post_tick_callback(handle)
        level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if not level.is_in_play_in_editor():
            unreal.log("Breakwater: starting viewport smoke test")
            level.editor_request_begin_play()
            if bounded:
                # Only stop the PIE session we requested. Leave the editor open
                # and never save or discard editor changes on behalf of the user.
                start = time.monotonic()
                completed = None
                running = False

                def finish_capture(_delta):
                    nonlocal completed, running
                    now = time.monotonic()
                    if not level.is_in_play_in_editor():
                        if running or now - start > 45:
                            unreal.unregister_slate_post_tick_callback(watcher)
                        return
                    if timing:
                        if not running:
                            running = True
                            completed = now
                        if now - completed >= 42:
                            unreal.unregister_slate_post_tick_callback(watcher)
                            unreal.log("Breakwater: ending timed drive")
                            level.editor_request_end_play()
                        return
                    running = True
                    if completed is None and last.is_file() and last.stat().st_mtime_ns != previous:
                        completed = now
                    if (completed is not None and now - completed >= 12) or now - start >= (360 if recording else 180):
                        unreal.unregister_slate_post_tick_callback(watcher)
                        unreal.log("Breakwater: ending capture" if completed else "Breakwater: capture timed out")
                        level.editor_request_end_play()

                watcher = unreal.register_slate_post_tick_callback(finish_capture)

    handle = unreal.register_slate_post_tick_callback(begin_play)


start_viewport_test()
