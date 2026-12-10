"""Render the native Loadlet card with synthetic data and inert host I/O."""
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile

test_dir = Path(__file__).resolve().parent
output = Path(sys.argv[1]).resolve()
output.mkdir(parents=True, exist_ok=True)
prepare = runpy.run_path(str(test_dir/'ui-checks.py'))['prepare']
env = dict(os.environ, QT_QPA_PLATFORM='offscreen', QT_QUICK_BACKEND='software',
           QT_SCALE_FACTOR='2', QT_FORCE_STDERR_LOGGING='1', LC_ALL='C.UTF-8', TZ='UTC')
with tempfile.TemporaryDirectory(prefix='loadlet-marketplace-') as temp:
    base = Path(temp)
    imports = prepare(base)
    fixture = base/'render-marketplace.qml'
    shutil.copy2(test_dir/fixture.name, fixture)
    for page in ('overview', 'processes', 'profiles', 'memory', 'cooling'):
        path = output/(page+'.png')
        (base/'MarketplaceCapture.js').write_text(
            'var page = '+json.dumps(page)+';\nvar output = '+json.dumps(str(path))+';\n')
        result = subprocess.run(['/usr/lib/qt6/bin/qml', '-I', str(imports), str(fixture)],
                                env=env, timeout=15, text=True, capture_output=True)
        diagnostics = [line for line in result.stderr.splitlines() if '.qml:' in line]
        if result.returncode or diagnostics or not path.is_file():
            raise SystemExit(result.stdout + result.stderr or f'Render failed for {page}')
        print(path)
