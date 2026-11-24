{
  description = "gcare - static reverse engineering of a 2000 RTS (gc.exe recompile)";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
      in
      {
        packages = {
          default = pkgs.stdenv.mkDerivation {
            pname = "ground-control-re";
            version = "0.1.0";
            src = ./.;
            nativeBuildInputs = [ pkgs.cmake ];
            buildInputs = [ pkgs.zlib ];
            cmakeFlags = [ "-DCMAKE_BUILD_TYPE=Release" ];
            installPhase = ''
              mkdir -p $out/bin
              cp gc gcsdf $out/bin/
            '';
          };

          # Windows 10/11 cross-compile via mingw-w64
          windows = pkgs.pkgsCross.mingw32.stdenv.mkDerivation {
            pname = "ground-control-re-windows";
            version = "0.1.0";
            src = ./.;
            nativeBuildInputs = [ pkgs.cmake ];
            buildInputs = [ pkgs.pkgsCross.mingw32.zlib ];
            cmakeFlags = [ "-DCMAKE_BUILD_TYPE=Release" ];
            installPhase = ''
              mkdir -p $out/bin
              cp gc.exe gcsdf.exe $out/bin/
            '';
          };
        };

        devShells.default = pkgs.mkShell {
          packages = [
            # Build tools
            pkgs.cmake
            pkgs.gnumake
            pkgs.gcc
            pkgs.pkg-config

            # Windows cross-compile
            pkgs.pkgsCross.mingw32.stdenv.cc

            # Ghidra decompilation pipeline
            pkgs.ghidra
            pkgs.jdk

            # Misc
            pkgs.zlib
            pkgs.git
          ];

          shellHook = ''
            echo "gcare dev shell"
            echo "  Linux build:  cmake -B build && cmake --build build"
            echo "  Windows:      cmake -B build-win -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw.cmake && cmake --build build-win"
            echo "  Ghidra:       analyzeHeadless <proj> -import <binary> -scriptPath scripts -postScript DecompileAll.java"
          '';
        };
      });
}
