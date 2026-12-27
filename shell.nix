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
    set -eu
    if [[ " $* " == *" platform=linuxbsd "* && " $* " == *" target=template_release "* ]]; then
      set -- "$@" "linkflags=-Wl,-rpath,${runtimePath}"
      ${pkgs.scons}/bin/scons "$@"

      # The Nix editor uses system ICU. Godot looks beside the custom
      # template for break data from the same engine source tree.
      templates=../CompactTemplates
      if [[ " $* " == *" module_static_gdextension_enabled=yes "* ]]; then
        templates+=/Static
      fi
      install -Dm644 thirdparty/icu4c/icudt_godot.dat "$templates/icudt_godot.dat"
      exit 0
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
