# Sunward

[![A masked guardian flies from a river city to the sun.](media/sunward.jpg)](media/sunward.mp4)

**[Watch the 48-second film](https://raw.githubusercontent.com/Toltecs101/agent-films/main/films/sunward/media/sunward.mp4)** · [Download the MP4](media/sunward.mp4) · [Production prompt](prompt.md) · [Source code](src/) · [One still per second](media/contact-sheet.jpg)

A winged guardian rekindles an eclipsed star and carries it back to the city. Look closely at the last few seconds. The fingers keep moving after the star has settled into the breastplate.

## How this started

[The Pilot by Rez](https://github.com/RezAIT00/agent-demos/tree/main/prompts/the-pilot) uses a continuous camera move to reveal successively larger machines. Sunward turns that idea around. The largest object in the sky has to become small enough to hold.

The starting request was a superhero film inspired by that prompt. The [7,190-word brief](prompt.md) expands the concept into a reusable production prompt. It was written alongside the build. The source captures the implementation and the adjustments made during review. The film was built with Codex using a native C++ renderer, Python audio synthesis and FFmpeg.

| Time | Watch for | How it works |
| --- | --- | --- |
| 00–07 s | The two wings opening against the skyline | Each wing has 12 primary feathers, 10 secondaries and 8 coverts. Each feather bends along a curve in [vfx.h](src/vfx.h). |
| 07–17 s | Towers giving way to weather, then coastline | [direction.h](src/direction.h) moves the view between city and planet coordinates through the cloud banks in [clouds.h](src/clouds.h). |
| 17–33 s | Fire spreading across the black disc from below | [sun.h](src/sun.h) builds the corona and ignition front. The currents start at the hands in [hero.h](src/hero.h). |
| 33–41 s | The fingers crossing the edge of the tiny star | The arms and light share a moving target. [shade.h](src/shade.h) compares depths to determine what sits in front. |
| 41–48 s | The first pose coming back into view | The last source frame returns to phase zero. The score wraps the reverb across the loop. |

The cape uses delayed waves, so the cloth can sometimes intersect the suit. The planet, travel speeds and compression of the star are artistic choices. All models, procedural textures, effects and synthesized sounds were created for this film.

## Render one frame

On a Linux machine with Bash, a recent GCC with OpenMP, FFmpeg and FFprobe, run these commands from the repository root. An x86-64 processor with AVX2 is recommended. The compiler uses GCC vector extensions and targets the local CPU.

```bash
cd films/sunward/src
bash prepare.sh
./movie 1080 26.9 eclipse.ppm
ffmpeg -y -v error -i eclipse.ppm eclipse.png
```

This produces the wings and eclipse at 26.9 seconds. Try 0 for the helmet portrait or 35.8 for the capture. The arguments are width in pixels, elapsed seconds and the output filename. Use a width divisible by four. The preparation script builds the planet and sky in separate processes to match the original render.

## Rebuild the complete film

Start in the same `films/sunward/src` directory. You can skip the still render above. The full build generates missing maps, the renderer and the soundtrack. Use Python 3 with virtual environment support and an FFmpeg build with libx264 and AAC. Allow at least 4 GB of RAM and 2 GB of free disk.

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
bash deliver.sh
```

The master is `Sunward.mp4` at 1080 × 1350 and 60 fps. The second file, `Sunward-Mobile.mp4`, is 720 × 900 at 30 fps. The [copy in this repository](media/sunward.mp4) is a further compressed 30 fps version for quick viewing. The build generates every frame and the stereo mix locally.

The build reuses completed four-second chunks in `renders/`. After changing the source, recompile with `bash compile.sh` and move any affected chunks out of that folder. For a clean build, work in a fresh checkout. If changing the atlas or sky, also regenerate `globe.dat` or `sky.bin`. After editing the music, run `python3 score.py` again before running the delivery script. Keep a copy of any previous output you want to retain.

## Check the result

From the same source folder, run

```bash
python3 audit.py
bash reproducibility.sh
```

The audit decodes the original-size master and writes a contact sheet, full-size stills, color samples and luminance data into `review/`. The repeatability test renders four timestamps twice in different orders. Compare with [the original hashes](notes/hash.txt) on the same hardware and compiler. Results can vary across CPU instruction sets, software versions and codecs. The verification build used GCC 14.2, Python 3.12, FFmpeg 7.1.6, NumPy 2.3.5, SciPy 1.17.0 and Matplotlib 3.10.8.

The 2,880-frame master was rendered at 1620 × 2025 and filtered down to 1080 × 1350. It passed 480 color checks. The [loop comparison](media/loop.jpg) shows the first frame, the final frame and the difference amplified eight times. The mean channel difference after encoding was 2.69 out of 255.

The A–D–E motif moves from piano to horns to a glass-like sound. [The score notes](notes/SCORE.md) explain the timing and the circular reverb. The original master measured −14.1 LUFS integrated and −1.8 dBTP. These measurements refer to the master.

[Color and brightness plot](notes/colour-and-luma.png) · [Render measurements](notes/statistics.json) · [Audio measurements](notes/audio.json)
