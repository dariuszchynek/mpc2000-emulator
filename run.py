#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Start the emulator using your own stock OS files. No OS files are included."""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
from tools.firmware import validate, stage, stage_dev
from tools.launcher import (choose_file, read_config, existing_path, system_files,
                            require_files, resolve_binary, remember, execute)

ROOT = Path(__file__).resolve().parent
CONFIG = ROOT / 'config.local.json'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, help='Your unmodified MPC2000.EXE OS 1.72')
    parser.add_argument('--disk', type=Path, help='Your matching boot floppy (.hfe or 1.44 MB .img)')
    parser.add_argument('--binary', type=Path, help='Classic-enabled MAME executable')
    parser.add_argument('--choose', action='store_true', help='Choose the two OS files with macOS or Windows file pickers')
    parser.add_argument('--system-dir', type=Path, help='Folder containing the standard system filenames; see system/README.md')
    parser.add_argument('--auto', action='store_true', help='Open file pickers for missing inputs')
    parser.add_argument('--remember', action='store_true', help='Save local paths in ignored config.local.json')
    operation = parser.add_mutually_exclusive_group()
    operation.add_argument('--check', action='store_true', help='Validate files without copying them or launching MAME')
    operation.add_argument('--prepare-only', action='store_true', help='Prepare a session and print the command, without executing MAME')
    parser.add_argument('--debug', action='store_true', help='Enable MAME debugger and private session logging')
    parser.add_argument('--dev', action='store_true', help='DEV: run a custom (non-stock) EXE; skip identity validation. Needs the dev-enabled build.')
    args = parser.parse_args()
    config = read_config(CONFIG)
    auto = args.auto or len(sys.argv) == 1
    if args.dev:
        # DEV: custom (non-stock) EXE. Identity validation skipped; the dev-enabled
        # build must honor MPC2000_DEV_EXE. Disk is optional.
        if args.exe is None:
            parser.error('--dev requires --exe pointing at your custom image.')
        exe, disk, expected = args.exe, args.disk, None
    else:
        if args.choose and (args.exe is not None or args.disk is not None or args.system_dir is not None):
            parser.error('--choose cannot be combined with --exe, --disk or --system-dir.')
        if args.system_dir is not None and (args.exe is not None or args.disk is not None):
            parser.error('Use --exe/--disk or --system-dir, not both.')
        prompts = {'exe': 'Choose your original MPC2000.EXE (OS 1.72)',
                   'disk': 'Choose the matching MPC2000 boot floppy (.hfe or .img)'}
        if args.choose:
            media = {key: choose_file(prompt) for key, prompt in prompts.items()}
        elif args.exe is not None or args.disk is not None:
            # Do not silently mix an explicit EXE with a remembered, unrelated disk.
            media = {'exe': args.exe, 'disk': args.disk}
        else:
            media = system_files(ROOT, args.system_dir,
                                 {'exe': ['MPC2000.EXE'], 'disk': ['MPC2000.hfe', 'MPC2000.img']})
            if args.system_dir is not None and not all(media.values()):
                parser.error('The selected system folder must contain MPC2000.EXE and MPC2000.hfe or MPC2000.img.')
            if not any(media.values()) and args.system_dir is None:
                media = {key: existing_path(config.get(key)) for key in prompts}
        media = require_files(media, prompts, auto)
        exe, disk = media['exe'], media['disk']
        expected = validate(exe, disk)
    binary = resolve_binary(ROOT, 'mpc2000cdiag', args.binary, config.get('binary'))
    built = binary.is_file() and os.access(binary, os.X_OK)
    if args.check:
        print('EXE identity and floppy container validated; disk filesystem contents remain unverified.')
        print('Executable found (not executed or identified).' if built else 'Executable absent: follow README.md to build it.')
        print('No firmware executed; no runtime or hardware result established.')
        return
    if not built and not args.prepare_only:
        raise ValueError('Classic executable not found. See README.md for macOS/Windows build instructions, or supply --binary.')
    if args.remember:
        remember(CONFIG, {k: v for k, v in {'exe': exe, 'disk': disk, 'binary': binary}.items() if v is not None})
    run_root = ROOT / 'run'
    run_root.mkdir(mode=0o700, exist_ok=True)
    session = Path(tempfile.mkdtemp(prefix='session-', dir=run_root))
    staged_exe, staged_disk = stage_dev(exe, disk, session) if args.dev else stage(exe, disk, session, expected)
    for name in ['cfg', 'nvram', 'state', 'snap', 'diff']:
        (session / name).mkdir(mode=0o700)
    command = [str(binary), 'mpc2000cdiag', '-noreadconfig', '-noplugins', '-noautosave',
               '-quik', str(staged_exe)]
    if staged_disk is not None:
        command += ['-flop1', str(staged_disk)]
    for option, name in [('cfg_directory','cfg'),('nvram_directory','nvram'),('state_directory','state'),
                         ('snapshot_directory','snap'),('diff_directory','diff')]:
        command += ['-' + option, str(session / name)]
    command += ['-artpath', str(ROOT / 'artwork'), '-view', 'Classic panel', '-snapview', 'Classic panel',
                '-snapsize', '1280x910', '-autoboot_script', str(ROOT / 'panel/startup.lua'), '-autoboot_delay', '0',
                '-window', '-resolution', '1280x910', '-video', 'soft', '-noui_active', '-uimodekey', 'SCRLOCK',
                '-sound', 'none', '-nosamples', '-skip_gameinfo']
    if args.debug:
        command += ['-debug', '-debugger', 'none', '-log']
    environment = dict(os.environ, CLASSIC_PANEL_INPUT=str(ROOT / 'panel/panel_input.lua'))
    if args.dev:
        environment['MPC2000_DEV_EXE'] = '1'
    (session / 'launch.json').write_text(json.dumps({'command': command, 'prepared_only': args.prepare_only}, indent=2) + '\n')
    print('Private session: ' + str(session), flush=True)
    if args.prepare_only:
        if sys.platform == 'win32':
            print('Environment: CLASSIC_PANEL_INPUT=' + environment['CLASSIC_PANEL_INPUT'])
            print(subprocess.list2cmdline(command))
        else:
            print('CLASSIC_PANEL_INPUT=' + shlex.quote(environment['CLASSIC_PANEL_INPUT']) + ' ' + shlex.join(command))
        print('Run from the session directory; original media has not been modified.')
        return
    execute(binary, command, environment, session)


if __name__ == '__main__':
    try:
        main()
    except subprocess.CalledProcessError as error:
        if '-128' in (error.stderr or ''):
            raise SystemExit('File selection cancelled.')
        raise SystemExit(error.stderr or str(error))
    except (OSError, ValueError) as error:
        raise SystemExit(str(error))
