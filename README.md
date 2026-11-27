# lwtools (Nix flake)

An idiomatic Nix flake that builds [LWTOOLS](https://www.lwtools.ca/) — a set
of cross-development tools (lwasm, lwlink, lwar, lwcc) for the Motorola 6809
and Hitachi 6309 microprocessors.

## Usage

```sh
# Build the toolchain
nix build

# Build the docs
nix build .#docs

# Run the example assembly check (assembles a program and asserts the bytes)
nix build .#checks.x86_64-linux.example

# Try it in an interactive shell (toolchain is on PATH)
nix develop

# Format the flake (uses the formatter.<system> output)
nix fmt

# List all outputs
nix flake show
```

Outputs:

| Output                | Description                                          |
| --------------------- | ---------------------------------------------------- |
| `packages.default`    | The full LWTools toolchain (`lwasm`, `lwlink`, …)    |
| `packages.docs`       | The documentation (`docs/`)                          |
| `checks.example`      | Assembles a program with the built toolchain         |
| `devShells.default`   | Shell with the toolchain on PATH                     |
| `formatter`           | `nixfmt`                                             |

> Checks are run with `nix build .#checks.<system>.<name>` — they are not
> programs, so `nix run` does not apply to them.

## Where the source comes from

LWTools' version control is a **Mercurial** repository
(<https://www.lwtools.ca/hg/>), tagged `lwtools-4.25`. This flake ships the
official release tarball for that tag instead of fetching the hg repo live, for
one reason:

- **Portability and sandbox-clean eval.** The tarball is fetched and
  content-addressed by hash at build time, so evaluation and the build itself
  need no Mercurial client and no network. This keeps the flake reproducible and
  the build fully sandboxed.

This is the same pattern `fetchFromGitHub` relies on: a hash-pinned source
fetched with `fetchurl`.

(mercurial *can* be used from Nix — `builtins.fetchMercurial` and the `hg+`
flake input type both exist — and an `hg+` input does **not** require the target
repo to contain a `flake.nix`; with `flake = false` it is just a locked source.
We avoid it here only to keep eval offline and client-free, not because Nix
cannot fetch hg.)

### Tracking a newer release

The tarball hash is pinned in `flake.nix`. To bump to a new release, change the
`version` and recompute the tarball's sha256 with:

```sh
nix store prefetch-file --json --hash-type sha256 --name \
  lwtools-4.25.tar.gz \
  https://www.lwtools.ca/releases/lwtools/lwtools-4.25.tar.gz
# take the "hash" field from the JSON output and paste it into flake.nix
```

### Why not a release URL from the hg server?

The LWTools hg server **has no archive endpoint** — archive URLs return 404 —
so there is no official hash-pinned tarball URL to discover and pin by browsing
the repo. The pinned release tarball linked in `flake.nix` is the canonical,
version-tagged snapshot, so it is used directly.

## Building upstream directly from hg

If you specifically need the current hg tip rather than a pinned release,
clone it yourself and point `src` at the checked-out tree:

```sh
hg clone https://www.lwtools.ca/hg/ lwtools
```

Then set `src = ./lwtools;` in `flake.nix` (the tree builds with the same
`make all` / `make install-all` steps).
