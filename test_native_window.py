"""Integration checks for our own borderless Win32 application instance."""
import ctypes
from ctypes import wintypes as W
import json
from pathlib import Path
import subprocess
import time

ROOT=Path(__file__).resolve().parents[1]
user=ctypes.windll.user32
gdi=ctypes.windll.gdi32
user.SetProcessDPIAware()
user.GetWindowRect.argtypes=[W.HWND,ctypes.POINTER(W.RECT)]
user.GetClientRect.argtypes=[W.HWND,ctypes.POINTER(W.RECT)]
user.SendMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM];user.SendMessageW.restype=W.LPARAM
user.GetWindowLongW.argtypes=[W.HWND,ctypes.c_int]
user.SetWindowPos.argtypes=[W.HWND,W.HWND,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int,W.UINT]
user.ShowWindow.argtypes=[W.HWND,ctypes.c_int]
user.IsIconic.argtypes=[W.HWND];user.IsZoomed.argtypes=[W.HWND]
user.GetWindowRgn.argtypes=[W.HWND,W.HRGN]
gdi.CreateRectRgn.restype=W.HRGN
gdi.PtInRegion.argtypes=[W.HRGN,ctypes.c_int,ctypes.c_int]
gdi.DeleteObject.argtypes=[W.HGDIOBJ]
user.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
user.GetWindowThreadProcessId.argtypes=[W.HWND,ctypes.POINTER(W.DWORD)]
CALLBACK=ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)

def run():
    startup=subprocess.STARTUPINFO();startup.dwFlags=subprocess.STARTF_USESHOWWINDOW;startup.wShowWindow=4
    process=subprocess.Popen([str(ROOT/'dist/ScreenshotUI.exe')],startupinfo=startup)
    hwnd=None
    try:
        for _ in range(100):
            found=[]
            @CALLBACK
            def visit(window,_):
                pid=W.DWORD();user.GetWindowThreadProcessId(window,ctypes.byref(pid))
                if pid.value==process.pid:found.append(window)
                return True
            user.EnumWindows(visit,0)
            if found:hwnd=found[0];break
            time.sleep(.03)
        if not hwnd:raise AssertionError('Application window was not created')
        time.sleep(.3)
        checks={}
        def geometry():
            outer=W.RECT();client=W.RECT();user.GetWindowRect(hwnd,ctypes.byref(outer));user.GetClientRect(hwnd,ctypes.byref(client));return outer,client
        def hit(x,y):
            outer,_=geometry();sx=outer.left+x;sy=outer.top+y
            return user.SendMessageW(hwnd,0x84,0,(sx&65535)|((sy&65535)<<16))
        outer,client=geometry()
        checks['single_surface_no_nonclient_frame']=(outer.right-outer.left==client.right and outer.bottom-outer.top==client.bottom)
        checks['no_standard_caption']=user.GetWindowLongW(hwnd,-16)&0xC00000==0
        checks['logo_area_drags_native_window']=hit(140,60)==2
        checks['tabs_remain_client_controls']=hit(500,45)==1
        checks['caption_buttons_remain_client_controls']=hit(client.right-25,12)==1
        checks['left_edge_resizes']=hit(2,300)==10
        checks['bottom_right_resizes']=hit(client.right-2,client.bottom-2)==17
        region=gdi.CreateRectRgn(0,0,0,0)
        user.GetWindowRgn(hwnd,region)
        checks['native_rounded_corner']=not gdi.PtInRegion(region,0,0) and bool(gdi.PtInRegion(region,30,30))
        gdi.DeleteObject(region)
        # Verify move/resize on this process only; framebuffer capture is handled by the app.
        user.SetWindowPos(hwnd,None,80,65,1200,740,0x14);time.sleep(.15)
        moved,resized=geometry();checks['native_move_and_resize']=(moved.left==80 and moved.top==65 and resized.right==1200 and resized.bottom==740)
        user.ShowWindow(hwnd,6);time.sleep(.08);checks['native_minimize']=bool(user.IsIconic(hwnd))
        user.ShowWindow(hwnd,9);time.sleep(.08);checks['native_restore']=not user.IsIconic(hwnd)
        user.ShowWindow(hwnd,3);time.sleep(.08);checks['native_maximize']=bool(user.IsZoomed(hwnd))
        user.ShowWindow(hwnd,9);time.sleep(.08)
        user.PostMessageW(hwnd,0x10,0,0);process.wait(timeout=5);checks['native_close']=process.returncode==0
        report={'passed':all(checks.values()),'checks':checks}
        (ROOT/'demo/native-window-test.json').write_text(json.dumps(report,indent=2))
        print(json.dumps(report,indent=2))
        if not report['passed']:raise AssertionError('Native window check failed')
    finally:
        if process.poll() is None:
            if hwnd:user.PostMessageW(hwnd,0x10,0,0)
            try:process.wait(timeout=3)
            except subprocess.TimeoutExpired:process.terminate();process.wait(timeout=3)

if __name__=='__main__':run()
