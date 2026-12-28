#!/usr/bin/env python3
"""
RhythmGame (UE 5.9) - Audio BPM & 7-Beat Chart Draft Generator
==============================================================
Usage:
    python beat_analyzer.py <path_to_audio.wav_or_mp3> [--song-id 02_MySong] [--title "My Song"] [--bpm 124] [--offset 0.0]

What it does:
1. Detects (or accepts manual override for) BPM, FirstBeatOffsetSec, and audio duration.
2. Detects strong musical onset peaks and maps them onto the beat grid.
3. Back-calculates 7-beat phrases (startBeat = hitBeat - 6.0 / speedMult) for both:
   - chart_easy.json (1.0x steady taps, gentle holds, occasional single-slot 'X' mask)
   - chart_hard.json (1.0x/2.0x/4.0x speed-ups, alternating 'X' masks, fast holds)
4. Writes meta.json + chart_easy.json + chart_hard.json into the audio file's folder
   (or CustomSongs/<songId>/).
"""

import argparse
import json
import math
import os
import struct
import subprocess
import tempfile
import wave
from pathlib import Path


def decode_to_mono_wav_samples(audio_path: Path):
    """Return (samples_float_list, sample_rate, duration_sec)."""
    ext = audio_path.suffix.lower()
    wav_path = audio_path
    temp_wav = None

    if ext != ".wav":
        # Try librosa first, then ffmpeg fallback
        try:
            import librosa  # type: ignore
            y, sr = librosa.load(str(audio_path), sr=22050, mono=True)
            return y.tolist(), int(sr), float(len(y)) / float(sr)
        except Exception:
            pass

        tmp = tempfile.NamedTemporaryFile(suffix=".wav", delete=False)
        tmp.close()
        temp_wav = Path(tmp.name)
        try:
            subprocess.run(
                ["ffmpeg", "-y", "-i", str(audio_path), "-ac", "1", "-ar", "22050", "-f", "wav", str(temp_wav)],
                check=True,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            wav_path = temp_wav
        except Exception as exc:
            if temp_wav.exists():
                temp_wav.unlink(missing_ok=True)
            raise RuntimeError(
                f"Cannot decode '{audio_path.name}' without librosa or ffmpeg installed. "
                f"Either pass --bpm & --duration manually, convert to .wav, or install librosa/ffmpeg. ({exc})"
            )

    try:
        with wave.open(str(wav_path), "rb") as wf:
            n_channels = wf.getnchannels()
            sampwidth = wf.getsampwidth()
            sr = wf.getframerate()
            n_frames = wf.getnframes()
            raw = wf.readframes(n_frames)

        if sampwidth != 2:
            raise RuntimeError(f"Expected 16-bit PCM WAV, got {sampwidth * 8}-bit")

        total_samples = n_frames * n_channels
        ints = struct.unpack(f"<{total_samples}h", raw)
        if n_channels == 1:
            samples = [v / 32768.0 for v in ints]
        else:
            samples = [
                sum(ints[i + c] for c in range(n_channels)) / (n_channels * 32768.0)
                for i in range(0, total_samples, n_channels)
            ]
        return samples, sr, float(n_frames) / float(sr)
    finally:
        if temp_wav and temp_wav.exists():
            temp_wav.unlink(missing_ok=True)


def analyze_bpm_and_offset(samples, sr: int, bpm_min: float = 85.0, bpm_max: float = 175.0):
    """Lightweight pure-Python energy-flux onset envelope + tempo autocorrelation."""
    hop = max(1, sr // 100)  # 10 ms per frame -> 100 Hz onset envelope
    frame_rate = sr / float(hop)

    energies = []
    for i in range(0, len(samples) - hop, hop):
        chunk = samples[i : i + hop]
        rms = math.sqrt(sum(s * s for s in chunk) / float(hop))
        energies.append(rms)

    # Half-wave rectified first-order difference (onset flux)
    flux = [0.0]
    for i in range(1, len(energies)):
        flux.append(max(0.0, energies[i] - energies[i - 1]))

    # Normalize flux
    peak = max(flux) if flux else 1.0
    if peak > 1e-6:
        flux = [v / peak for v in flux]

    # Estimate BPM via autocorrelation over [bpm_min, bpm_max]
    best_bpm = 120.0
    best_score = -1.0
    max_frames = min(len(flux), int(frame_rate * 90))  # analyze up to first 90s for speed
    f_slice = flux[:max_frames]

    bpm = bpm_min
    while bpm <= bpm_max:
        lag = int(round((60.0 / bpm) * frame_rate))
        if lag > 0 and lag < len(f_slice):
            score = sum(f_slice[i] * f_slice[i - lag] for i in range(lag, len(f_slice)))
            # Mild preference toward pop/funk sweet spot (110..140 BPM)
            prior = 1.0 + 0.08 * math.exp(-((bpm - 124.0) / 28.0) ** 2)
            score *= prior
            if score > best_score:
                best_score = score
                best_bpm = bpm
        bpm += 0.5

    # Find best phase offset within one beat period
    beat_sec = 60.0 / best_bpm
    best_offset = 0.0
    best_phase_score = -1.0
    steps = 50
    for k in range(steps):
        cand_offset = (k / float(steps)) * beat_sec
        phase_score = 0.0
        b = 0
        while True:
            idx = int(round((cand_offset + b * beat_sec) * frame_rate))
            if idx >= len(f_slice):
                break
            # Small ±1 frame window
            lo = max(0, idx - 1)
            hi = min(len(f_slice), idx + 2)
            phase_score += max(f_slice[lo:hi])
            b += 1
        if phase_score > best_phase_score:
            best_phase_score = phase_score
            best_offset = cand_offset

    return round(best_bpm, 1), round(best_offset, 3), energies, frame_rate


def build_draft_phrases(bpm: float, duration_sec: float, first_offset: float, energies, frame_rate: float, hard: bool):
    """Build musical 7-beat phrases aligned to 4-beat bars with dynamic energy detection."""
    beat_sec = 60.0 / bpm
    total_beats = int(max(16, (duration_sec - first_offset) / beat_sec))

    # Measure energy per 4-beat bar to classify sections (intro / verse / chorus / bridge)
    bar_energies = []
    for bar in range(0, total_beats // 4):
        t0 = first_offset + bar * 4 * beat_sec
        t1 = t0 + 4 * beat_sec
        i0 = max(0, int(t0 * frame_rate))
        i1 = min(len(energies), int(t1 * frame_rate)) if energies else 0
        bar_e = (sum(energies[i0:i1]) / max(1, i1 - i0)) if i1 > i0 else 0.5
        bar_energies.append(bar_e)

    avg_e = (sum(bar_energies) / len(bar_energies)) if bar_energies else 0.5

    phrases = []
    phrase_id = 1
    next_min_start_beat = 4.0
    prev_speed = 1.0

    # Walk candidate strong downbeats (every 4 or 8 beats depending on difficulty & intensity)
    hit_beat = 12.0
    while hit_beat < total_beats - 4:
        bar_idx = min(len(bar_energies) - 1, max(0, int(hit_beat // 4))) if bar_energies else 0
        energy_ratio = (bar_energies[bar_idx] / max(1e-5, avg_e)) if bar_energies else 1.0

        # Choose speed multiplier from section intensity
        if hard:
            speed = 2.0 if energy_ratio >= 1.15 else 1.0
            if energy_ratio >= 1.45 and (phrase_id % 4 == 0):
                speed = 4.0
        else:
            speed = 2.0 if (energy_ratio >= 1.35 and hit_beat > total_beats * 0.45) else 1.0

        start_beat = round(hit_beat - 6.0 / speed, 3)
        if start_beat < next_min_start_beat:
            hit_beat += 2.0
            continue

        is_hold = (energy_ratio >= 1.12 and phrase_id % (4 if hard else 5) == 0)
        hold_beats = (2.0 if speed >= 2.0 else 2.0) if is_hold else 0.0

        # Choose mask template
        slot_mask = [1, 1, 1, 1, 1, 1]
        if not is_hold:
            if hard and phrase_id % 3 == 0:
                slot_mask = [1, 0, 1, 0, 1, 0]
            elif hard and phrase_id % 5 == 0:
                slot_mask = [1, 1, 1, 0, 0, 0]
            elif (not hard) and phrase_id % 4 == 0:
                slot_mask = [1, 1, 0, 1, 1, 1]

        warning = ""
        warning_lead = 2.0
        if is_hold:
            warning = "! 长按! 进度条充满就松手!"
            warning_lead = 2.0
        elif speed > prev_speed:
            warning = "! 即将加速"
            warning_lead = 3.0

        phrases.append(
            {
                "id": phrase_id,
                "startBeat": start_beat,
                "speedMult": speed,
                "type": "Hold" if is_hold else "Tap",
                "holdBeats": hold_beats,
                "slotMask": slot_mask,
                "dynamicMaskChanges": [],
                "warningText": warning,
                "warningLeadBeats": warning_lead,
            }
        )

        end_beat = hit_beat + (hold_beats / speed if is_hold else 0.0)
        next_min_start_beat = end_beat + (1.0 if hard else 2.0)
        prev_speed = speed
        phrase_id += 1
        hit_beat = end_beat + (4.0 if (hard and speed >= 2.0) else 8.0)

    return phrases


def main():
    parser = argparse.ArgumentParser(description="Analyze audio BPM/offset and generate UE 5.9 RhythmGame draft charts.")
    parser.add_argument("audio", help="Path to .mp3 or .wav audio file")
    parser.add_argument("--song-id", default="", help="Folder / songId (default: audio parent folder name)")
    parser.add_argument("--title", default="", help="Display song title")
    parser.add_argument("--artist", default="Custom Artist", help="Artist name")
    parser.add_argument("--bpm", type=float, default=0.0, help="Manual BPM override (0 = auto-detect)")
    parser.add_argument("--offset", type=float, default=-1.0, help="Manual firstBeatOffsetSec override (<0 = auto)")
    parser.add_argument("--duration", type=float, default=0.0, help="Manual duration override in seconds")
    args = parser.parse_args()

    audio_path = Path(args.audio).resolve()
    out_dir = audio_path.parent
    song_id = args.song_id or out_dir.name
    title = args.title or audio_path.stem

    energies = []
    frame_rate = 100.0
    if args.bpm > 0 and args.duration > 0 and args.offset >= 0:
        bpm = args.bpm
        offset = args.offset
        duration_sec = args.duration
    else:
        print(f"[beat_analyzer] Decoding {audio_path} ...")
        samples, sr, duration_sec = decode_to_mono_wav_samples(audio_path)
        auto_bpm, auto_offset, energies, frame_rate = analyze_bpm_and_offset(samples, sr)
        bpm = args.bpm if args.bpm > 0 else auto_bpm
        offset = args.offset if args.offset >= 0 else auto_offset
        if args.duration > 0:
            duration_sec = args.duration

    print(f"[beat_analyzer] Detected BPM={bpm}, FirstBeatOffset={offset:.3f}s, Duration={duration_sec:.2f}s")

    meta = {
        "songId": song_id,
        "title": title,
        "artist": args.artist,
        "audioFile": audio_path.name,
        "coverFile": "cover.png",
        "bpm": bpm,
        "durationSec": round(duration_sec, 2),
        "easyStars": 2,
        "hardStars": 5,
    }
    (out_dir / "meta.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")

    for hard in (False, True):
        phrases = build_draft_phrases(bpm, duration_sec, offset, energies, frame_rate, hard=hard)
        chart = {
            "version": "1.0",
            "songId": song_id,
            "difficulty": "Hard" if hard else "Easy",
            "stars": 5 if hard else 2,
            "bpm": bpm,
            "firstBeatOffsetSec": offset,
            "perfectWindowMs": 75.0 if hard else 95.0,
            "bpmChanges": [{"beat": 0.0, "bpm": bpm}],
            "phrases": phrases,
        }
        fname = "chart_hard.json" if hard else "chart_easy.json"
        (out_dir / fname).write_text(json.dumps(chart, ensure_ascii=False, indent=2), encoding="utf-8")
        print(f"[beat_analyzer] Wrote {out_dir / fname} ({len(phrases)} phrases)")


if __name__ == "__main__":
    main()
