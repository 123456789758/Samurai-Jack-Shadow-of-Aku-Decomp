"""Trial builds: compile a unit's source text (not necessarily the file on disk) like ninja does,
and score each function against the original object with objdiff, the progress report's metric.
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
from dataclasses import dataclass
from typing import Dict, List, Optional

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VERSION = "GJCE8P"
WORK = os.path.join(ROOT, "build", "matchkit")
OBJDIFF = os.path.join(ROOT, "build", "tools", "objdiff-cli.exe")
SCORING = "report-generate-1"  # change when the scoring changes: cached sweep rejections expire


@dataclass
class Unit:
    name: str      # e.g. game/unk_800F54D0  (the source path without src/ and extension)
    src: str       # path of the source, relative to ROOT
    compiler: str  # e.g. ProDG\3.9.3
    cflags: str

    @property
    def target_obj(self):
        return os.path.join(ROOT, "build", VERSION, "obj", self.name + ".o")

    @property
    def build_obj(self):
        return os.path.join(ROOT, "build", VERSION, "src", self.name + ".o")


_units: Optional[Dict[str, Unit]] = None


def units() -> Dict[str, Unit]:
    """The NonMatching ProDG units of build.ninja, by name."""
    global _units
    if _units is not None:
        return _units
    text = open(os.path.join(ROOT, "build.ninja"), encoding="utf-8").read().replace("$\n", "")
    out = {}
    for block in re.split(r"\n(?=# )", text):
        m = re.match(r"# (\S+): \S+ \(linked False\)\nbuild (\S+)\.o: prodg\s+(\S+)", block)
        if not m:
            continue
        mv = re.search(r"\n\s+mw_version = (\S+)", block)
        cf = re.search(r"\n\s+cflags = (.*)", block)
        src = m.group(3).replace("\\", "/")
        name = os.path.splitext(src[len("src/"):])[0]
        out[name] = Unit(name, src, mv.group(1), re.sub(r"\s+", " ", cf.group(1)).strip())
    _units = out
    return out


def find_unit(key: str) -> Unit:
    """A unit by name, source path or unique substring."""
    us = units()
    k = key.replace("\\", "/")
    k = re.sub(r"^src/", "", k)
    k = os.path.splitext(k)[0]
    if k in us:
        return us[k]
    cands = [u for n, u in us.items() if k in n]
    if len(cands) == 1:
        return cands[0]
    raise SystemExit("unit not found or ambiguous: %s (%d matches)" % (key, len(cands)))


def compile_text(unit: Unit, text: str, workdir: str) -> Optional[str]:
    """Compiles the text as the unit's source; returns the object path, or None on errors."""
    os.makedirs(workdir, exist_ok=True)
    srcpath = os.path.join(workdir, os.path.basename(unit.src))
    with open(srcpath, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    obj = os.path.join(workdir, "trial.o")
    if os.path.exists(obj):
        os.remove(obj)
    cdir = os.path.join(ROOT, "build", "compilers", unit.compiler)
    env = dict(os.environ, SN_NGC_PATH=cdir)
    srcdir = os.path.dirname(os.path.join(ROOT, unit.src))
    cmd = [os.path.join(cdir, "ngccc.exe")] + unit.cflags.split() + ["-I", srcdir, "-c", srcpath, "-o", obj]
    r = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True)
    if r.returncode or not os.path.exists(obj):
        return None
    # the fixup runs in this process (a Python start per build costs about 20%); it reads the
    # unit from the environment and caches by path, so concurrent builds take turns
    with _fixup_lock:
        fx = _fixup_module()
        for v in vars(fx).values():
            if hasattr(v, "cache_clear"):
                v.cache_clear()
        os.environ["MW_FIXUP_AS"] = unit.build_obj
        cwd = os.getcwd()
        try:
            os.chdir(ROOT)
            fx.fixup(obj)
        except Exception:
            return None
        finally:
            os.chdir(cwd)
            os.environ.pop("MW_FIXUP_AS", None)
    return obj


_fx = None
_fixup_lock = threading.Lock()


def _fixup_module():
    global _fx
    if _fx is None:
        import importlib.util
        spec = importlib.util.spec_from_file_location("mw_object_fixup", os.path.join(ROOT, "tools", "mw_object_fixup.py"))
        _fx = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(_fx)
        # global_functions parses all of symbols.txt (most of the fixup's 47 ms): remember its
        # answer per unit while symbols.txt and splits.txt are unchanged
        orig, memo = _fx.global_functions, {}

        def global_functions(path, kind="function"):
            found = _fx.unit_config(path)
            if found is None:
                return orig(path, kind)
            stamp = []
            for n in ("symbols.txt", "splits.txt"):
                try:
                    stamp.append(os.stat(os.path.join(found[0], n)).st_mtime_ns)
                except OSError:
                    stamp.append(None)
            key = (found, kind, tuple(stamp))
            if key not in memo:
                memo[key] = orig(path, kind)
            return memo[key]
        _fx.global_functions = global_functions
    return _fx


@dataclass
class Fn:
    name: str       # mangled
    demangled: str
    size: int
    pct: float      # the progress report's fuzzy match percent (0 when it has no counterpart)


_memo: Dict[str, Dict[str, "Fn"]] = {}  # object bytes -> scores (identical code, same scores)


def score_obj(unit: Unit, obj: str, workdir: str, force=False) -> Dict[str, Fn]:
    """Scores per function. force: always run objdiff (callers that read workdir/diff.json).

    The scores come from `objdiff report generate` on a one-unit project, which is what the
    progress report runs: `objdiff diff` scores with other settings and can disagree by a few
    points on a function (2 on unk_801605F4.cpp's material setup), in either direction."""
    data = open(obj, "rb").read()
    key = unit.name + ":" + hashlib.sha1(data).hexdigest()
    if key in _memo and not force:
        return _memo[key]
    if force:
        out_json = os.path.join(workdir, "diff.json")
        r = subprocess.run([OBJDIFF, "diff", "-1", unit.target_obj, "-2", obj, "-o", out_json,
                            "--format", "json"], cwd=ROOT, capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError("objdiff failed: " + r.stderr[-500:])
    proj = os.path.join(workdir, "report")
    os.makedirs(proj, exist_ok=True)
    cfg = {"min_version": "2.0.0-beta.5", "units": [{
        "name": unit.name, "metadata": {"complete": False},
        "target_path": os.path.relpath(unit.target_obj, proj).replace("\\", "/"),
        "base_path": os.path.relpath(os.path.abspath(obj), proj).replace("\\", "/")}]}
    with open(os.path.join(proj, "objdiff.json"), "w", encoding="utf-8") as f:
        json.dump(cfg, f)
    out = os.path.join(proj, "report.json")
    r = subprocess.run([OBJDIFF, "report", "generate", "-p", proj, "-o", out], cwd=ROOT,
                       capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError("objdiff report failed: " + r.stderr[-500:])
    rep = json.load(open(out, encoding="utf-8"))
    fns = {}
    for u in rep.get("units", []):
        for f in u.get("functions", []):
            name = f["name"]
            fns[name] = Fn(name, f.get("metadata", {}).get("demangled_name") or name, int(f.get("size", 0)),
                           float(f.get("fuzzy_match_percent") or 0.0))
    if len(_memo) > 2000:
        _memo.clear()
    _memo[key] = fns
    return fns


def score_text(unit: Unit, text: str, workdir: str) -> Optional[Dict[str, Fn]]:
    obj = compile_text(unit, text, workdir)
    if not obj:
        return None
    return score_obj(unit, obj, workdir)


def total(fns: Dict[str, Fn]) -> float:
    size = sum(f.size for f in fns.values())
    return sum(f.size * f.pct for f in fns.values()) / size if size else 100.0


def short_name(demangled: str) -> str:
    """Class::fn of a demangled name (parameters dropped), to pair with source definitions."""
    return demangled.split("(")[0].strip()


def by_source_name(fns: Dict[str, Fn]) -> Dict[str, List[Fn]]:
    out: Dict[str, List[Fn]] = {}
    for f in fns.values():
        out.setdefault(short_name(f.demangled), []).append(f)
    return out


_pruned = False
STALE_SECONDS = 24 * 3600


def _prune_stale(tmp: str) -> None:
    """Removes work directories nothing has written to for a day (left by killed runs)."""
    import shutil
    import time
    now = time.time()
    try:
        entries = list(os.scandir(tmp))
    except OSError:
        return
    for e in entries:
        try:
            newest = e.stat().st_mtime
            if e.is_dir():
                for f in os.scandir(e.path):
                    newest = max(newest, f.stat().st_mtime)
            if now - newest < STALE_SECONDS:
                continue
            if e.is_dir():
                shutil.rmtree(e.path, ignore_errors=True)
            else:
                os.remove(e.path)
        except OSError:
            pass


def workdir(tag: str) -> str:
    """A scratch directory under build/matchkit/tmp. One whose tag has the process id in it is
    removed when the process exits (pool workers too)."""
    global _pruned
    import multiprocessing
    tmp = os.path.join(WORK, "tmp")
    if not _pruned:
        _pruned = True
        if multiprocessing.parent_process() is None:
            _prune_stale(tmp)
    d = os.path.join(tmp, tag)
    new = not os.path.isdir(d)
    os.makedirs(d, exist_ok=True)
    if new and str(os.getpid()) in tag:
        import shutil
        from multiprocessing import util
        util.Finalize(None, shutil.rmtree, args=(d,), kwargs={"ignore_errors": True}, exitpriority=10)
    return d


_asm_cache: Dict[str, Dict[str, str]] = {}


def target_asm(unit: Unit) -> Dict[str, str]:
    """The original's instructions per function (from build/GJCE8P/asm), by symbol name."""
    if unit.name not in _asm_cache:
        out, cur, lines = {}, None, []
        p = os.path.join(ROOT, "build", VERSION, "asm", unit.name + ".s")
        if os.path.exists(p):
            for line in open(p, encoding="utf-8", errors="replace"):
                if line.startswith(".fn "):
                    cur, lines = line.split()[1].rstrip(","), []
                elif line.startswith(".endfn") and cur:
                    out[cur] = "".join(lines)
                    cur = None
                elif cur:
                    i = line.find("*/")
                    lines.append(line[i + 2:] if i >= 0 else line)
        _asm_cache[unit.name] = out
    return _asm_cache[unit.name]


def read_source(unit: Unit) -> str:
    return open(os.path.join(ROOT, unit.src), encoding="utf-8").read()


def write_source(unit: Unit, text: str):
    p = os.path.join(ROOT, unit.src)
    old = open(p, "rb").read()
    nl = "\r\n" if b"\r\n" in old else "\n"
    with open(p, "w", encoding="utf-8", newline=nl) as f:
        f.write(text.replace("\r\n", "\n"))


def text_hash(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8")).hexdigest()[:12]
