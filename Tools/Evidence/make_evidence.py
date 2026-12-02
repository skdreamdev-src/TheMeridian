"""Turns an evidence capture (RunAutoplay.ps1 -Capture <dir>) into Docs/Evidence/ for the repository:

    python -I Tools/Evidence/make_evidence.py <capture dir> <autoplay report json> [<output dir, default Docs/Evidence>]

- stills/*.jpg      the screenshots the autoplay took at its key steps (UI included), 1280 wide
- video/*.mp4       one clip per recorded sequence (8 frames per game second), plus highlights.mp4 (all of them)
- previews/*.gif    a 12-second, 480-wide preview of each clip, small enough to show inline on GitHub
- README.md         the gallery, with each still captioned by the autoplay step it shows

Needs ffmpeg on PATH. Every file is generated from the capture; nothing is edited by hand.
"""
import json
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

CLIPS = {
    "01_swimming": ("Swimming (Deep Blue)", "The diver kicks off the settlement floor (Jump), rises and swims in through the doorway of a ruin chamber no diver in boots can reach."),
    "02_submersible": ("The submersible, on vehicle assist", "Vehicle assist flies the piloted submersible down the pressure canyon, between the walls and past the rock shelf, and docks at the observatory airlock."),
    "03_train": ("Driving the Last Train", "Full power into the 30 km/h curve over the ice: Mara warns about the limit, the wheels slip and the emergency brake stops the train. Nothing worse happens."),
    "04_real_gravity": ("Real gravity (the Turning Room)", "The floor plate turns the Wayfinder's own gravity: the view rolls over, they fall to the ceiling, walk it upside down over the pit and drop onto the far floor."),
    "05_house_pursuit": ("The House pursuit", "Seen in the family wing, the presence gives chase (reduced intensity: slower); the escape is back through the hidden doorway into the library."),
    "06_guardian_chase": ("The guardian chase (Primeval)", "Seen from fourteen metres, the tyrannosaur charges; the escape is the two-metre rock gap, too narrow for it."),
}


def run(args):
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    capture = Path(sys.argv[1])
    report = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
    out = Path(sys.argv[3]) if len(sys.argv) > 3 else Path(__file__).resolve().parents[2] / "Docs" / "Evidence"
    for sub in ("stills", "video", "previews"):
        folder = out / sub
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)

    stills = []
    for entry in report.get("captures", []):
        source = Path(entry["file"])
        if not source.exists():
            print("missing still:", source)
            continue
        target = out / "stills" / (source.stem + ".jpg")
        run(["ffmpeg", "-y", "-i", str(source), "-vf", "scale=1280:-2", "-q:v", "4", str(target)])
        stills.append((target.name, entry["step"]))

    clips = []
    video_root = capture / "video"
    for folder in sorted(p for p in video_root.iterdir() if p.is_dir()) if video_root.exists() else []:
        frames = sorted(folder.glob("frame_*.png"))
        if len(frames) < 8:
            print("too few frames:", folder.name, len(frames))
            continue
        mp4 = out / "video" / (folder.name + ".mp4")
        run(["ffmpeg", "-y", "-framerate", "8", "-i", str(folder / "frame_%05d.png"), "-vf", "scale=1280:-2,format=yuv420p",
             "-c:v", "libx264", "-preset", "veryfast", "-crf", "26", "-movflags", "+faststart", str(mp4)])
        start = max(0, len(frames) - 96)  # the last 12 s: where each sequence pays off
        gif = out / "previews" / (folder.name + ".gif")
        run(["ffmpeg", "-y", "-framerate", "8", "-start_number", str(start), "-i", str(folder / "frame_%05d.png"),
             "-vf", "scale=480:-2:flags=lanczos,split[a][b];[a]palettegen=max_colors=96[p];[b][p]paletteuse=dither=bayer:bayer_scale=4",
             "-frames:v", "96", str(gif)])
        clips.append((folder.name, len(frames)))

    if clips:
        listing = out / "video" / "concat.txt"
        listing.write_text("".join(f"file '{name}.mp4'\n" for name, _ in clips), encoding="utf-8")
        run(["ffmpeg", "-y", "-f", "concat", "-safe", "0", "-i", str(listing), "-c", "copy", str(out / "video" / "highlights.mp4")])
        listing.unlink()

    passed = report.get("stepsPassed")
    total = report.get("stepsTotal")
    lines = [
        "# Evidence: the game, rendered",
        "",
        f"Captured {datetime.now(timezone.utc).strftime('%Y-%m-%d')} by the full-campaign autoplay on the **packaged Windows Development build**, with rendering on "
        f"(`Tools/Build/RunAutoplay.ps1 -GameExe ... -Capture ...`): **{passed}/{total} steps passed** in this run. "
        "The autoplay plays the real game: the same character, controls, collision, quests and saves a player uses.",
        "",
        "**Read this first:**",
        "- **What it is:** graybox. The levels are blockout geometry (boxes, cylinders, cones) with flat colours. "
        "The only real art is the first original Blender prop (the Meridian gate ring) and one CC0 asset.",
        "- **How it was rendered:** an Intel UHD 630 (integrated graphics) over Remote Desktop, at the engine's default settings. "
        "The engine fell back to DirectX 11 (SM5), so there is no Lumen or virtual shadow maps. "
        "This shows **function and layout, not final visuals or performance.**",
        "- **Video timing:** clips are made from frames taken every 1/8 of a game second, so motion is choppy and timing is game time.",
        "- **Teleports:** where the autoplay jumps the camera between two places, it is moving to the next test point.",
        "",
        "## Video",
        "",
        "All clips joined: [video/highlights.mp4](video/highlights.mp4)",
        "",
    ]
    for name, count in clips:
        title, text = CLIPS.get(name, (name, ""))
        lines += [f"### {title}", "", text, "", f"![{title}](previews/{name}.gif)", "",
                  f"Full clip ({count / 8:.0f} s): [video/{name}.mp4](video/{name}.mp4)", ""]
    lines += ["## Screenshots", "", "Each one is the moment an autoplay step passed. The caption is that step's name in the run report.", ""]
    for file, step in stills:
        lines += [f"**{step}**", "", f"![{step}](stills/{file})", ""]
    (out / "README.md").write_text("\n".join(lines), encoding="utf-8")
    print(f"evidence: {len(stills)} stills, {len(clips)} clips -> {out}")


if __name__ == "__main__":
    main()
