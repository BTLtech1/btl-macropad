"""Updating the packaged app in place.

Windows won't let a running program's file be overwritten, but it will let it be renamed. So: download the new
BTL-Music.exe next to the running one, check it against the published size and SHA-256, rename the running file
out of the way (.old), move the new one into its place, start it, and quit. The new one deletes the .old file.
Only the packaged .exe can do this; run from source, there's nothing to swap.
"""
import hashlib, json, os, subprocess, sys, time, urllib.parse, urllib.request

UPDATE_URL = "https://btltech1.github.io/btl-macropad/downloads/btl-music.json"   # {"version", "sha256", "size"}, written when the app is built
EXE_NAME = "BTL-Music.exe"


def update_url():
    """The published address, or (for testing the updater) one on this same computer given in BTL_MUSIC_UPDATE_URL."""
    u = os.environ.get("BTL_MUSIC_UPDATE_URL", "")
    if u and urllib.parse.urlsplit(u).hostname == "127.0.0.1": return u
    return UPDATE_URL


def version_tuple(v):
    try: return tuple(int(x) for x in str(v).strip().split(".")[:4])
    except Exception: return ()


def fetch_info(url=None, timeout=6):
    """What's published: {"version", "sha256", "size"}, or None if it can't be found out (offline, say)."""
    try:
        with urllib.request.urlopen(urllib.request.Request(url or update_url(), headers={"Cache-Control": "no-cache"}), timeout=timeout) as r:
            j = json.loads(r.read(4000))
        v = str(j.get("version", ""))
        if not version_tuple(v): return None
        sha = str(j.get("sha256", "")).lower()
        if len(sha) != 64 or any(c not in "0123456789abcdef" for c in sha): sha = ""
        try: size = int(j.get("size", 0))
        except Exception: size = 0
        return {"version": v, "sha256": sha, "size": size}
    except Exception:
        return None


def exe_path():
    """The running .exe, or None when run from source."""
    return os.path.abspath(sys.executable) if getattr(sys, "frozen", False) else None


def download(url, dest, sha256, size=0, progress=None, timeout=20):
    """Fetches url into dest and checks it is the published file. Raises ValueError with a plain reason if not."""
    h, n = hashlib.sha256(), 0
    with urllib.request.urlopen(url, timeout=timeout) as r, open(dest, "wb") as f:
        head = b""
        while True:
            chunk = r.read(1 << 16)
            if not chunk: break
            if len(head) < 2: head = (head + chunk)[:2]
            f.write(chunk); h.update(chunk); n += len(chunk)
            if n > 300 * 1024 * 1024: raise ValueError("the download is far too big to be the app")
            if progress and size: progress(min(99, n * 100 // size))
    if head != b"MZ": raise ValueError("what was downloaded isn't a Windows program")
    if size and n != size: raise ValueError("the download was cut short")
    if not sha256 or h.hexdigest() != sha256: raise ValueError("the download doesn't match the published file")
    return n


def clean_env():
    """A packaged app starting another copy of itself must not hand down its own unpacking folder."""
    env = dict(os.environ)
    for k in list(env):
        if k.startswith("_PYI") or k.startswith("_MEI"): env.pop(k)
    env["PYINSTALLER_RESET_ENVIRONMENT"] = "1"
    return env


def swap_and_restart(exe, new, args):
    """Puts `new` in place of the running `exe` and starts it. The caller then quits."""
    old = exe + ".old"
    if os.path.exists(old): os.remove(old)
    os.replace(exe, old)
    try: os.replace(new, exe)
    except Exception:
        os.replace(old, exe); raise                # put the running one back
    flags = 0x00000008 | 0x00000200 if os.name == "nt" else 0          # detached, its own process group
    subprocess.Popen([exe] + args, env=clean_env(), close_fds=True, creationflags=flags, cwd=os.path.dirname(exe))


def remove_leftovers(exe=None, tries=20):
    """After an update: delete the previous version's file (it may take a moment to finish quitting)."""
    exe = exe or exe_path()
    if not exe: return
    for suffix in (".old", ".new"):
        p = exe + suffix
        for _ in range(tries):
            if not os.path.exists(p): break
            try: os.remove(p); break
            except Exception: time.sleep(0.5)
