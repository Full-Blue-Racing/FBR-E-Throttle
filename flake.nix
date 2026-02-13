{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

    systems.url = "github:nix-systems/default";

    flake-utils = {
      url = "github:numtide/flake-utils";
      inputs.systems.follows = "systems";
    };

    fenix = {
      url = "github:nix-community/fenix";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = {
    nixpkgs,
    fenix,
    flake-utils,
    ...
  }: flake-utils.lib.eachDefaultSystem (system:
    let
      inherit (nixpkgs) lib;
      
      pkgs = nixpkgs.legacyPackages.${system};

      rustToolchain = fenix.packages.${system}.stable;

      # rustPlatform = pkgs.makeRustPlatform {
      #   cargo = rustToolchain.toolchain;
      #   rustc = rustToolchain.toolchain;
      # };
    in {
      devShells.default = (
        let
          # platformio-python = pkgs.python313.withPackages
          #   (python-pkgs: with python-pkgs; [
          #     platformio
          #   ]);

          overlay = final: prev: {
            platformio-core = prev.platformio-core.overrideAttrs (oldAttrs: {
              propagatedBuildInputs = oldAttrs.propagatedBuildInputs ++ [
                final.python313Packages.pip
              ];
            });
          };
        in (pkgs.buildFHSEnv {
          name = "platformio-fhs";

          overlays = [ overlay ];

          targetPkgs = pkgs: (with pkgs; [
            platformio-core
            # llvmPackages.clang-tools
            python313
            ccls
            unzip
            zip
          ]);

          extraBashrc = ''
            echo "Entering PlatformIO FHS Environment"
            export PLATFORMIO_CORE_DIR=$PWD/.platformio
          '';
        }).env
      );
    });
}
