let
  pkgs = import <nixpkgs> {};

in
pkgs.mkShell {

  nativeBuildInputs = [ pkgs.pkg-config ];

  buildInputs = with pkgs; [
    gcc
    unity-test
    sdl3
    # works without or with `SDL_VIDEO_DRIVER=x11 ./rv32i` if one wants to rely on X11
    #libdecor
  ];

  shellHook = ''
    export LD_LIBRARY_PATH="${pkgs.libdecor}/lib:$LD_LIBRARY_PATH"
  '';
}
