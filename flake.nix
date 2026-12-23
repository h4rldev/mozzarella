{
  description = "The dev flake for mozzarella, an image decoder";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
    htils.url = "github:h4rldev/htils";
    conjure.url = "git+https://codeberg.org/h4rl/conjure";
  };

  outputs = {
    self, nixpkgs, htils, conjure
  }: let
    systems = ["x86_64-linux" "aarch64-linux" "aarch64-darwin"];
    forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f (import nixpkgs {inherit system;}));
  in {
    devShells = forAllSystems (pkgs: {
      default = pkgs.mkShell {
        name = "mozzarella-dev";

        buildInputs = with pkgs; [
          gcc
          mold
          pkg-config
          htils.packages.${pkgs.stdenv.hostPlatform.system}.htils-threadsafe
          htils.packages.${pkgs.stdenv.hostPlatform.system}.htils-debug-threadsafe

          libjpeg_turbo
          libwebp
          resvg
          wuffs
        ];

        packages = with pkgs; [
          clang-tools
          conjure.packages.${pkgs.stdenv.hostPlatform.system}.default
        ];
      };
    });
  };
}
