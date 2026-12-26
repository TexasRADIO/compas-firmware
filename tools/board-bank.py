"""Verify retained Studio WAVs and generate a private, lossless flash bank."""
import hashlib
import io
import json
import sys
import struct
import wave
from pathlib import Path
from pack727 import pack_bank

root = Path(__file__).resolve().parents[1]
studio = Path(sys.argv[1])
ledger = json.loads((root / "board/727-sources.json").read_text())
recordings = ledger["recordings"]
reference = json.loads((root / "board/727-levels.json").read_text())
levels = reference["voices"]
reference_maximum = reference["referenceMaxPeak24"]
assert reference_maximum == max(level["peak24"] for level in levels)
assert len(recordings) == len(levels) == 15
# Remove the common lift so the panel still controls the minimum accent lift.
accent_floor = min(level["accented"]["peak24"] / level["peak24"] for level in levels)
accent_gains = [
    round(level["accented"]["peak24"] / level["peak24"] / accent_floor * 4096)
    for level in levels
]
assert min(accent_gains) == 4096 and max(accent_gains) * 127 + 2048 < 256 * 4096
folder = root / "build/board"
folder.mkdir(parents=True, exist_ok=True)
samples = bytearray()
clips = []
entries = []
for entry, level, accent_gain in zip(recordings, levels, accent_gains):
    assert entry["sampleId"] == level["sampleId"]
    raw = (studio / "public/bigbeat/audio/collection" / (entry["sampleId"] + ".wav")).read_bytes()
    assert hashlib.sha256(raw).hexdigest() == entry["processedSha256"], entry["sound"]
    with wave.open(io.BytesIO(raw), "rb") as src:
        assert (src.getnchannels(), src.getsampwidth(), src.getframerate()) == (1, 2, 44100)
        n = src.getnframes()
        pcm = src.readframes(n)
        assert len(pcm) == n * 2
    # Apply common-gain ratios to the retained Studio timbres.
    ratio = level["peak24"] / reference_maximum
    gain = level["gainQ15"]
    assert gain == round(ratio * 32768)
    values=[v[0] for v in struct.iter_unpack("<h",pcm)]
    values=[round(value*gain/32768) for value in values]
    pcm=struct.pack("<%dh" % n, *values)
    peak=max(abs(value[0]) for value in struct.iter_unpack("<h",pcm))
    assert abs(peak - ratio * 8191.75) <= 1.5
    for value in values:
        if not -16384 <= value <= 16383:
            raise ValueError(f'{entry["sound"]}: sample outside packed bank range')
    entries.append({"sound": entry["sound"], "offset": len(samples) // 2, "frames": n,
                    "peak16": peak, "referencePeak24": level["peak24"],
                    "accentReferencePeak24": level["accented"]["peak24"], "accentGainQ12": accent_gain,
                    "pcmSha256": hashlib.sha256(pcm).hexdigest()})
    samples.extend(pcm)
    clips.append(values)
packed, offsets = pack_bank(clips)
for entry, offset, end in zip(entries, offsets, [*offsets[1:], len(packed)]):
    entry["packedOffset"], entry["packedBytes"] = offset, end - offset
(folder / "727.pcm").write_bytes(samples)
(folder / "727.pack").write_bytes(packed)
for filename, offset in (("727.inc", "packedOffset"), ("727-reference.inc", "offset")):
    (folder / filename).write_text(
        "static const Clip clips[] = {\n" +
        "".join("    {%d, %d},\n" % (e[offset], e["frames"]) for e in entries) + "};\n" +
        "static const uint16_t accent_gain_q12[] = {\n    " +
        ", ".join(map(str, accent_gains)) + "\n};\n")
(folder / "727.json").write_text(json.dumps({"bytes":len(samples), "packedBytes":len(packed), "clips":entries,
    "referenceArchiveSha256":reference["archiveSha256"], "pcmSha256":hashlib.sha256(samples).hexdigest()}, indent=2) + "\n")
