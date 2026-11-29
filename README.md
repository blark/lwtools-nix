# lwtools-nix

A Nix flake for [LWTOOLS](https://www.lwtools.ca/) 4.25: `lwasm`, `lwlink`, `lwar` and `lwcc`,
cross-development tools for the Motorola 6809 and Hitachi 6309.

```sh
nix build                                     # the toolchain
nix build .#docs                              # its documentation
nix develop                                   # a shell with the tools on PATH
nix build .#checks.x86_64-linux.example       # assemble a program and check its bytes
```

Use it from another flake:

```nix
inputs.lwtools.url = "github:blark/lwtools-nix";
# lwtools.packages.${system}.default
```

Systems: `x86_64-linux`, `aarch64-linux`, `aarch64-darwin`.

## Source

The official release tarball, pinned by hash in `flake.nix` (the upstream Mercurial server has
no archive endpoint). To move to a new release, change `version` and update the hash:

```sh
nix store prefetch-file --json --hash-type sha256 \
  https://www.lwtools.ca/releases/lwtools/lwtools-<version>.tar.gz
```

## License

The flake: MIT (see [LICENSE](LICENSE)). LWTOOLS itself: GPL-3.0-or-later, fetched at build
time, not included here.
