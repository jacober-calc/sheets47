#!/usr/bin/env python3
"""Required regression gate for significant Sheets47 changes; retains output.

Uses the installed ARM compiler and PG5Dock. No downloads, cleanup, publication
or copying to the DM32 directory. Device installation is a separate final step.
"""
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[1]

def main():
    commands=[
        ['tools/vendor_audit.py'],
        ['tools/build.py','host','--jobs','2'],
        ['tools/build.py','host-sanitize','--jobs','2'],
        ['tools/build.py','device','--jobs','2'],
        ['tests/host_roundtrip.py'],
        ['tests/pg5dock_checks.py'],
        ['tools/export_screenshots.py'],
        ['tools/prepare_release.py'],
    ]
    for command in commands:
        print('Check: '+' '.join(command),flush=True)
        subprocess.run(['python3','-B',*command],cwd=ROOT,check=True)
    print('PASS significant-change gate: host, independent math, sanitizers, ARM/PG5Dock, persistence and release evidence')

if __name__=='__main__':main()
