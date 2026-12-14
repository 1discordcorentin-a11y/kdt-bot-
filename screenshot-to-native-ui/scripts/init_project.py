"""Generate a complete project around an agent-authored UI implementation."""
import argparse
import shutil
from pathlib import Path

def generate(out, ui, framework='dear-imgui'):
    if framework != 'dear-imgui': raise ValueError('No built-in adapter for '+framework+'; author one using official framework documentation.')
    ui=Path(ui).resolve()
    if not ui.is_file():raise FileNotFoundError(ui)
    out=Path(out)
    if out.exists():raise FileExistsError('Refusing to overwrite '+str(out))
    shutil.copytree(Path(__file__).resolve().parents[1]/'assets'/'imgui-win32-dx11',out)
    shutil.copy2(ui,out/'src'/'ui.cpp')
    return out

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--out',required=True);p.add_argument('--ui',required=True);p.add_argument('--framework',default='dear-imgui');a=p.parse_args();print(generate(a.out,a.ui,a.framework))
