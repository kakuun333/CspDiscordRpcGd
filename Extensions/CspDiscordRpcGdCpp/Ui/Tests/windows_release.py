"""Measure an isolated Windows export and exercise singleton activation without real user settings."""
import argparse
import ctypes as win
from ctypes import wintypes as wt
import json
from pathlib import Path
import shutil
import statistics
import subprocess
import tempfile
import time

EXT = Path(__file__).resolve().parents[2]
MIB = 1024**2
EXE = "CspDiscordRpcGd.exe"
CONSOLE = "CspDiscordRpcGd.console.exe"
DLL = "CspDiscordRpcGdCpp.windows.release.x86_64.dll"
user = win.WinDLL("user32", use_last_error=True)
kernel = win.WinDLL("kernel32", use_last_error=True)


class Memory(win.Structure):
    _fields_ = [("cb", wt.DWORD), ("faults", wt.DWORD)] + [
        (name, win.c_size_t) for name in ("peak", "working", "peak_paged", "paged", "peak_pool",
                                         "pool", "pagefile", "peak_pagefile", "private", "resident", "shared")]


kernel.K32GetProcessMemoryInfo.argtypes = [wt.HANDLE, win.POINTER(Memory), wt.DWORD]
kernel.OpenProcess.argtypes = [wt.DWORD, wt.BOOL, wt.DWORD]
kernel.OpenProcess.restype = wt.HANDLE
kernel.CloseHandle.argtypes = [wt.HANDLE]


def measure(process):
    handle = kernel.OpenProcess(0x1000, False, process.pid)
    if not handle:
        raise win.WinError(win.get_last_error())
    try:
        data = Memory()
        data.cb = win.sizeof(data)
        if not kernel.K32GetProcessMemoryInfo(handle, win.byref(data), data.cb):
            raise win.WinError(win.get_last_error())
        return [getattr(data, key) / MIB for key in ("working", "private", "resident")]
    finally:
        kernel.CloseHandle(handle)


def launch(folder, name, frames, extra=()):
    return subprocess.Popen([str(folder / EXE), "--log-file", str(folder / (name + ".log")),
                             "--quit-after", str(frames), *extra], cwd=folder)


def check_exit(proc, folder, name):
    assert proc.wait(timeout=35) == 0, name
    log_path = folder / (name + ".log")
    if log_path.exists():
        log = log_path.read_text(encoding="utf-8")
        assert "ERROR:" not in log, log


def exercise_activation(process, folder, config):
    callback = win.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    user.GetWindowThreadProcessId.argtypes = [wt.HWND, win.POINTER(wt.DWORD)]
    user.IsWindow.argtypes = [wt.HWND]
    user.IsWindowVisible.argtypes = [wt.HWND]
    user.IsIconic.argtypes = [wt.HWND]
    windows = []

    @callback
    def visit(hwnd, _):
        pid = wt.DWORD()
        user.GetWindowThreadProcessId(hwnd, win.byref(pid))
        if pid.value == process.pid and user.IsWindowVisible(hwnd):
            windows.append(hwnd)
        return True

    user.EnumWindows(visit, 0)
    assert windows, "no primary window"
    hwnd = windows[0]
    user.PostMessageW.argtypes = [wt.HWND, wt.UINT, wt.WPARAM, wt.LPARAM]
    assert user.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE with the tray preference enabled
    for _ in range(40):
        if not user.IsWindowVisible(hwnd):
            break
        time.sleep(0.05)
    assert process.poll() is None and user.IsWindow(hwnd), "primary closed instead of hiding"
    assert not user.IsWindowVisible(hwnd), "tray window still visible on the taskbar"
    before = config.stat().st_mtime_ns, config.read_bytes()
    start = time.monotonic()
    second = launch(folder, "second", 120)
    check_exit(second, folder, "second")
    print("Second launch (ms)", round((time.monotonic() - start) * 1000))
    for _ in range(60):
        if user.IsWindowVisible(hwnd) and not user.IsIconic(hwnd):
            break
        time.sleep(0.05)
    assert process.poll() is None and user.IsWindowVisible(hwnd) and not user.IsIconic(hwnd), "original window not restored"
    assert before == (config.stat().st_mtime_ns, config.read_bytes()), "secondary wrote settings"
    print("PASS original process restored, settings untouched", flush=True)


def exercise_race(folder):
    racers = [launch(folder, f"race{i}", 300, ["--max-fps", "60"]) for i in range(2)]
    time.sleep(2)
    survivors = sum(p.poll() is None for p in racers)
    for i, proc in enumerate(racers):
        check_exit(proc, folder, f"race{i}")
    assert survivors == 1, f"expected one primary, got {survivors}"
    print("PASS concurrent cold launch elected one primary", flush=True)


def run(args, folder):
    # Exercise the static executable in isolation even if the source folder contains an old DLL.
    binaries = (EXE,) if args.single_file else (EXE, DLL)
    for binary in binaries:
        shutil.copy2(args.release / binary, folder)
    settings = {"InterfaceLocale": args.locale, "SmallImageText": "測試 🎨", "DiscordRichPresenceEnabled": False,
                "CloseAction": 0 if args.singleton else 1}
    config = folder / "Settings.json"
    config.write_text(json.dumps(settings, ensure_ascii=False), encoding="utf-8")
    print("MiB", {name: round((folder / name).stat().st_size / MIB, 3) for name in binaries})
    if args.singleton:
        exercise_race(folder)
    for i in range(args.runs):
        name = "run" + str(i)
        primary = launch(folder, name, 600, ["--max-fps", "60", *args.extra])
        time.sleep(3.0)
        samples = []
        for _ in range(5):
            assert primary.poll() is None, (folder / (name + ".log")).read_text()
            samples.append(measure(primary))
            time.sleep(0.4)
        print("Idle MiB (working set / private commit / private working set if available)",
              [round(statistics.median(col), 2) for col in zip(*samples)], flush=True)
        if args.singleton and i == 0:
            exercise_activation(primary, folder, config)
        check_exit(primary, folder, name)
        restored = json.loads(config.read_bytes())
        for key, value in settings.items():
            assert restored.get(key) == value, f"changed on run {i}: {key}"
        assert "Button1Label" in restored
    if args.console:
        # Test the launcher after the standalone runs so it cannot mask a dependency.
        shutil.copy2(args.release / CONSOLE, folder)
        result = subprocess.run([str(folder / CONSOLE), "--headless", "--quit-after", "3"],
                                cwd=folder, capture_output=True, timeout=20, check=True)
        assert b"Godot Engine" in result.stdout, (result.stdout, result.stderr)
        print("PASS console launcher forwarded engine output", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("release", type=Path)
    parser.add_argument("--runs", type=int, default=2)
    parser.add_argument("--locale", default="zh_TW")
    parser.add_argument("--singleton", action="store_true")
    parser.add_argument("--single-file", action="store_true", help="Run a Compact export without a release DLL")
    parser.add_argument("--console", action="store_true", help="Check console output through the terminal launcher")
    parser.add_argument("extra", nargs="*")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=EXT / "Build") as tmp:
        run(options, Path(tmp))
