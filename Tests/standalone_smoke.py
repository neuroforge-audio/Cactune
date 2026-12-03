#!/usr/bin/env python3
"""Launch the real Standalone in Xvfb, verify its window, save a screenshot."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path(__file__).resolve().parent.parent
binary = root / 'build/Cactune_artefacts/Release/Standalone/CACTUNE'
screenshot = root / 'build/standalone.png'
# An explicit display prevents Xvfb's automatic search from looping on socket errors.
display = ':' + str(100 + os.getpid() % 1000)
with tempfile.TemporaryFile(mode='w+') as log:
    server = subprocess.Popen(['Xvfb', display, '-screen', '0', '1280x900x24',
                               '-nolisten', 'tcp'], stdout=log, stderr=log)
    app = None
    try:
        time.sleep(.5)
        if server.poll() is not None:
            raise RuntimeError('Xvfb could not create its display socket')
        env = dict(os.environ, DISPLAY=display)
        app = subprocess.Popen([str(binary)], env=env, stdout=log, stderr=log)
        time.sleep(2)
        if app.poll() is not None:
            raise RuntimeError('Standalone exited: ' + str(app.returncode))
        windows = subprocess.run(['xdotool', 'search', '--name', 'CACTUNE'],
                                 env=env, capture_output=True, text=True, timeout=5)
        if windows.returncode:
            raise RuntimeError('CACTUNE window not found')
        subprocess.run(['import', '-window', 'root', str(screenshot)],
                       env=env, check=True, timeout=5)
        print('PASS: Standalone running; CACTUNE window found; ' + str(screenshot))
    except Exception as error:
        log.seek(0)
        print(log.read(4096), file=sys.stderr)
        raise SystemExit(str(error))
    finally:
        if app is not None and app.poll() is None:
            app.terminate()
            app.wait(timeout=5)
        if server.poll() is None:
            server.terminate()
            server.wait(timeout=5)
