"""Generate bilingual broadcast voice clips with fal ElevenLabs TTS."""
import argparse, csv, io, json, os, struct, sys, time, wave
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

sys.path.insert(0, os.path.dirname(__file__))
from _log import log_use

MODEL = "fal-ai/elevenlabs/tts/multilingual-v2"
REPORTER_VOICES = {
    "reporter.1": "Rachel", "reporter.2": "Sarah", "reporter.3": "Charlie",
    "reporter.4": "Laura", "reporter.5": "George", "reporter.6": "Jessica",
    "reporter.7": "Brian",
}
STUDIO_ANCHOR_VOICE = "Daniel"
PRICE_PER_1000_CHARS = 0.10
ROOT = Path(__file__).resolve().parent.parent

EXPERT_VOICES = ["Bill", "George", "Callum", "Alice", "Matilda", "Will"]
STREET_VOICES = ["Liam", "Charlotte", "River", "Chris", "Eric", "Lily", "Roger", "Aria", "Will", "Matilda", "Callum", "Sarah"]
STREET_REPORTER_VOICE = "Aria"

def voice_for(key):
    """Different speakers must sound different: experts, passers-by and the street reporter get their own stock voices."""
    parts = key.split(".")
    if parts[0] == "expert" and len(parts) == 3 and parts[1].isdigit():
        return EXPERT_VOICES[(int(parts[1]) - 1) % len(EXPERT_VOICES)]
    if parts[0] == "street" and len(parts) == 2 and parts[1].isdigit():
        return STREET_VOICES[(int(parts[1]) - 1) % len(STREET_VOICES)]
    if key.startswith("reporter.ask."):
        return STREET_REPORTER_VOICE
    return REPORTER_VOICES.get(key.split(".intro")[0], STUDIO_ANCHOR_VOICE)

def api(url, key, method="GET", payload=None):
    data = None if payload is None else json.dumps(payload).encode()
    req = Request(url, data=data, method=method, headers={"Authorization": f"Key {key}", "Content-Type": "application/json"})
    with urlopen(req, timeout=120) as response:
        return json.loads(response.read().decode())

def rows():
    sources = [ROOT / "Content/_Game/Data/Text/Reporter.csv", ROOT / "Content/_Game/Data/Text/Anchor.csv", ROOT / "Content/_Game/Data/Text/Studio.csv", ROOT / "Content/_Game/Data/Text/Events.csv"]
    for path in sources:
        with path.open(encoding="utf-8-sig", newline="") as handle:
            for row in csv.DictReader(handle):
                key = row.get("Key", "")
                if key.endswith((".name", ".title")) or not row.get("en") or not row.get("es"):
                    continue
                if path.name == "Events.csv" and not key.endswith(".anchor"):
                    continue
                yield key, row["en"], row["es"]

def wav_bytes(data):
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        return None
    with wave.open(io.BytesIO(data)) as source:
        samples = source.readframes(source.getnframes())
        channels, width, rate = source.getnchannels(), source.getsampwidth(), source.getframerate()
    if width != 2:
        return None
    if channels > 1:
        values = struct.unpack("<%dh" % (len(samples) // 2), samples)
        samples = struct.pack("<%dh" % (len(values) // channels), *[sum(values[i:i+channels]) // channels for i in range(0, len(values), channels)])
    if rate != 44100:
        return None
    output = io.BytesIO()
    with wave.open(output, "wb") as target:
        target.setnchannels(1); target.setsampwidth(2); target.setframerate(44100); target.writeframes(samples)
    return output.getvalue()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--dry", action="store_true"); parser.add_argument("--force", action="store_true")
    parser.add_argument("--only"); parser.add_argument("--lang", choices=("en", "es")); parser.add_argument("--max-chars", type=int, default=9000)
    args = parser.parse_args()
    out_dir = ROOT / "RawAssets/fal_audio/voice"; out_dir.mkdir(parents=True, exist_ok=True)
    jobs, total = [], 0
    for key, en, es in rows():
        voice = voice_for(key)
        for lang, text in (("en", en), ("es", es)):
            if args.lang and lang != args.lang or args.only and args.only not in key:
                continue
            filename = f"voice_{lang}_{key.replace('.', '_')}.wav"
            path = out_dir / filename
            if path.exists() and not args.force:
                print(f"skip {path} (exists)"); continue
            total += len(text)
            jobs.append((key, lang, text, voice, path))
    if total > args.max_chars:
        raise SystemExit(f"Aborted: {total} characters exceeds --max-chars {args.max_chars}")
    print(f"voice files: {len(jobs)}; characters: {total}; estimated cost: ${total * PRICE_PER_1000_CHARS / 1000:.2f}")
    for key, lang, text, voice, path in jobs:
        print(f"{path} | {len(text)} chars | {lang} | {voice}")
    if args.dry: return
    key = os.getenv("FAL_KEY", "")
    if not key: raise SystemExit("FAL_KEY is not set")
    pending = {}
    for item in jobs:
        row_key, lang, text, voice, path = item
        q = api(f"https://queue.fal.run/{MODEL}", key, "POST", {"text": text, "voice": voice, "stability": 0.45, "similarity_boost": 0.75, "style": 0.15, "speed": 1.0, "language_code": lang})
        pending[q.get("request_id", path.name)] = (item, q)
        print("queued", path)
    while pending:
        for job_id, (item, q) in list(pending.items()):
            status = api(q["status_url"], key)
            if status.get("status") in ("FAILED", "CANCELED"):
                print("FAILED", item[4], status); del pending[job_id]; continue
            if status.get("status") != "COMPLETED": continue
            try:
                result = api(q["response_url"], key); audio_url = result["audio"]["url"]
            except HTTPError as e:
                print("FAILED", item[4].name, e.code, e.read()[:300]); del pending[job_id]; continue
            with urlopen(Request(audio_url), timeout=120) as response: data = response.read()
            wav = wav_bytes(data)
            if wav is None:
                mp3 = item[4].with_suffix(".mp3"); mp3.write_bytes(data)
                print(f"WROTE MP3 {mp3}; external MP3-to-WAV conversion required")
                log_use(ROOT, "fal", f"tts ({MODEL}) {item[0]} {item[1]} voice={item[3]}", str(mp3.relative_to(ROOT)))
            else:
                item[4].write_bytes(wav); print("wrote", item[4])
                log_use(ROOT, "fal", f"tts ({MODEL}) {item[0]} {item[1]} voice={item[3]}", str(item[4].relative_to(ROOT)))
            del pending[job_id]
        if pending: time.sleep(2)

if __name__ == "__main__": main()
