"""Windows visible-client-area capture. Framebuffer capture is preferred for occluded windows."""
import argparse
import ctypes
from ctypes import wintypes
from pathlib import Path
from PIL import ImageGrab

def capture(hwnd,out):
    user=ctypes.windll.user32
    user.SetProcessDPIAware()
    user.IsWindow.argtypes=[wintypes.HWND];user.GetClientRect.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.RECT)]
    user.ClientToScreen.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.POINT)]
    if not user.IsWindow(hwnd):raise ValueError('Invalid window handle')
    r=wintypes.RECT();p=wintypes.POINT()
    if not user.GetClientRect(hwnd,ctypes.byref(r)) or not user.ClientToScreen(hwnd,ctypes.byref(p)):raise OSError('Cannot read window bounds')
    if r.right<=0 or r.bottom<=0:raise ValueError('Window is minimized or empty')
    ImageGrab.grab((p.x,p.y,p.x+r.right,p.y+r.bottom),all_screens=True).save(out)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('hwnd',type=lambda s:int(s,0));p.add_argument('--out',required=True);a=p.parse_args();capture(a.hwnd,Path(a.out))
