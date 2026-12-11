"""Replay the verified Windows delta chain on macOS without an expiring download."""
import pathlib
import re
import runpy
import sys
from zipfile import ZipFile

with ZipFile("Drift_Granulist_V03_R4_COMPLETE_SOURCE.zip") as archive:
    archive.extractall()
workflow = pathlib.Path(".github/workflows/build.yml").read_text()
steps = re.findall(r"run: python (ci/apply-[\w]+\.py)", workflow)
assert steps[-1] == "ci/apply-v130.py"
original = pathlib.Path.open
def windows_open(path, mode="r", *args, **kwargs):
    if mode in ("w", "a"):
        kwargs.setdefault("newline", "\r\n")
    return original(path, mode, *args, **kwargs)
for path in steps:
    print(path, flush=True)
    sys.argv = [path]
    pathlib.Path.open = windows_open
    try:
        runpy.run_path(path,run_name="__main__")
    finally:
        pathlib.Path.open = original
