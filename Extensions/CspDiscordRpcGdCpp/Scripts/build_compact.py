"""Build a desktop Release template from stock Godot and export with the project build tool."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

EXT = Path(__file__).resolve().parents[1]
ROOT = EXT.parents[1]
BUILD = EXT / "Build"
ENGINE = BUILD / "GodotTemplate462"
TAG = "4.6.2-stable"
REVISION = "001aa128b1cd80dc4e47e823c360bccf45ed6bad"
# Same static SDK as the desktop workflows in the pinned Godot checkout.
ACCESSKIT = BUILD / "accesskit-c-0.21.2"
SDK_SHA256 = "02a08691b78fc6f8f88f6546e997b9f90b4ecbedf5ca5c621dbab144a4b18964"
EXPORTER = ROOT / ".agents/skills/godot-cpp-guide/scripts/build.py"
HOSTS = {"win32": "windows", "darwin": "macos", "linux": "linux"}
TEMPLATES = {
    "windows": "godot.windows.template_release.x86_64.exe",
    "macos": "godot_macos.zip",
    "linux": "godot.linuxbsd.template_release.x86_64",
}
MODULES = ("text_server_adv", "freetype", "svg", "jpg", "webp", "bmp", "mbedtls")


def check_source():
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ENGINE, text=True).strip()
    if revision != REVISION:
        sys.exit(f"Expected Godot {TAG} at {REVISION} in {ENGINE}, found {revision}")
    changes = subprocess.check_output(["git", "status", "--porcelain"], cwd=ENGINE, text=True)
    if changes:
        sys.exit(f"Expected unmodified Godot sources in {ENGINE}. Local changes:\n{changes}")


def verify_sdk(archive):
    with archive.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != SDK_SHA256:
            sys.exit(f"AccessKit checksum mismatch: {archive}")


def prepare_accesskit(target):
    archive = BUILD / (ACCESSKIT.name + ".zip")
    if archive.exists():
        verify_sdk(archive)
    else:
        url = "https://github.com/godotengine/godot-accesskit-c-static/releases/download/0.21.2/" + archive.name
        print(f"Downloading {url}", flush=True)
        with tempfile.TemporaryDirectory(dir=BUILD) as temp:
            download = Path(temp) / archive.name
            urllib.request.urlretrieve(url, download)
            verify_sdk(download)
            download.replace(archive)
    libraries = {
        "windows": ["windows/x86_64/msvc/static/accesskit.lib"],
        "linux": ["linux/x86_64/static/libaccesskit.a"],
        "macos": ["macos/x86_64/static/libaccesskit.a", "macos/arm64/static/libaccesskit.a"],
    }
    with zipfile.ZipFile(archive) as sdk:
        for path in ["include/accesskit.h", *("lib/" + lib for lib in libraries[target])]:
            sdk.extract(f"{ACCESSKIT.name}/{path}", BUILD)


def commands(target, jobs):
    engine_platform = "linuxbsd" if target == "linux" else target
    options = [
        "scons", f"platform={engine_platform}", "target=template_release",
        "optimize=size_extra", "lto=full", "graphite=no", "production=no",
        f"accesskit_sdk_path={ACCESSKIT.as_posix()}", "vulkan=no", "opengl3=yes",
        "disable_3d=yes", "disable_physics_2d=yes",
        "disable_navigation_2d=yes", "modules_enabled_by_default=no",
        *(f"module_{name}_enabled=yes" for name in MODULES), f"-j{jobs}",
    ]
    if target == "macos":
        # Godot combines the two slices and packages the app layout on the last pass.
        yield [*options, "metal=no", "arch=x86_64"]
        yield [*options, "metal=no", "arch=arm64", "generate_bundle=yes"]
    elif target == "windows":
        yield [*options, "d3d12=no", "arch=x86_64"]
    else:
        yield [*options, "arch=x86_64"]


def prepare_template(target, jobs, destination):
    BUILD.mkdir(parents=True, exist_ok=True)
    if not ENGINE.exists():
        subprocess.run(["git", "clone", "--depth", "1", "--branch", TAG, "--single-branch",
                        "https://github.com/godotengine/godot.git", str(ENGINE)], check=True)
    check_source()
    prepare_accesskit(target)
    for command in commands(target, jobs):
        subprocess.run(command, cwd=ENGINE, check=True)
    check_source()
    binary = ENGINE / "bin" / TEMPLATES[target]
    if target == "linux":
        # Godot appends .llvm when Clang is selected on Linux.
        llvm = binary.with_name(binary.name + ".llvm")
        if llvm.is_file() and binary.is_file():
            sys.exit(f"Both GCC and Clang templates exist in {binary.parent}. Keep only the active compiler's output.")
        if llvm.is_file():
            binary = llvm
    if not binary.is_file() or not binary.stat().st_size:
        sys.exit(f"Missing template: {binary}")
    if target == "macos":
        member = "macos_template.app/Contents/MacOS/godot_macos_release.universal"
        with zipfile.ZipFile(binary) as bundle, tempfile.TemporaryDirectory(dir=BUILD) as tmp:
            executable = bundle.extract(member, tmp)
            subprocess.run(["lipo", executable, "-verify_arch", "x86_64", "arm64"], check=True)
    destination.parent.mkdir(exist_ok=True)
    if target == "windows":
        # Godot silently skips the console launcher if it is missing beside the template.
        wrapper = binary.with_suffix(".console.exe")
        if not wrapper.is_file() or not wrapper.stat().st_size:
            sys.exit(f"Missing console wrapper: {wrapper}")
        shutil.copy2(wrapper, destination.with_suffix(".console.exe"))
    shutil.copy2(binary, destination)
    print(f"Compact template: {destination} ({destination.stat().st_size / 2**20:.2f} MiB)", flush=True)


def export_config(target):
    config = json.loads((ROOT / "godot-cpp.build.json").read_text(encoding="utf-8"))
    settings = config["platforms"][target]
    settings["enabled"] = True
    settings["exportPreset"] += " Compact"
    config["paths"]["export"] += "-Compact"
    return config


def main():
    host = HOSTS.get(sys.platform)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1))
    parser.add_argument("--template-only", action="store_true", help="Build only the engine template")
    parser.add_argument("--dry-run", action="store_true", help="Inspect commands without downloading or building")
    parser.add_argument("--platform", choices=TEMPLATES, default=host, help="Defaults to the host OS")
    args = parser.parse_args()
    target = args.platform
    if args.jobs < 1 or not target:
        parser.error("Use a supported desktop platform and a positive job count")
    if not args.dry_run and target != host:
        parser.error(f"Run the build on {target}. Only --dry-run supports a different host.")
    if not args.dry_run and target != "macos" and platform.machine().lower() not in ("amd64", "x86_64"):
        parser.error("The Windows and Linux project binaries require an x86_64 host")

    config = export_config(target)
    preset = config["platforms"][target]["exportPreset"]
    destination = BUILD / "CompactTemplates" / TEMPLATES[target]
    config_path = BUILD / f"compact-{target}.build.json"
    export = [sys.executable, str(EXPORTER), "--non-interactive", "--project-root", ".",
              "--config", str(config_path.relative_to(ROOT)), "--platform", target,
              "--operation", "export", "--configuration", "Release", "--jobs", str(args.jobs)]
    if args.dry_run:
        for command in commands(target, args.jobs):
            print(" ".join(command))
        print(f"Template: {destination}")
        if not args.template_only:
            print(f"Preset: {preset}")
            print(" ".join(export))
        return
    if not args.template_only and not EXPORTER.is_file():
        parser.error(f"Install godot-cpp-guide or use --template-only. Missing {EXPORTER}")
    prepare_template(target, args.jobs, destination)
    if not args.template_only:
        config_path.write_text(json.dumps(config, indent=4) + "\n", encoding="utf-8")
        subprocess.run(export, cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
