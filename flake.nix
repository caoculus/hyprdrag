{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";
    flake-parts.url = "github:hercules-ci/flake-parts";
    multiverse.url = "github:fzakaria/nixpkgs-multiverse";
  };
  outputs = {flake-parts, ...} @ inputs:
    flake-parts.lib.mkFlake {inherit inputs;} {
      systems = ["x86_64-linux"];
      perSystem = {
        pkgs,
        system,
        ...
      }: let
        mv = inputs.multiverse.multiverse.${system};
        hyprland-pkgs = mv.at "a799d3e3886d";
        inherit (hyprland-pkgs) hyprland;
      in {
        devShells.default = pkgs.mkShell {
          buildInputs = with pkgs;
            [
              compiledb
              pkg-config
              hyprland
              udev
            ]
            ++ hyprland.buildInputs;
        };
      };
    };
}
