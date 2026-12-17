"""Run against a prepared SDK and the xy-format reference checkout."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_release import check_release

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('sdk', type=Path)
p.add_argument('xy_format', type=Path)
p.add_argument('--cxx', default='c++')
args = p.parse_args()
sys.path.insert(0, str(args.xy_format.resolve()))
from xy.rle import decode_project
from xy.serialization import parse_image

here = Path(__file__).resolve().parent
sdk = args.sdk.resolve() / 'sdk'
platform = sdk / 'platform' / 'opxy-1.2.1'
check_release(sdk.parent, args.cxx)
with TemporaryDirectory() as tmp:
    work = Path(tmp)
    shutil.copyfile(platform / 'bar_dense_probe.cpp', work / 'probe-under-test.cpp')
    payloads = []
    for count in (121, 240):
        fixture = here.parent / 'fixtures' / f'N{count}.xy'
        header, image = decode_project(fixture.read_bytes())
        layout = parse_image(image)
        track = layout.pattern(4)
        assert header[4:6] == bytes([9, 19]) and track.note_count == 120 and image[track.start] == 128
        span = next(s for s in layout.spans if (s.track,s.pattern,s.name) == (4,1,'notes'))
        path = work / f'N{count}.bin'
        path.write_bytes(image[span.start:span.end])
        payloads.append(path)
    exe = work / 'check'
    subprocess.run([args.cxx, '-std=c++11','-O2','-Wall','-Wextra','-Werror',
                    '-I', str(work), '-I', str(here), '-I', str(sdk/'include'), '-I', str(platform),
                    str(here/'dense_playback.cpp'), '-o', str(exe)], check=True)
    subprocess.run([exe, *payloads], check=True)
