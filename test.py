import tempfile,subprocess,shutil,pathlib,ctypes,time,wave
from ctypes import wintypes as wt
u=ctypes.WinDLL('user32')
u.FindWindowW.restype=wt.HWND
u.SendMessageW.argtypes=[wt.HWND,wt.UINT,wt.WPARAM,wt.LPARAM]
u.GetDlgItem.argtypes=[wt.HWND,ctypes.c_int]
u.GetDlgItem.restype=wt.HWND
with tempfile.TemporaryDirectory() as d:
    folder=pathlib.Path(d)
    exe=shutil.copy('Player.exe',folder)
    with wave.open(str(folder/'test.wav'),'wb') as w:
        w.setparams((1,2,22050,0,'NONE',''))
        w.writeframes(bytes(88200))
    subprocess.run([exe,'--test'],cwd=d,check=True,timeout=10)
    file=folder/'playlist.bin'
    data=str(folder/'test.wav').encode('utf-16le').ljust(520,b'\0')
    file.write_bytes(data)
    for _ in range(2):
        p=subprocess.Popen([exe],cwd=d,startupinfo=subprocess.STARTUPINFO(dwFlags=1,wShowWindow=0))
        try:
            for i in range(50):
                time.sleep(.05)
                h=u.FindWindowW('CoursePlayer',None)
                pid=wt.DWORD()
                u.GetWindowThreadProcessId(wt.HWND(h),ctypes.byref(pid))
                if pid.value==p.pid: break
            assert pid.value==p.pid
            assert u.SendMessageW(u.GetDlgItem(h,10),0x18b,0,0)==1
            u.SendMessageW(h,16,0,0)
            assert p.wait(timeout=5)==0 and file.read_bytes()==data
        finally:
            if p.poll() is None: p.kill()
    print('PASS')
