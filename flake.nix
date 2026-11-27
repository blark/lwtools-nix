{
  description = "LWTools — cross-development tools (lwasm, lwlink, lwar, lwcc) for the Motorola 6809 and Hitachi 6309";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs =
    { self, nixpkgs }:
    # x86_64-darwin is intentionally absent: Nixpkgs 26.11 dropped support for
    # it. See https://nixos.org/manual/nixpkgs/unstable/release-notes#x86_64-darwin-26.11
    # aarch64-darwin is still supported and is evaluated like the other systems.
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
        "aarch64-darwin"
      ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in
    {
      packages = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};

          # meta that genuinely applies to both packages.
          commonMeta = {
            license = pkgs.lib.licenses.gpl3Plus;
            homepage = "https://www.lwtools.ca/";
            platforms = systems;
          };

          meta = commonMeta // {
            description = "Cross-development tools for the Motorola 6809 and Hitachi 6309";
            mainProgram = "lwasm";
          };

          # Full toolchain. The version is a single source of truth: it feeds
          # both the derivation's `version` and the release-tarball URL below.
          lwtoolsPkg = pkgs.stdenv.mkDerivation (finalAttrs: {
            pname = "lwtools";
            version = "4.25";

            src = pkgs.fetchurl {
              # Official release tarball for the lwtools-4.25 Mercurial tag.
              # Chosen for portability: it needs no hg client at eval time,
              # unlike an `hg+` flake input or builtins.fetchMercurial.
              url = "https://www.lwtools.ca/releases/lwtools/lwtools-${finalAttrs.version}.tar.gz";
              hash = "sha256-m7l+mH1IbXq9hdBMuYpT9mbwJ4XBCGR7eVxKERxesJ8=";
            };

            # Build every tool (including lwcc) up front; `install-all`
            # then installs all of them.
            buildFlags = [ "all" ];
            # `makeFlags` is the standard nixpkgs idiom for passing `make`
            # variables. `$(out)` is make expanding the environment variable
            # `out`, which stdenv exports as the output path; a bare `$out`
            # would not expand correctly under make.
            # PREFIX is required; PACKAGE_VERSION selects the lwcc install
            # directory ($out/lib/lwcc/<version>).
            makeFlags = [
              "PREFIX=$(out)"
              "PACKAGE_VERSION=${finalAttrs.version}"
            ];
            # Plain `install` only ships the main binaries; `install-all` also
            # installs the lwcc secondary targets and helper libraries.
            installTargets = [ "install-all" ];

            enableParallelBuilding = true;
            strictDeps = true;

            inherit meta;
          });
        in
        {
          # `default` points at the toolchain.
          default = lwtoolsPkg;

          docs = pkgs.stdenv.mkDerivation {
            pname = "lwtools-docs";
            inherit (lwtoolsPkg) version src;
            dontBuild = true;
            installPhase = ''
              mkdir -p $out
              cp -r docs $out/
            '';
            meta = commonMeta // {
              description = "Documentation for the LWTools toolchain";
            };
          };
        }
      );

      checks = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          lwtoolsPkg = self.packages.${system}.default;
        in
        {
          # Assembles a program and asserts the exact bytes, so the check fails
          # on wrong output rather than merely on exit code 0.
          example =
            pkgs.runCommand "lwtools-example"
              {
                # nativeBuildInputs puts $out/bin on PATH, so `lwasm` runs by name.
                nativeBuildInputs = [ lwtoolsPkg ];
              }
              ''
                mkdir -p $out
                # lwasm is EDTASM-style: a TAB separates the label from the
                # instruction, so each line is tab-prefixed.
                printf '\torg $C000\n\tlda #$01\n\tsta $0040\n\tjmp $C000\n' > program.asm
                lwasm -f raw -o program.bin program.asm
                printf '\x86\x01\x97\x40\x7e\xc0\x00' > expected.bin
                cmp program.bin expected.bin
                cp program.bin $out/image.bin
              '';
        }
      );

      devShells = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          lwtoolsPkg = self.packages.${system}.default;
        in
        {
          default = pkgs.mkShell {
            packages = [ lwtoolsPkg ];
          };
        }
      );

      formatter = forAllSystems (system: nixpkgs.legacyPackages.${system}.nixfmt);

    };
}
