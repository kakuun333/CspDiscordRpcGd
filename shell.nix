{ pkgs ? import <nixpkgs> { } }:

let
  # Godot's Linux template uses dlopen, so the linker cannot discover these
  # dependencies from DT_NEEDED. Embed their paths before Godot appends the PCK.
  runtimePath = pkgs.lib.makeLibraryPath (with pkgs; [
    libx11 libxcursor libxext libxi libxinerama libxrandr libxrender libxkbcommon
    libglvnd wayland libdecor
    fontconfig dbus systemdLibs alsa-lib libpulseaudio speechd-minimal
  ]);
  sconsWithRuntime = pkgs.writeShellScriptBin "scons" ''
    if [[ " $* " == *" platform=linuxbsd "* && " $* " == *" target=template_release "* ]]; then
      set -- "$@" "linkflags=-Wl,-rpath,${runtimePath}"
    fi
    exec ${pkgs.scons}/bin/scons "$@"
  '';
in
pkgs.mkShell {
  packages = with pkgs; [
    git
    nodejs
    python3
    sconsWithRuntime
    cmake
    ninja
    pkg-config
    libx11
    libxcb
    libxau
    libxdmcp
    systemdLibs
    godot_4_6
  ];

  # build.py runs Godot from the project root. Keep its native Linux
  # release template separate from the user's editor and export templates.
  GODOT_PATH = pkgs.writeShellScript "godot-export" ''
    set -eu
    export XDG_DATA_HOME="$PWD/.godot/nix-data"
    mkdir -p "$XDG_DATA_HOME/godot"
    ln -sfnT ${pkgs.godot_4_6.export-template}/share/godot/export_templates \
      "$XDG_DATA_HOME/godot/export_templates"
    exec ${pkgs.godot_4_6}/bin/godot "$@"
  '';
}
