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
    packages = forAllSystems (pkgs: let
      system = pkgs.stdenv.hostPlatform.system;
      libExt =
        if pkgs.stdenv.hostPlatform.isDarwin
        then "dylib"
        else "so";

      mkMozzarella = {
        name,
        profile,
      }: let
        artifact = "lib/${profile}/libmozzarella.${libExt}";
      in
        pkgs.stdenv.mkDerivation {
          pname = name;
          version = "0.1.0";

          src = ./.;

          nativeBuildInputs = [
            conjure.packages.${system}.default
            pkgs.gcc
            pkgs.mold
            pkgs.pkg-config
          ];

          buildInputs = [
            htils.packages.${system}.htils-threadsafe
            pkgs.libjpeg_turbo
            pkgs.libwebp
            pkgs.libtiff
            pkgs.resvg
            pkgs.wuffs
            pkgs.lcms2
            pkgs.libavif
            pkgs.libheif
            pkgs.libjxl
          ];

          buildPhase = ''
            runHook preBuild
            conjure as ${profile} build --no-progress
            runHook postBuild
          '';

          doCheck = true;
          # Only the debug profile declares tests, so both packages run the debug suite.
          checkPhase = ''
            runHook preCheck
            conjure as debug test --no-progress
            runHook postCheck
          '';

          installPhase = ''
            runHook preInstall
            mkdir -p $out/lib/pkgconfig
            mkdir -p $out/include/mozzarella

            cp ${artifact} $out/lib
            sed -e "s|^prefix=.*|prefix=$out|" \
              -e "s|^libdir=.*|libdir=$out/lib|" \
              lib/${profile}/pkgconfig/mozzarella.pc \
              > $out/lib/pkgconfig/mozzarella.pc

            cp include/mozzarella.h $out/include
            cp -r include/mozzarella/* $out/include/mozzarella
            runHook postInstall
          '';
        };
    in {
      mozzarella = mkMozzarella {
        name = "mozzarella";
        profile = "release";
      };

      mozzarella-debug = mkMozzarella {
        name = "mozzarella-debug";
        profile = "debug";
      };
    });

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
          libtiff
          resvg
          wuffs
          lcms2
          libavif
          libheif
          libjxl
        ];

        packages = with pkgs; [
          clang-tools
          pandoc
          doxygen
          conjure.packages.${pkgs.stdenv.hostPlatform.system}.default
        ];
      };
    });
  };
}
