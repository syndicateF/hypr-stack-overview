{
    description = "A native 3D stack overview plugin for Hyprland";

    inputs = {
        nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
        hyprland.url = "github:hyprwm/Hyprland";
        flake-parts = {
            url = "github:hercules-ci/flake-parts";
            inputs.nixpkgs-lib.follows = "nixpkgs";
        };
    };

    outputs = inputs @ {
        self,
        nixpkgs,
        hyprland,
        flake-parts,
        ...
    }:
        flake-parts.lib.mkFlake {inherit inputs;} {
            systems = ["x86_64-linux"];

            perSystem = {
                config,
                pkgs,
                system,
                ...
            }: let
                hl = hyprland.packages.${system}.hyprland;
            in {
                packages.stackoverview = pkgs.stdenv.mkDerivation {
                    pname = "hypr-stack-overview";
                    version = self.shortRev or self.dirtyShortRev or "unknown";
                    src = ./.;

                    inherit (hl) buildInputs;
                    nativeBuildInputs =
                        hl.nativeBuildInputs
                        ++ [
                            hl
                            pkgs.gcc14
                            pkgs.pkg-config
                            pkgs.lua5_4
                        ];

                    enableParallelBuilding = true;

                    buildPhase = ''
                        runHook preBuild
                        export STACKOVERVIEW_BUILD_VERSION="${self.shortRev or self.dirtyShortRev or "unknown"}"
                        make all
                        runHook postBuild
                    '';

                    installPhase = ''
                        runHook preInstall
                        mkdir -p "$out/lib"
                        cp stackoverview.so "$out/lib/libstackoverview.so"
                        runHook postInstall
                    '';
                };

                packages.default = config.packages.stackoverview;

                devShells.default = pkgs.mkShell {
                    name = "hypr-stack-overview-dev";

                    inputsFrom = [config.packages.stackoverview];

                    nativeBuildInputs = with pkgs; [
                        meson
                        clang-tools
                        ninja
                        pkg-config
                    ];
                };
            };
        };
}
