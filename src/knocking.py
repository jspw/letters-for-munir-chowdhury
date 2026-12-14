"""Arrange individual door knocks from the Mac's iMovie sound effects."""

import array
import subprocess
import sys
import wave
from pathlib import Path

RATE = 48000
ANIMATION_SECONDS = 19
TOTAL_SECONDS = ANIMATION_SECONDS + 1
LOOP_SECONDS = 8
DEFAULT_KNOCK = Path("/Applications/iMovie.app/Contents/Resources/iMovie Sound Effects/Door Knock.mp3")
CUTS = [0.015, 0.208, 0.398, 0.59, 0.788, 1.008, 1.36]
# Start in seconds, source impact, gain, playback speed.
KNOCKS = [
    (0.46, 0, 0.78, 0.92),
    (0.805, 1, 0.78, 0.93),

    (3.04, 2, 0.89, 0.91),
    (3.335, 3, 0.83, 0.925),
    (3.66, 4, 0.90, 0.91),

    (6.43, 1, 0.97, 0.90),
    (6.72, 4, 1.00, 0.915),
    (7.07, 5, 1.00, 0.90),
]


def read_effect(path):
    if not path.is_file():
        sys.exit(f"Missing iMovie effect at {path}. Set KNOCK_FILE to the location of Door Knock.mp3.")
    samples = subprocess.check_output([
        "ffmpeg", "-v", "error", "-i", str(path), "-ac", "2",
        "-ar", str(RATE), "-f", "f32le", "-"
    ])
    return array.array("f", samples)


def mix_knocks(source):
    tracks = [[0.0] * (TOTAL_SECONDS * RATE) for _ in range(2)]
    events = [(time + offset, index, gain, pitch)
              for offset in range(0, ANIMATION_SECONDS, LOOP_SECONDS)
              for time, index, gain, pitch in KNOCKS
              if time + offset < ANIMATION_SECONDS - 0.5]
    for time, index, gain, pitch in events:
        start = round((time - 0.014) * RATE)
        offset = round(CUTS[index] * RATE)
        frames = round((CUTS[index + 1] - CUTS[index]) * RATE / pitch) - 2
        for j in range(frames):
            position = offset + j * pitch
            left = int(position)
            fraction = position - left
            envelope = min(1, j / 240, (frames - 1 - j) / 850)
            for channel in range(2):
                i = 2 * left + channel
                sample = source[i] * (1 - fraction) + source[i + 2] * fraction
                tracks[channel][start + j] += gain * sample * envelope
    return tracks


def add_reflections(track, channel):
    dry = track.copy()
    delays = [
        (0.014 + 0.002 * channel, 0.109),
        (0.031 - 0.003 * channel, 0.073),
        (0.048 + 0.005 * channel, 0.052),
        (0.069 - 0.006 * channel, 0.034),
        (0.095, 0.024),
        (0.119 + 0.004 * channel, 0.013),
    ]
    for delay, gain in delays:
        lag = round(delay * RATE)
        for i, sample in enumerate(dry[:ANIMATION_SECONDS * RATE - lag]):
            if sample:
                track[i + lag] += gain * sample


if __name__ == "__main__":
    source = read_effect(Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_KNOCK)
    tracks = mix_knocks(source)
    for channel, track in enumerate(tracks):
        add_reflections(track, channel)
    scale = 0.82 / max(max(map(abs, track)) for track in tracks)
    pcm = array.array("h", (round(s * scale * 32767) for pair in zip(*tracks) for s in pair))
    with wave.open("work/door-mix.wav", "wb") as output:
        output.setparams((2, 2, RATE, TOTAL_SECONDS * RATE, "NONE", "NONE"))
        output.writeframes(pcm.tobytes())
