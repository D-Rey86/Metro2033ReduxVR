"""Local experimental Metro launcher. Profiles stay separate from Steam saves.

Requires Windows, Python 3.11+ and Frida. A local JSON config supplies paths;
no game files or personal paths are included in the repository.
"""
from pathlib import Path
import argparse
import ctypes as ct
from ctypes import wintypes as wt
import datetime
import hashlib
import json
import os
import shutil
import sys
import threading


class BasicLimits(ct.Structure):
    _fields_ = [("process_time", ct.c_longlong), ("job_time", ct.c_longlong),
                ("flags", wt.DWORD), ("minimum_ws", ct.c_size_t),
                ("maximum_ws", ct.c_size_t), ("active_processes", wt.DWORD),
                ("affinity", ct.c_size_t), ("priority", wt.DWORD),
                ("scheduling", wt.DWORD)]


class ExtendedLimits(ct.Structure):
    _fields_ = [("basic", BasicLimits), ("io", ct.c_ulonglong * 6),
                ("process_memory", ct.c_size_t), ("job_memory", ct.c_size_t),
                ("peak_process_memory", ct.c_size_t), ("peak_job_memory", ct.c_size_t)]


class OwnedGameJob:
    """The child cannot survive loss of its profile-isolation supervisor."""
    def __init__(self, pid):
        self.kernel = ct.WinDLL("kernel32", use_last_error=True)
        self.kernel.CreateJobObjectW.argtypes = [ct.c_void_p, wt.LPCWSTR]
        self.kernel.CreateJobObjectW.restype = wt.HANDLE
        self.kernel.SetInformationJobObject.argtypes = [wt.HANDLE, ct.c_int, ct.c_void_p, wt.DWORD]
        self.kernel.AssignProcessToJobObject.argtypes = [wt.HANDLE, wt.HANDLE]
        self.kernel.OpenProcess.argtypes = [wt.DWORD, wt.BOOL, wt.DWORD]
        self.kernel.OpenProcess.restype = wt.HANDLE
        self.kernel.CloseHandle.argtypes = [wt.HANDLE]
        self.handle = self.kernel.CreateJobObjectW(None, None)
        if not self.handle:
            raise ct.WinError(ct.get_last_error())
        limits = ExtendedLimits()
        limits.basic.flags = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        if not self.kernel.SetInformationJobObject(self.handle, 9, ct.byref(limits), ct.sizeof(limits)):
            self.close()
            raise ct.WinError(ct.get_last_error())
        process = self.kernel.OpenProcess(0x101, False, pid)
        try:
            if not process or not self.kernel.AssignProcessToJobObject(self.handle, process):
                raise ct.WinError(ct.get_last_error())
        except Exception:
            self.close()
            raise
        finally:
            if process:
                self.kernel.CloseHandle(process)

    def close(self):
        if self.handle:
            self.kernel.CloseHandle(self.handle)
            self.handle = None


class LauncherLock:
    def __enter__(self):
        self.kernel = ct.WinDLL("kernel32", use_last_error=True)
        self.kernel.CreateMutexW.argtypes = [ct.c_void_p, wt.BOOL, wt.LPCWSTR]
        self.kernel.CreateMutexW.restype = wt.HANDLE
        self.kernel.CloseHandle.argtypes = [wt.HANDLE]
        self.handle = self.kernel.CreateMutexW(None, True, "Local\\Metro2033VRIsolatedLaunch")
        error = ct.get_last_error()
        if not self.handle:
            raise ct.WinError(error)
        if error == 183:  # ERROR_ALREADY_EXISTS; also covers simultaneous launches.
            self.kernel.CloseHandle(self.handle)
            self.handle = None
            raise RuntimeError("Metro is already running. Exit it before switching versions.")
        return self

    def __exit__(self, *_args):
        self.kernel.CloseHandle(self.handle)


def sha256(path):
    with Path(path).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def run(config_path):
    with LauncherLock():
        return run_locked(config_path)


def run_locked(config_path):
    config = json.loads(config_path.read_text(encoding="utf-8-sig"))
    if config.get("fridaDirectory"):
        sys.path.insert(0, config["fridaDirectory"])
    import frida

    game = Path(config["gameDirectory"]).resolve()
    exe = game / "metro.exe"
    exe_hash = sha256(exe)
    if exe_hash.lower() != config["exeSha256"].lower():
        raise RuntimeError("Game version differs from this experimental launcher's verified executable.")
    mod_hash = sha256(game / "d3d11.dll")
    if config.get("modSha256") and mod_hash.lower() != config["modSha256"].lower():
        raise RuntimeError("Mod build differs from this launcher's verified candidate.")
    profile = Path(config["profileDirectory"]).resolve()
    if profile == game or game in profile.parents:
        raise RuntimeError("The isolated profile must be outside the game directory.")
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs = Path(config["logDirectory"]).resolve() / stamp
    logs.mkdir(parents=True, exist_ok=False)
    device = frida.get_local_device()
    if any(p.name.lower() == "metro.exe" for p in device.enumerate_processes()):
        raise RuntimeError("Metro is already running. Exit it before switching versions.")

    # Atomic first-run creation; an existing profile is never reset or reseeded.
    if not profile.exists():
        staging = profile.with_name(profile.name + ".initializing-" + stamp.replace(":", ""))
        staging.mkdir(parents=True, exist_ok=False)
        for part in ("documents", "local"):
            source = Path(config["seedProfiles"][part]).resolve()
            shutil.copytree(source, staging / part / "4A Games" / "Metro 2033")
        for part in ("roaming", "user", "desktop"):
            (staging / part).mkdir()
        (staging / ".metro-isolated-profile.json").write_text(json.dumps({"createdUtc": stamp}), encoding="utf-8")
        staging.rename(profile)
    if not (profile / ".metro-isolated-profile.json").is_file():
        raise RuntimeError("Profile directory was not initialized by this launcher; refusing to alter it.")

    redirects = [[str(Path.home() / "AppData/Local/4A Games"), str(profile / "local/4A Games")],
                 [str(Path.home() / "Documents/4A Games"), str(profile / "documents/4A Games")]]
    paths = {5: str(profile / "documents"), 26: str(profile / "roaming"),
             28: str(profile / "local"), 40: str(profile / "user"), 0: str(profile / "desktop")}
    remote_store = profile / "steam-remote"
    remote_store.mkdir(exist_ok=True)
    if not remote_store.resolve().is_relative_to(profile):
        raise RuntimeError("The Remote Storage directory must stay inside the isolated profile.")
    script_text = Path(__file__).with_name("MetroLocalRemoteStore.js").read_text(encoding="utf-8") + "\n"
    script_text += Path(__file__).with_name("MetroRemoteStorageIsolation.js").read_text(encoding="utf-8") + "\n"
    script_text = script_text.replace("REMOTE_STORE_ROOT", json.dumps(str(remote_store.resolve())))
    script_text += Path(__file__).with_name("MetroProfileIsolation.js").read_text(encoding="utf-8")
    script_text = script_text.replace("PATHS", json.dumps(paths)).replace("REDIRECTS", json.dumps(redirects))
    env = dict(os.environ, SteamAppId="286690", SteamGameId="286690",
               LOCALAPPDATA=str(profile / "local"), APPDATA=str(profile / "roaming"))
    # The user's runtime is the default. Only autonomous test configs override it.
    for key in ("VR_PATHREG_OVERRIDE", "VR_OVERRIDE", "VR_CONFIG_PATH", "VR_LOG_PATH"):
        env.pop(key, None)
    if config.get("runtimeRegistry"):
        env["VR_PATHREG_OVERRIDE"] = str(Path(config["runtimeRegistry"]).resolve())
    ended = threading.Event()
    failed = threading.Event()
    pid = None
    job = None
    session = None
    with (logs / "events.jsonl").open("w", encoding="utf-8", buffering=1) as log:
        def record(message, _data=None):
            log.write(json.dumps(message) + "\n")
            if message.get("type") == "error" or message.get("payload", {}).get("event") == "isolation-failure":
                failed.set()
                if job:
                    job.close()
        try:
            pid = device.spawn(str(exe), argv=[str(exe)], cwd=str(game), env=env)
            job = OwnedGameJob(pid)
            session = device.attach(pid)
            session.on("detached", lambda *args: (record({"event": "detached", "reason": str(args)}), ended.set()))
            script = session.create_script(script_text)
            script.on("message", record)
            script.load()
            if not script.exports_sync.ready() or failed.is_set():
                raise RuntimeError("Profile isolation failed before launch; the child was closed.")
            (logs / "launch.json").write_text(json.dumps({"pid": pid, "game": str(game),
                "profile": str(profile), "exeSha256": exe_hash, "modSha256": mod_hash,
                "runtimeRegistry": env.get("VR_PATHREG_OVERRIDE"),
                "timeUtc": stamp}, indent=2), encoding="utf-8")
            device.resume(pid)
            ended.wait()
            if failed.is_set():
                raise RuntimeError("Profile isolation failed. The owned game was closed; see the launch log.")
        finally:
            if job:
                job.close()
            elif pid:
                try:
                    device.kill(pid)
                except frida.ProcessNotFoundError:
                    pass
            if session:
                try:
                    session.detach()
                except frida.InvalidOperationError:
                    pass


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, required=True)
    options = parser.parse_args()
    try:
        run(options.config.resolve())
    except Exception as error:
        ct.windll.user32.MessageBoxW(None, str(error), "Metro VR isolated launcher", 0x10)
        sys.exit(1)
