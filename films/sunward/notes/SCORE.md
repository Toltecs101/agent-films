# Sunward — score and sound

From the [source folder](../src/), run `python3 score.py` with NumPy, SciPy, Matplotlib and FFmpeg available. The
script writes a 48-second, 48 kHz, two-channel floating-point master. The
musical and physical sounds all come from oscillators, filtered seeded noise,
resonances and synthetic room responses. There are no recorded samples.

## Listening guide

Listen for the first three notes, A–D–E. They move by a fourth and then a
step. The piano plays them over D minor, the horns repeat them at liftoff
and the glass voice answers the piano once the star fits in two hands. The
little upward step feels unstable at first. At 36 seconds the same E lands on
the major seventh of F, where it can float in the string harmony.

| Seconds | Cue |
| --- | --- |
| 0–7.5 | An uneven pair of heart sounds, hammer noise on the piano, four wing sweeps and little electrical ticks. |
| 7.5–15 | The theme moves to horns with upper strings an octave above it. A low drum marks the five-beat phrases while air crosses the stereo field. |
| 15–20 | The rapid bow strokes stop. The choir opens its vowel as the planet appears. A low falling tone anticipates the eclipse. |
| 20–25.5 | The drum strokes double in density. A rising harmonic and a short dip in level clear space before the impact. |
| 25.5–33 | Several drum sizes, a downward pitch sweep and a broad B-flat chord enter together. The melody reaches a high D before the drum pattern drops out. |
| 33–36 | A falling chain of glass notes, three pairs of heart sounds and an intake of air shrink the soundstage. |
| 36–48 | The opening phrase returns over F major. The higher voices recede while the low pulse and the sparks lead into the opening. |

## Loop and measurement

Events wrap on a circle of 2,304,000 samples. Two synthetic rooms run by
circular convolution, so the final decay is already present under the first
note. The gain followers also look across the loop boundary. A loop does
not need identical adjacent samples. Compare the absolute difference at the
join with the 99th percentile of adjacent differences in [audio.json](audio.json).

The generated `audio_report/score.png` shows the mono waveform, momentary and short-term loudness and
a logarithmic spectrogram. Vertical rules mark the main events. The lower
edge of the plot is 40 Hz. In `audio.json`, the octave levels integrate both
channels' mean power between the band centre divided and multiplied by the
square root of two. The FFmpeg logs measure the uncompressed master.

Two separate runs produced identical bytes on this machine. To check a
rebuild from that same source folder, use `sha256sum -c ../notes/score.sha256`.
Floating-point results can differ across library versions and processors.
An AAC-LC test at 320 kb/s decoded to the same 2,304,000 stereo sample pairs
and measured −14.1 LUFS with a true peak of −1.8 dBTP. The largest channel
step across the AAC seam was 0.0191, below the 99th percentile of adjacent
steps (0.0377). Checks covered waveform, spectrum, loudness and timing.

![Waveform, loudness and spectrogram of the 48-second score](score.jpg)
