{
  description = "The flake for the htils library.";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
    conjure.url = "git+https://codeberg.org/h4rl/conjure.git";
  };

  outputs = {
    self,
    nixpkgs,
    flake-utils,
    conjure,
  }:
    flake-utils.lib.eachDefaultSystem (system: let
      pkgs = import nixpkgs {inherit system;};
      pversion = "0.1.0";

      nativeInputs = [
        conjure.packages.${system}.default
        pkgs.doxygen
      ];

      # Shared libraries are `.so` everywhere but Darwin.
      libExt =
        if pkgs.stdenv.hostPlatform.isDarwin
        then "dylib"
        else "so";

      mkHtils = {
        name,
        profile,
        lib,
        kind ? "shared",
        pc,
      }: let
        artifact =
          if kind == "static"
          then "lib/${profile}/${lib}.a"
          else "lib/${profile}/${lib}.${libExt}";
        artifactStem = pkgs.lib.removePrefix "lib" lib;

        # Only the debug profiles declare a tests block, so every package runs
        # the debug suite, threadsafe or not. Darwin has no LeakSanitizer, so it
        # uses the matching debug profile without `leak`.
        threadsafe = pkgs.lib.hasInfix "threadsafe" profile;
        testProfile =
          if pkgs.stdenv.hostPlatform.isDarwin
          then
            (
              if threadsafe
              then "htils-debug-macos-threadsafe"
              else "htils-debug-macos"
            )
          else
            (
              if threadsafe
              then "htils-debug-threadsafe"
              else "htils-debug"
            );
      in
        pkgs.stdenv.mkDerivation {
          pname = name;
          version = pversion;

          src = ./.;

          nativeBuildInputs = nativeInputs;
          outputs = ["out" "doc"];

          buildPhase = ''
            runHook preBuild
            conjure as ${profile} build --no-progress
            doxygen
            runHook postBuild
          '';

          doCheck = true;
          checkPhase = ''
            runHook preCheck
            conjure as ${testProfile} test --no-progress
            runHook postCheck
          '';

          installPhase = ''
            runHook preInstall
            mkdir -p $out/lib/pkgconfig
            mkdir -p $out/include/htils/
            mkdir -p $doc/share/doc/htils/

            cp ${artifact} $out/lib
            sed -e "s|^prefix=.*|prefix=$out|" \
              -e "s|^libdir=.*|libdir=$out/lib|" \
              lib/${profile}/pkgconfig/${artifactStem}.pc \
              > $out/lib/pkgconfig/${pc}

            cp include/htils.h $out/include
            cp include/htils/* $out/include/htils/
            cp -r doc/html/* $doc/share/doc/htils/

            runHook postInstall
          '';
        };
    in {
      packages = {
        htils = mkHtils {
          name = "htils";
          profile = "htils-release";
          lib = "libhtils";
          pc = "htils.pc";
        };

        htils-static = mkHtils {
          name = "htils-static";
          profile = "htils-release-static";
          lib = "libhtils";
          kind = "static";
          pc = "htils-static.pc";
        };

        htils-debug = mkHtils {
          name = "htils-debug";
          profile = "htils-debug";
          lib = "libhtils-debug";
          kind = "static";
          pc = "htils-debug.pc";
        };

        htils-threadsafe = mkHtils {
          name = "htils-threadsafe";
          profile = "htils-release-threadsafe";
          lib = "libhtils-threadsafe";
          pc = "htils-threadsafe.pc";
        };

        htils-debug-threadsafe = mkHtils {
          name = "htils-debug-threadsafe";
          profile = "htils-debug-threadsafe";
          lib = "libhtils-debug-threadsafe";
          kind = "static";
          pc = "htils-debug-threadsafe.pc";
        };

        htils-threadsafe-static = mkHtils {
          name = "htils-threadsafe-static";
          profile = "htils-release-static-threadsafe";
          lib = "libhtils-threadsafe";
          kind = "static";
          pc = "htils-threadsafe-static.pc";
        };
      };

      devShells.default = pkgs.mkShell {
        name = "htils";
        description = "A small set of utilities that i use very often.";

        buildInputs = pkgs.lib.optionals pkgs.stdenv.hostPlatform.isLinux (
          with pkgs; [
            glibc
            glibc.static
          ]
        );

        packages = with pkgs; [
          bear
          doxygen
          pandoc
          bun
          conjure.packages.${system}.default

          clang-tools
          nixd
          prettierd
          ## doctoc
        ];
      };
    });
}
