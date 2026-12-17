"""The tray icon (Windows): click it to open BTL Music's page; right-click for Open and Quit.

Plain Windows calls through ctypes, so nothing extra is packed into the app. Anywhere else, or if Windows says
no, there's simply no icon: the page's Quit button still works.
"""
import ctypes, sys, threading

WM_DESTROY, WM_COMMAND, WM_CLOSE = 0x0002, 0x0111, 0x0010
WM_LBUTTONUP, WM_RBUTTONUP, WM_LBUTTONDBLCLK = 0x0202, 0x0205, 0x0203
WM_APP_TRAY = 0x8000 + 1
NIM_ADD, NIM_DELETE = 0, 2
NIF_MESSAGE, NIF_ICON, NIF_TIP = 1, 2, 4
MF_STRING = 0
TPM_RIGHTBUTTON, TPM_RETURNCMD, TPM_NONOTIFY = 0x0002, 0x0100, 0x0080
ID_OPEN, ID_QUIT = 1, 2


def start(open_page, quit_app, tip="BTL Music"):
    """Shows the icon from a thread of its own. Returns an object with stop(), or None (no icon here)."""
    if sys.platform != "win32":
        return None
    t = _Tray(open_page, quit_app, tip)
    th = threading.Thread(target=t.run, name="tray", daemon=True)
    th.start()
    t.ready.wait(3)
    return t if t.ok else None


class _Tray:
    def __init__(self, open_page, quit_app, tip):
        self.open_page, self.quit_app, self.tip = open_page, quit_app, tip
        self.ready = threading.Event(); self.ok = False; self.hwnd = None; self.nid = None

    def run(self):
        try:
            self._run()
        except Exception:
            self.ready.set()          # no icon, nothing else breaks

    def _run(self):
        from ctypes import wintypes as w
        u32, s32, k32 = ctypes.windll.user32, ctypes.windll.shell32, ctypes.windll.kernel32
        LRESULT = ctypes.c_ssize_t
        WNDPROC = ctypes.WINFUNCTYPE(LRESULT, w.HWND, w.UINT, w.WPARAM, w.LPARAM)
        u32.DefWindowProcW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]; u32.DefWindowProcW.restype = LRESULT
        u32.CreateWindowExW.argtypes = [w.DWORD, w.LPCWSTR, w.LPCWSTR, w.DWORD, ctypes.c_int, ctypes.c_int, ctypes.c_int,
                                        ctypes.c_int, w.HWND, w.HMENU, w.HINSTANCE, w.LPVOID]
        u32.CreateWindowExW.restype = w.HWND
        u32.TrackPopupMenu.argtypes = [w.HMENU, w.UINT, ctypes.c_int, ctypes.c_int, ctypes.c_int, w.HWND, w.LPVOID]
        u32.AppendMenuW.argtypes = [w.HMENU, w.UINT, ctypes.c_size_t, w.LPCWSTR]
        u32.CreatePopupMenu.restype = w.HMENU
        u32.LoadIconW.restype = w.HICON; u32.LoadIconW.argtypes = [w.HINSTANCE, w.LPVOID]
        s32.ExtractIconW.restype = w.HICON; s32.ExtractIconW.argtypes = [w.HINSTANCE, w.LPCWSTR, w.UINT]
        u32.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
        k32.GetModuleHandleW.restype = w.HMODULE

        class WNDCLASSW(ctypes.Structure):
            _fields_ = [("style", w.UINT), ("lpfnWndProc", WNDPROC), ("cbClsExtra", ctypes.c_int), ("cbWndExtra", ctypes.c_int),
                        ("hInstance", w.HINSTANCE), ("hIcon", w.HICON), ("hCursor", w.HANDLE), ("hbrBackground", w.HBRUSH),
                        ("lpszMenuName", w.LPCWSTR), ("lpszClassName", w.LPCWSTR)]

        class NOTIFYICONDATAW(ctypes.Structure):
            _fields_ = [("cbSize", w.DWORD), ("hWnd", w.HWND), ("uID", w.UINT), ("uFlags", w.UINT),
                        ("uCallbackMessage", w.UINT), ("hIcon", w.HICON), ("szTip", w.WCHAR * 128),
                        ("dwState", w.DWORD), ("dwStateMask", w.DWORD), ("szInfo", w.WCHAR * 256),
                        ("uVersion", w.UINT), ("szInfoTitle", w.WCHAR * 64), ("dwInfoFlags", w.DWORD),
                        ("guidItem", ctypes.c_byte * 16), ("hBalloonIcon", w.HICON)]
        s32.Shell_NotifyIconW.argtypes = [w.DWORD, ctypes.POINTER(NOTIFYICONDATAW)]

        hinst = k32.GetModuleHandleW(None)
        taskbar_created = u32.RegisterWindowMessageW("TaskbarCreated")    # Explorer restarted: show the icon again

        def menu():
            m = u32.CreatePopupMenu()
            u32.AppendMenuW(m, MF_STRING, ID_OPEN, "Open BTL Music")
            u32.AppendMenuW(m, MF_STRING, ID_QUIT, "Quit BTL Music")
            pt = w.POINT(); u32.GetCursorPos(ctypes.byref(pt))
            u32.SetForegroundWindow(self.hwnd)          # so the menu closes when you click elsewhere
            cmd = u32.TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, self.hwnd, None)
            u32.DestroyMenu(m)
            if cmd: u32.PostMessageW(self.hwnd, WM_COMMAND, cmd, 0)

        def proc(hwnd, msg, wp, lp):
            if msg == WM_APP_TRAY:
                if lp in (WM_LBUTTONUP, WM_LBUTTONDBLCLK): self._call(self.open_page)
                elif lp == WM_RBUTTONUP: menu()
                return 0
            if msg == WM_COMMAND:
                if wp == ID_OPEN: self._call(self.open_page)
                elif wp == ID_QUIT:
                    self._remove()
                    self._call(self.quit_app)
                return 0
            if msg == taskbar_created and self.nid is not None:
                s32.Shell_NotifyIconW(NIM_ADD, ctypes.byref(self.nid)); return 0
            if msg == WM_CLOSE:
                self._remove(); u32.DestroyWindow(hwnd); return 0
            if msg == WM_DESTROY:
                u32.PostQuitMessage(0); return 0
            return u32.DefWindowProcW(hwnd, msg, wp, lp)

        self._proc = WNDPROC(proc)                       # kept, or Windows would call freed memory
        wc = WNDCLASSW(); wc.lpfnWndProc = self._proc; wc.hInstance = hinst; wc.lpszClassName = "BTLMusicTray"
        u32.RegisterClassW(ctypes.byref(wc))
        self.hwnd = u32.CreateWindowExW(0, "BTLMusicTray", "BTL Music", 0, 0, 0, 0, 0, None, None, hinst, None)
        if not self.hwnd:
            self.ready.set(); return
        icon = s32.ExtractIconW(hinst, sys.executable, 0) or u32.LoadIconW(None, ctypes.c_void_p(32512))   # the app's own icon, else Windows' plain one
        nid = NOTIFYICONDATAW(); nid.cbSize = ctypes.sizeof(NOTIFYICONDATAW); nid.hWnd = self.hwnd; nid.uID = 1
        nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; nid.uCallbackMessage = WM_APP_TRAY; nid.hIcon = icon
        nid.szTip = self.tip[:127]
        self.nid = nid; self._s32 = s32; self._u32 = u32
        self.ok = bool(s32.Shell_NotifyIconW(NIM_ADD, ctypes.byref(nid)))
        self.ready.set()
        msg = w.MSG()
        while u32.GetMessageW(ctypes.byref(msg), None, 0, 0) > 0:
            u32.TranslateMessage(ctypes.byref(msg)); u32.DispatchMessageW(ctypes.byref(msg))

    def _call(self, fn):
        threading.Thread(target=fn, daemon=True).start()   # never hold up the icon's own thread

    def _remove(self):
        if self.nid is not None:
            try: self._s32.Shell_NotifyIconW(NIM_DELETE, ctypes.byref(self.nid))
            except Exception: pass
            self.nid = None

    def stop(self):
        """Takes the icon away (call before the app exits, or Windows leaves a dead icon until it's hovered)."""
        self._remove()
        if self.hwnd:
            try: self._u32.PostMessageW(self.hwnd, WM_CLOSE, 0, 0)
            except Exception: pass
