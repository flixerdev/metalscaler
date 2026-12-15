#!/usr/bin/env python3
"""Local, standard-library diagnostics for MetalScaler test sessions."""
import argparse
import collections
import datetime as dt
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import time
import uuid

STATE = Path(os.environ.get("MSTRACE_HOME", Path.home() / ".local/state/mstrace")).expanduser()
ACTIVE = STATE / "active.json"
SCRIPT = Path(__file__).resolve()
LOG_NAMES = re.compile(r"(reshade|ngx|nvapi|dxmt|d3dmetal|crossover|wine|fex|metalscaler).*(\.log|\.txt)$", re.I)
CAPTURE_NAMES = (".gputrace", ".rdc", ".wpix", ".pix3", ".mtltrace")
SKIP = {"steamapps", "htmlcache", "cache", "caches", "node_modules", ".git", "shadercache", "shadercache2", "webcache", "leveldb"}
SEVERITY = ("error", "warning", "info", "debug")
COMPONENTS = ("reshade", "ngx", "nvapi", "dxmt", "d3dmetal", "crossover", "wine", "metalscaler", "other")


def now():
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds")


def write_json(path, obj):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_text(json.dumps(obj, indent=2, sort_keys=True) + "\n")
    os.replace(tmp, path)


def read_json(path, default=None):
    try:
        return json.loads(path.read_text())
    except (OSError, ValueError):
        return default


def roots(extra=()):
    home = Path.home()
    candidates = [home / "Library/Application Support/CrossOver/Bottles", home / "Library/Logs/CrossOver", home / ".local/share/bottles"]
    candidates += [Path(x).expanduser() for x in extra]
    seen = set()
    for path in candidates:
        try:
            path = path.resolve()
        except OSError:
            continue
        if path.is_dir() and path not in seen:
            seen.add(path)
            yield path


def component(value):
    s = str(value).lower()
    for name in COMPONENTS[:-1]:
        if name in s:
            return name
    if "d3dm" in s or "metal" in s:
        return "d3dmetal"
    return "other"


def discover(extra=()):
    found = {}
    captures = {}
    for root in roots(extra):
        for base, dirs, files in os.walk(root, followlinks=False):
            basepath = Path(base)
            depth = len(basepath.relative_to(root).parts)
            if depth >= 11:
                dirs[:] = []
            else:
                dirs[:] = [d for d in dirs if d.lower() not in SKIP and (not d.startswith(".") or Path(d).suffix.lower() in CAPTURE_NAMES)]
            if basepath.suffix.lower() in CAPTURE_NAMES:
                captures[str(basepath)] = {"path": str(basepath), "size": None}
                dirs[:] = []
                continue
            for name in files:
                p = basepath / name
                if LOG_NAMES.search(name) or name.lower() == "reshade.log":
                    found[str(p)] = p
                elif p.suffix.lower() in CAPTURE_NAMES:
                    try:
                        size = p.stat().st_size
                    except OSError:
                        size = None
                    captures[str(p)] = {"path": str(p), "size": size}
    return list(found.values()), list(captures.values())


def redact(s):
    s = re.sub(r"(?i)(authorization|api[_-]?key|token|password|secret|cookie)\s*[:=]\s*[^\s,;]+", r"\1=[redacted]", s)
    s = re.sub(r"(?i)(username|user|account|steamid|userid|serial|license)\s*[:=]\s*[^\s,;]+", r"\1=[redacted]", s)
    s = re.sub(r"(?i)bearer\s+\S+", "Bearer [redacted]", s)
    s = re.sub(r"\b(?:\d{1,3}\.){3}\d{1,3}\b", "[ip]", s)
    s = re.sub(r"https?://\S+", "[url]", s)
    s = re.sub(r"[\w.+-]+@[\w.-]+\.[A-Za-z]{2,}", "[email]", s)
    s = re.sub(r"(?:/Users/|/home/)[^/\\\s]+", "[home]", s)
    s = re.sub(r"(?i)C:\\\\users\\\\[^\\\s]+", r"C:\\users\\[user]", s)
    s = re.sub(r"(?i)(?:[A-Z]:\\|/Volumes/)[^\s\"']+", "[path]", s)
    return s[:360]


def grouped_message(s):
    s = re.sub(r"^\d{2}:\d{2}:\d{2}(?::\d+)?\s*(?:\[\s*\d+\])?\s*", "", s)
    s = re.sub(r"^\d{4}-\d{2}-\d{2}[T ]\d{2}:\d{2}:\d{2}(?:\.\d+)?\s*", "", s)
    s = re.sub(r"\b0x[0-9a-fA-F]{12,}\b", "[address]", s)
    return s


def classify(line, source):
    s = line.lower()
    comp = component(line) if any(x in s for x in COMPONENTS[:-1]) else component(source.name)
    explicit = re.search(r"\|\s*(ERROR|WARN|INFO|DEBUG)\s*\|", line, re.I)
    if explicit:
        level = {"warn": "warning"}.get(explicit.group(1).lower(), explicit.group(1).lower())
    elif re.search(r"(?i)\b(error|fatal|failed|exception|crash|err:)\b", line):
        level = "error"
    elif re.search(r"(?i)\b(warn(?:ing)?|unsupported|deprecated)\b|\|\s*WARN\s*\|", line):
        level = "warning"
    elif re.search(r"(?i)\b(debug|trace:)\b", line):
        level = "debug"
    else:
        level = "info"
    kind = "message"
    if re.search(r"(?i)\b(?:loaded|loading)\b.*\.(?:dll|so|dylib)\b", line):
        kind = "dll"
    elif re.search(r"(?i)\b(?:NVSDK_NGX_Result|NGX[_ ](?:result|return)|ngx.*(?:result|returned))\b", line):
        kind = "ngx_result"
    code = None
    if kind == "ngx_result":
        match = re.search(r"(?i:result|return(?:ed)?)\s*[:=]\s*(0x[0-9a-fA-F]+|-?\d+)|0x[0-9a-fA-F]{4,8}", line)
        if match:
            code = match.group(1) or match.group(0)
    return comp, level, kind, code


def session_dir(sid):
    if sid:
        p = STATE / "sessions" / sid
        if not p.is_dir():
            raise SystemExit("Session not found: " + sid)
        return p
    active = read_json(ACTIVE, {})
    if active.get("session"):
        return STATE / "sessions" / active["session"]
    sessions = sorted((STATE / "sessions").glob("*")) if (STATE / "sessions").exists() else []
    if not sessions:
        raise SystemExit("No sessions. Run: mstrace start")
    return sessions[-1]


def alive(pid):
    if not pid:
        return False
    try:
        os.kill(int(pid), 0)
        return True
    except (OSError, ValueError):
        return False


def record(args):
    folder = session_dir(args.session)
    manifest_path = folder / "manifest.json"
    manifest = read_json(manifest_path, {})
    offsets = {p: int(n) for p, n in manifest.get("starting_offsets", {}).items()}
    files = {}
    captures = {}
    running = True

    def finish(_sig, _frame):
        nonlocal running
        running = False

    signal.signal(signal.SIGTERM, finish)
    signal.signal(signal.SIGINT, finish)
    last_discovery = float("-inf")
    with (folder / "events.jsonl").open("a", encoding="utf-8") as events:
        while running:
            if time.monotonic() - last_discovery > 15:
                paths, cap_list = discover(manifest.get("roots", []))
                for p in paths:
                    key = str(p)
                    if key not in files:
                        files[key] = {"path": p, "offset": offsets.get(key, 0), "partial": b"", "id": str(len(files) + 1)}
                for cap in cap_list:
                    captures[cap["path"]] = cap
                last_discovery = time.monotonic()
            for item in list(files.values()):
                p = item["path"]
                try:
                    size = p.stat().st_size
                    if size < item["offset"]:
                        item["offset"] = 0
                        item["partial"] = b""
                    if size == item["offset"]:
                        continue
                    with p.open("rb") as src:
                        src.seek(item["offset"])
                        data = src.read(min(size - item["offset"], 1024 * 1024))
                    item["offset"] += len(data)
                except OSError:
                    continue
                raw = folder / "raw" / (item["id"] + ".log")
                raw.parent.mkdir(exist_ok=True)
                with raw.open("ab") as out:
                    out.write(data)
                combined = item["partial"] + data
                parts = combined.split(b"\n")
                item["partial"] = parts.pop()
                for part in parts:
                    line = part.decode("utf-8", "replace").rstrip("\r")
                    comp, level, kind, code = classify(line, p)
                    event = {"at": now(), "source": item["id"], "component": comp, "severity": level, "kind": kind, "message": redact(line)}
                    if code:
                        event["code"] = code
                    if kind == "dll":
                        names = re.findall(r"(?i)[\w.-]+\.(?:dll|so|dylib)\b", line)
                        if names:
                            event["dll"] = names[-1].lower()
                    events.write(json.dumps(event, ensure_ascii=False) + "\n")
                events.flush()
            time.sleep(0.5)
    manifest["ended_at"] = now()
    manifest["sources"] = [{"id": v["id"], "path": str(v["path"]), "raw": "raw/" + v["id"] + ".log"} for v in files.values()]
    manifest["captures"] = list(captures.values())
    write_json(manifest_path, manifest)
    active = read_json(ACTIVE, {})
    if active.get("session") == args.session:
        ACTIVE.unlink(missing_ok=True)


def start(args):
    existing = read_json(ACTIVE, {})
    if alive(existing.get("pid")):
        raise SystemExit("Session already active: " + existing["session"])
    STATE.mkdir(parents=True, exist_ok=True)
    os.chmod(STATE, 0o700)
    sid = dt.datetime.now().strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:6]
    folder = STATE / "sessions" / sid
    folder.mkdir(parents=True, mode=0o700)
    paths, captures = discover(args.root)
    config = {"backend": args.backend, "dlss": args.dlss, "bottle": args.bottle, "label": args.label, "notes": args.note}
    manifest = {"session": sid, "started_at": now(), "config": config, "roots": args.root, "starting_offsets": {str(p): 0 if args.from_start else p.stat().st_size for p in paths}, "captures_at_start": captures}
    write_json(folder / "manifest.json", manifest)
    (folder / "events.jsonl").touch()
    proc = subprocess.Popen([sys.executable, str(SCRIPT), "_record", "--session", sid], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=(folder / "monitor.log").open("ab"), start_new_session=True)
    write_json(ACTIVE, {"session": sid, "pid": proc.pid})
    print(sid)
    print("Monitoring", len(paths), "log(s); raw data:", folder)


def stop(_args):
    active = read_json(ACTIVE, {})
    if not alive(active.get("pid")):
        raise SystemExit("No active session")
    os.kill(active["pid"], signal.SIGTERM)
    for _ in range(50):
        if not alive(active["pid"]) or not ACTIVE.exists():
            break
        time.sleep(0.1)
    print("Stopped", active["session"])


def status(_args):
    active = read_json(ACTIVE, {})
    if not alive(active.get("pid")):
        print("No active session")
        return
    folder = session_dir(active["session"])
    m = read_json(folder / "manifest.json", {})
    count = sum(1 for _ in (folder / "events.jsonl").open())
    print(active["session"], "running; started", m.get("started_at"), "events", count)


def events_for(folder, args):
    path = folder / "events.jsonl"
    if not path.exists():
        return
    with path.open(encoding="utf-8") as f:
        for line in f:
            try:
                event = json.loads(line)
            except ValueError:
                continue
            if args.component and event["component"] != args.component:
                continue
            if getattr(args, "severity", None) and event["severity"] != args.severity:
                continue
            yield event


def summary(args):
    folder = session_dir(args.session)
    manifest = read_json(folder / "manifest.json", {})
    print("Session:", folder.name)
    print("Started:", manifest.get("started_at"), "Ended:", manifest.get("ended_at", "running"))
    cfg = manifest.get("config", {})
    print("Configuration: backend=%s DLSS=%s" % (cfg.get("backend") or "unspecified", cfg.get("dlss") or "unspecified"))
    total = 0
    severities = collections.Counter()
    components = collections.Counter()
    dlls = collections.Counter()
    codes = collections.Counter()
    problems = collections.Counter()
    for e in events_for(folder, args):
        total += 1
        severities[e["severity"]] += 1
        components[e["component"]] += 1
        if e["kind"] == "dll":
            if e.get("dll"):
                dlls[e["dll"]] += 1
        if e.get("code"):
            codes[e["code"]] += 1
        if e["severity"] in ("error", "warning"):
            problems[(e["severity"], e["component"], grouped_message(e["message"]))] += 1
    print("Events:", total, "by severity:", dict(severities))
    print("Components:", dict(components))
    print("Loaded libraries:", ", ".join("%s×%d" % (k, n) for k, n in dlls.most_common(12)) or "none observed")
    print("NGX return codes:", ", ".join("%s×%d" % (k, n) for k, n in codes.most_common(12)) or "none observed")
    print("Warnings/errors (duplicates grouped):")
    for (level, comp, msg), n in problems.most_common(args.limit):
        print("  %s %s ×%d: %s" % (level, comp, n, msg))
    if not problems:
        print("  none")
    print("GPU captures:", len(manifest.get("captures", manifest.get("captures_at_start", []))))
    print("Complete local records: local mstrace state / sessions /", folder.name)


def errors(args):
    folder = session_dir(args.session)
    groups = collections.Counter((e["severity"], e["component"], grouped_message(e["message"])) for e in events_for(folder, args) if e["severity"] in ("error", "warning"))
    for (level, comp, msg), n in groups.most_common(args.limit):
        print("%s %s ×%d: %s" % (level, comp, n, msg))
    if not groups:
        print("No warnings or errors recorded")


def live(args):
    folder = session_dir(args.session)
    path = folder / "events.jsonl"
    with path.open(encoding="utf-8") as f:
        if not args.from_start:
            f.seek(0, os.SEEK_END)
        while True:
            line = f.readline()
            if line:
                try:
                    e = json.loads(line)
                except ValueError:
                    continue
                if args.component and e["component"] != args.component:
                    continue
                if args.severity and e["severity"] != args.severity:
                    continue
                print("%s %-9s %-8s %s" % (e["at"], e["component"], e["severity"], e["message"]), flush=True)
            elif args.follow and alive(read_json(ACTIVE, {}).get("pid")):
                time.sleep(0.5)
            else:
                break


def doctor(args):
    print("Python:", sys.version.split()[0], "(standard library only)")
    print("State:", STATE)
    print("Discovery roots:", len(list(roots(args.root))))
    paths, captures = discover(args.root)
    print("Relevant logs:", len(paths), "by component:", dict(collections.Counter(component(p.name) for p in paths)))
    print("GPU captures:", len(captures))
    print("Active monitor:", "yes" if alive(read_json(ACTIVE, {}).get("pid")) else "no")


def main():
    parser = argparse.ArgumentParser(prog="mstrace", description="Local MetalScaler log capture and concise summaries")
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("start")
    p.add_argument("--root", action="append", default=[], help="Extra directory to discover (repeatable)")
    p.add_argument("--label")
    p.add_argument("--bottle")
    p.add_argument("--backend", choices=("d3dmetal", "dxmt", "other"))
    p.add_argument("--dlss", choices=("on", "off", "unknown"))
    p.add_argument("--note")
    p.add_argument("--from-start", action="store_true", help="Include existing log content")
    sub.add_parser("stop")
    sub.add_parser("status")
    for command in ("summary", "errors", "live"):
        p = sub.add_parser(command)
        p.add_argument("--session", help="Session ID; defaults to active or latest")
        p.add_argument("--component", choices=COMPONENTS)
        p.add_argument("--severity", choices=SEVERITY)
        if command in ("summary", "errors"):
            p.add_argument("--limit", type=int, default=12)
        else:
            p.add_argument("--from-start", action="store_true")
            p.add_argument("--once", dest="follow", action="store_false", help="Print available events and exit")
            p.set_defaults(follow=True)
    p = sub.add_parser("doctor")
    p.add_argument("--root", action="append", default=[])
    p = sub.add_parser("_record", help=argparse.SUPPRESS)
    p.add_argument("--session", required=True)
    args = parser.parse_args()
    {"start": start, "stop": stop, "status": status, "summary": summary, "errors": errors, "live": live, "doctor": doctor, "_record": record}[args.command](args)


if __name__ == "__main__":
    main()
