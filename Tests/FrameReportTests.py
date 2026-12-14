"""Exercise the device CSV verifier with synthetic telemetry, including failure cases."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

REPORT = Path(__file__).resolve().parents[1] / "Scripts" / "frame-report.py"


def benchmark(target=30):
    fast = target == 60
    return [dict(mode="replay", seconds=t, fps=target, p95_frame_ms=17 if fast else 33,
                 over_50ms=0, contacts=0, window_seconds=5, window_frames=5*target,
                 window_p95_ms=17 if fast else 33, window_over_50ms=0, target_fps=target,
                 scene_percent=80 if fast else 100, thermal=1, gpu_samples=5*target,
                 gpu_p95_ms=14 if fast else 27, viewport_width=2624, viewport_height=1208,
                 scene_width=2100 if fast else 2624, scene_height=968 if fast else 1208,
                 used_mb=1700, benchmark_seconds=1200) for t in range(5, 1201, 5)]


class FrameReportTests(unittest.TestCase):
    def check(self, rows, expected, target=30, passed=False):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "Replay.csv"
            with path.open("w", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
                writer.writeheader()
                writer.writerows(rows)
            command = [sys.executable, str(REPORT), str(path)]
            if target:
                command += ["--verify", "--target", str(target), "--panel", "1206x2622"]
            result = subprocess.run(command, text=True, capture_output=True)
        output = result.stdout + result.stderr
        self.assertEqual(result.returncode == 0, passed, output)
        self.assertIn(expected, output)
        self.assertNotIn("Traceback", output)
        return output

    def test_sustained_and_partial_tail(self):
        for fps in (30, 60):
            rows = benchmark(fps)
            # Ordinary 5 s windows typically overshoot by a fraction of a tick.
            for index, row in enumerate(rows[:-1], 1):
                row.update(seconds=round(index*5.01, 3), window_seconds=5.01)
            rows[-1].update(window_seconds=2.61, window_frames=78, gpu_samples=78)
            output = self.check(rows, "PASS", fps, True)
            self.assertIn("960–1200 s", output)
            self.assertIn("1700 MiB", output)

    def test_invalid_run(self):
        rows = benchmark()
        self.check(rows[:100], "did not finish")
        self.check(rows[:60] + rows[61:], "missing intervals")
        self.check(rows[:60] + rows, "reset")
        self.check(rows, "target 60", 60)
        for change, expected in [
            (dict(mode="manual"), "only Replay"),
            (dict(target_fps=0), "only Replay"),
            (dict(benchmark_seconds=0), "single"),
            (dict(seconds="nan"), "Invalid telemetry"),
            (dict(gpu_samples=74), "undersampled"),
            (dict(gpu_p95_ms=28), "over budget"),
            (dict(thermal=-1), "thermal"),
            (dict(thermal=2), "thermal"),
            (dict(scene_percent=95), "scale outside"),
            (dict(scene_height=1100), "scene dimensions"),
            (dict(viewport_width=2600), "Viewport"),
            (dict(used_mb=0), "memory"),
            (dict(window_p95_ms=37), "pacing"),
            (dict(window_frames=120, gpu_samples=120), "pacing"),
        ]:
            with self.subTest(change=change):
                self.check(rows[:-2]+[dict(rows[-2], **change), rows[-1]], expected)

    def test_hitches_in_partial_window(self):
        rows = benchmark()
        for row in rows:
            row["benchmark_seconds"] = 1202
        rows.append(dict(rows[-1], window_seconds=2, seconds=1202,
                         window_over_50ms=20, over_50ms=20))
        self.check(rows, "per minute")

    def test_legacy_summary_keeps_sessions_separate(self):
        rows = [{k: v for k, v in list(row.items())[:15]} for row in benchmark()[:6]]
        output = self.check(rows + rows, "Target 30 fps", None, True)
        self.assertEqual(output.count("Target 30 fps over 15.0 s"), 2)
        self.check(rows, "Missing telemetry")
        self.check([dict(r, target_fps=0) for r in rows], "Editor captures", None)


if __name__ == "__main__":
    unittest.main()
