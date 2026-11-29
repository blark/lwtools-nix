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

## Patches

`patches/` carries five fixes from the M6809 LLVM backend (`blark/llvm-m6809`,
`nix/lwtools-patches`), applied to the unchanged 4.25 release:

- 0001, 0002, 0004, 0005: `lw_expr` stays near-linear on large modules that use
  `pragma autobranchlength,noforwardrefmax` (expression copies, sums of distinct
  line lengths, affine term collection, leaf resolution). A 13,700-line
  compiler-generated module assembles in 4.7 s instead of 8 min 22 s, to the
  same object bytes.
- 0003: `--pragma=cescapes` accepts `\"` inside strings.

The build runs their regressions (`tests/`): `lw_expr` unit checks, a bounded
branch-relaxation run that checks the linked bytes, and C-escaped strings.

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
