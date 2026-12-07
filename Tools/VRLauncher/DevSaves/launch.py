"""Start one Legacy Metro session with a named checkpoint in a private profile."""

import argparse
import ctypes
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
import threading
import uuid

from windows_job import LauncherLock, OwnedGameJob


METRO_DIRECTORY = Path('4A Games') / 'Metro 2033'
CONTINUE = '2033_auto_save'


def process_may_be_running(pid):
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.OpenProcess.restype = ctypes.c_void_p
    handle = kernel.OpenProcess(0x00100000, False, pid)  # SYNCHRONIZE
    if not handle:
        return ctypes.get_last_error() != 87  # ERROR_INVALID_PARAMETER, process gone
    try:
        return kernel.WaitForSingleObject(ctypes.c_void_p(handle), 0) != 0
    finally:
        kernel.CloseHandle(ctypes.c_void_p(handle))


def ordinary_directory(path):
    return path.is_dir() and not (path.is_symlink() or path.is_junction())


def copy_matching(source, destination, pattern):
    for file in source.glob(pattern):
        if file.is_file() and not file.is_symlink():
            shutil.copyfile(file, destination / file.name)


def prepare_profile(game, checkpoint, saves, settings, work, store):
    if checkpoint.is_symlink() or not checkpoint.is_file() or checkpoint.stat().st_size > 100 * 1024 * 1024:
        raise ValueError('The selected checkpoint is missing or invalid.')
    with checkpoint.open('rb') as file:
        if file.read(4) != b'DEZP':
            raise ValueError('The selected file is not a complete Metro checkpoint.')

    work = work.resolve()
    if work.drive.casefold() != 'd:' or any(
        work == path or work.is_relative_to(path) or path.is_relative_to(work)
        for path in (game.resolve(), saves.resolve(), settings.resolve(), checkpoint.parent.resolve())
    ):
        raise ValueError('Choose a separate test profile directory on D:.')
    work.mkdir(parents=True, exist_ok=True)
    if shutil.disk_usage(work).free < 1024 ** 3:
        raise OSError('The test profile needs at least 1 GB of free space on D:.')
    profile = Path(tempfile.mkdtemp(prefix=store + '-', dir=work))
    if len(str(profile)) + 95 >= 260:
        raise ValueError('The test profile path is too long for Legacy Metro.')
    documents_root = profile / 'documents' / METRO_DIRECTORY
    settings_root = profile / 'local' / METRO_DIRECTORY
    for base, target, pattern in ((saves, documents_root, '2033_*.player'),
                                  (settings, settings_root, 'user.cfg')):
        target.mkdir(parents=True)
        copy_matching(base, target, pattern)
        if base.is_dir():
            for folder in base.iterdir():
                if ordinary_directory(folder):
                    destination = target / folder.name
                    destination.mkdir()
                    copy_matching(folder, destination, pattern)
    # Steam chooses an account folder, while GOG can use the root. Seed both
    # in the test profile, preserving the selected backup's chapter metadata.
    for folder in (documents_root, *documents_root.iterdir()):
        if folder.is_dir():
            copy_matching(checkpoint.parent, folder, '2033_*.player')
            shutil.copyfile(checkpoint, folder / CONTINUE)

    (profile / 'steam-remote').mkdir()
    (profile / 'temp').mkdir()
    return profile


def isolation_script(profile, saves, settings, steam):
    directory = Path(__file__).resolve().parent
    parts = ('MetroLocalRemoteStore.js', 'MetroRemoteStorageIsolation.js', 'MetroProfileIsolation.js')
    text = '\n'.join((directory / part).read_text(encoding='utf-8') for part in parts)
    folders = {5: str(profile / 'documents'), 28: str(profile / 'local')}
    redirects = [(str(saves), str(profile / 'documents' / METRO_DIRECTORY)),
                 (str(settings), str(profile / 'local' / METRO_DIRECTORY))]
    return (text.replace('REMOTE_STORE_ROOT', json.dumps(str(profile / 'steam-remote')))
            .replace('DEV_STEAM_LAUNCH', json.dumps(steam))
            .replace('PATHS', json.dumps(folders)).replace('REDIRECTS', json.dumps(redirects)))


def run(game, checkpoint, saves, settings, work, frida_dir, store):
    with LauncherLock():
        profile = prepare_profile(game, checkpoint, saves, settings, work, store)
        os.environ['TEMP'] = os.environ['TMP'] = str(profile / 'temp')
        tempfile.tempdir = None
        sys.path.insert(0, str(frida_dir.resolve(strict=True)))
        import frida

        device = frida.get_local_device()
        running = {process.name.lower() for process in device.enumerate_processes()
                   if process.name.lower() in ('metro.exe', 'steam.exe') and process_may_be_running(process.pid)}
        if 'metro.exe' in running:
            raise RuntimeError('Exit Metro before opening a named checkpoint.')
        if store == 'steam' and 'steam.exe' not in running:
            raise RuntimeError('Open Steam before launching a named Steam checkpoint.')

        env = dict(os.environ)
        if store == 'steam':
            env.update(SteamAppId='286690', SteamGameId='286690')
        else:
            env.pop('SteamAppId', None)
            env.pop('SteamGameId', None)
        script_text = isolation_script(profile, saves, settings, store == 'steam')
        exe = str(game / 'metro.exe')
        ended = threading.Event()
        failed = threading.Event()
        pid = job = session = None
        log_path = profile / 'launch.jsonl'
        with log_path.open('w', encoding='utf-8', buffering=1) as log:
            log.write(json.dumps({'checkpoint': str(checkpoint), 'store': store}) + '\n')

            def record(message, _data=None):
                log.write(json.dumps(message) + '\n')
                payload = message.get('payload') or {}
                if message.get('type') == 'error' or payload.get('event') == 'isolation-failure':
                    failed.set()
                    if job:
                        job.close()

            try:
                pid = device.spawn(exe, argv=[exe], cwd=str(game), env=env)
                job = OwnedGameJob(pid)
                session = device.attach(pid)
                session.on('detached', lambda *_: ended.set())
                script = session.create_script(script_text)
                script.on('message', record)
                script.load()
                # Read a unique private marker through the original path from
                # the suspended game. Prove the redirect before Metro runs.
                marker = uuid.uuid4().hex
                private_marker = profile / 'documents' / METRO_DIRECTORY / marker
                private_marker.write_bytes(marker.encode('ascii'))
                ready = script.exports_sync.ready(store == 'steam', marker)
                private_marker.unlink()
                if not ready or failed.is_set():
                    raise RuntimeError('The private save guard could not start.')
                device.resume(pid)
                ended.wait()
                if failed.is_set():
                    raise RuntimeError('Metro was closed because the private save guard reported an error.')
            except Exception as error:
                raise RuntimeError(f'{error}\n\nTest log\n{log_path}') from error
            finally:
                if job:
                    job.close()
                elif pid:
                    try:
                        device.kill(pid)
                    except frida.ProcessNotFoundError:
                        pass
                if session:
                    session.detach()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('game', 'checkpoint', 'saves', 'settings', 'work', 'frida_dir'):
        parser.add_argument(name, type=Path)
    parser.add_argument('store', choices=('steam', 'gog'))
    try:
        run(**vars(parser.parse_args()))
    except Exception as error:
        ctypes.windll.user32.MessageBoxW(None, str(error), 'Metro VR Dev Save Picker', 0x10)
        sys.exit(1)
