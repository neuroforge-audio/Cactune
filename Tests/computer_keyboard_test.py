#!/usr/bin/env python3
"""Send physical X11 key-down/up events to the editor and verify rendered audio."""
import os
from pathlib import Path
import select
import subprocess
import tempfile
import time

root = Path(__file__).resolve().parent.parent
display = ':' + str(100 + os.getpid() % 1000)
with tempfile.TemporaryFile(mode='w+') as log:
    server = subprocess.Popen(['Xvfb', display, '-screen', '0', '1280x900x24', '-nolisten', 'tcp'], stdout=log, stderr=log)
    probe = None
    try:
        time.sleep(.5)
        if server.poll() is not None:
            raise RuntimeError('Cannot start Xvfb')
        env = dict(os.environ, DISPLAY=display)
        probe = subprocess.Popen([str(root / 'build/CactuneTests_artefacts/Release/CactuneTests'), '--keyboard-test'],
                                 env=env, stdout=subprocess.PIPE, stderr=log, text=True)
        if not select.select([probe.stdout], [], [], 5)[0] or probe.stdout.readline().strip() != 'KEYBOARD_READY':
            raise RuntimeError('Probe did not become ready')
        result = subprocess.run(['xdotool', 'search', '--name', '^CACTUNE Keyboard Probe$'], env=env,
                                capture_output=True, text=True, check=True)
        window = result.stdout.splitlines()[0]
        subprocess.run(['xdotool', 'windowfocus', '--sync', window], env=env, check=True)
        subprocess.run(['xdotool', 'keydown', 'a'], env=env, check=True)
        time.sleep(.3)
        subprocess.run(['import', '-window', window, str(root / 'build/cactus-singer-playing.png')], env=env, check=True, timeout=5)
        subprocess.run(['xdotool', 'keyup', 'a'], env=env, check=True)
        time.sleep(.5)
        subprocess.run(['import', '-window', window, str(root / 'build/cactus-singer-idle.png')], env=env, check=True, timeout=5)
        subprocess.run(['xdotool', 'keydown', 's'], env=env, check=True)
        time.sleep(.2)
        sink = subprocess.run(['xdotool', 'search', '--name', '^CACTUNE Focus Sink$'], env=env,
                              capture_output=True, text=True, check=True).stdout.splitlines()[0]
        subprocess.run(['xdotool', 'windowfocus', '--sync', sink], env=env, check=True)
        time.sleep(.1)
        subprocess.run(['xdotool', 'keyup', 's'], env=env, check=True)
        output, _ = probe.communicate(timeout=6)
        print(output.strip())
        if probe.returncode:
            raise RuntimeError('Computer keyboard audio regression')
    except Exception:
        log.seek(0)
        print(log.read(4096))
        raise
    finally:
        if probe is not None and probe.poll() is None:
            probe.terminate()
            probe.wait(timeout=5)
        if server.poll() is None:
            server.terminate()
            server.wait(timeout=5)
