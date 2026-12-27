"""Run native UI integration checks in a disposable copy with RPC off."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--gui", action="store_true")
parser.add_argument("--reduced", action="store_true")
parser.add_argument("--godot", default=os.getenv("GODOT_PATH", "godot"))
args = parser.parse_args()
extension = Path(__file__).resolve().parents[2]
root = extension.parents[1]
stage = Path(tempfile.mkdtemp(prefix="UiTest-", dir=extension / "Build"))
library = "linux.debug.x86_64.so" if sys.platform == "linux" else "windows.debug.x86_64.dll"
for name in ("project.godot", "icon.svg", "bin/CspDiscordRpcGdCpp.gdextension",
             f"bin/CspDiscordRpcGdCpp.{library}", "Resources/Scenes/MainScene.tscn"):
    (stage / name).parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(root / name, stage / name)
shutil.copytree(root / "Resources/Translations", stage / "Resources/Translations")
shutil.copytree(root / "Resources/Fonts", stage / "Resources/Fonts")
(stage / ".godot").mkdir()
(stage / ".godot/extension_list.cfg").write_text("res://bin/CspDiscordRpcGdCpp.gdextension\n")
config = stage / "project.godot"
config.write_text(config.read_text().replace("uid://d4f7evr46uyiu", "res://Resources/Scenes/MainScene.tscn")
                  .replace('CspDiscordRpcGd"', 'CspDiscordRpcGdUiTest"'))
shutil.copyfile(Path(__file__).with_name("smoke.gd"), stage / "smoke.gd")
fixture = stage / "Fixture"
fixture.mkdir()
for i in range(16):
    (fixture / f"CFUC_fixture_{i}.clip").touch()
(stage / "Settings.json").write_text(json.dumps({
    "ClipStudioCommonRootPath": fixture.as_posix(), "DiscordRichPresenceEnabled": False
}))
env = os.environ.copy()
if args.reduced:
    env["CFUC_REDUCED_MOTION"] = "1"
command = [args.godot, "--log-file", "./test.log", "--fixed-fps", "60",
           "--quit-after", "1800", "--script", "smoke.gd"]
if not args.gui:
    command.append("--headless")
print(stage, command, flush=True)
run = subprocess.run(command, env=env, cwd=stage, timeout=90)
log = (stage / "test.log").read_text(encoding="utf-8")
if run.returncode or "TOTAL FAILURES 0" not in log or "SCRIPT ERROR" in log or "ERROR:" in log:
    raise SystemExit("Godot reported errors or the test did not finish. Inspect test.log.")
