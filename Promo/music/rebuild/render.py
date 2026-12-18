from pathlib import Path
import subprocess,sys
for name in ('score.py','mix.py'):
    subprocess.run([sys.executable,name],cwd=Path(__file__).resolve().parent,check=True)
