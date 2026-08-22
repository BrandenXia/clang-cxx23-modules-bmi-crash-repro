# Clang frontend crash while emitting a reduced BMI after a C++23 module interface change

## Summary

Homebrew Clang 22.1.8 crashed with exit status 139 while emitting the BMI for
the unchanged aggregate module `sakuin.service.local`. The failure appeared
after an upstream named module added an exported method returning
`Result<ByteBuffer>`, where the aliases ultimately contain
`std::expected<std::vector<std::byte>, Error>`.

The frontend crash occurred twice, including during a serial retry. Removing
the unused exported method allowed the same target to build. A later clean,
isolated reconstruction did not reproduce the crash, which makes the available
evidence more consistent with a stateful BMI/import-graph interaction than a
deterministic source-only compiler bug.

This report is therefore a concluded investigation, not a claim of a fully
self-contained crash reproducer. The compiler-generated source and invocation
from the original crash are preserved under `artifacts/original-clang-crash/`.

## Environment

- Homebrew Clang 22.1.8 (`llvm` Cellar revision `22.1.8_2`)
- Target: `arm64-apple-darwin25.6.0`
- Host: Darwin 25.6.0, Apple Silicon T8103
- xmake `v3.1.0+20260808`
- C++23, release mode (`-O3`)
- Clang reduced BMIs (`-fmodules-reduced-bmi`)
- Explicit module files with implicit modules disabled
- Command Line Tools SDK:
  `/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk`

## Original symptom

The daemon target failed while xmake was generating the BMI for
`src/service/local.cppm`. Clang terminated with signal 11 / shell status 139
rather than issuing a source diagnostic. A serial `xmake build -j1 sakuin`
retry failed the same way.

Clang emitted its standard crash reproducer:

- `artifacts/original-clang-crash/local-30f65e.cppm` — 429-line preprocessed
  aggregate module
- `artifacts/original-clang-crash/local-30f65e.sh` — exact `clang -cc1`
  invocation and module-file map

The shell artifact names Sakuin PCM paths relative to the original build tree;
the two files alone are consequently diagnostic artifacts, not a portable
standalone reproducer.

## Candidate triggering transition

The upstream `RowV1SegmentReader` interface added this exported member:

```cpp
core::Result<core::ByteBuffer> key(std::uint64_t ordinal) const;
```

Its implementation loaded a cached physical key from a WARM segment. The
method was not referenced by `sakuin.service.local`; only the reachable exported
module interface changed. Removing that declaration and implementation let the
daemon build finish.

## Controlled results

### Original working tree

| Test | Result |
|---|---|
| Normal daemon build with exported `key()` | Clang frontend crash, status 139 |
| Serial retry with exported `key()` | Same frontend crash |
| Build after removing unused exported `key()` | Success |

### Fresh isolated Sakuin copy

The repository was copied without `.git`, `build`, or `.xmake`, configured with
the same LLVM toolchain, and built serially.

| Test | Result |
|---|---|
| Clean build without `key()` | Success (79.04 s) |
| Incrementally re-add `key()` and rebuild | Success (28.00 s) |

This failed to reproduce the crash and establishes that the method signature
alone is insufficient.

### Four-module reduction in this folder

The project models the relevant chain:

```text
repro.bytes + repro.result
            ↓
       repro.reader
            ↓
       repro.service
            ↓
        repro.local
```

Clean builds of both the no-method control and exported-method candidate
succeed. An incremental no-method to exported-method transition has produced:

```text
src/service.cppm:7:1: error: failed to find module file for module 'repro.bytes'
```

That diagnostic is not the original segfault. It does, however, show an
incremental dependency-map invalidation problem: adding imports to an existing
module interface did not reliably refresh the transitive module-file mapping
consumed while rebuilding downstream modules.

Run all three cases with:

```sh
./reproduce.sh
```

The exact incremental outcome may depend on the xmake cache state. The clean
candidate is expected to compile on this toolchain.

## Expected and actual behavior

Expected: rebuilding a downstream aggregate after a valid exported interface
change should either succeed or produce a stable source/BMI compatibility
diagnostic.

Actual in the original state: Clang dereferenced invalid state and crashed.
Actual in the reduced incremental state: xmake/Clang reported a missing
transitive module file. Neither failure should require changing otherwise valid
source to recover.

## Assessment

The smallest source-only model does not crash, and the full project succeeds
from a clean state. The strongest current hypothesis is an interaction among:

1. an incremental exported-interface/import change;
2. xmake's cached C++ module dependency graph;
3. Clang's explicit reduced-BMI loading across a large import graph; and
4. insufficient frontend robustness when the supplied PCM graph is stale or
   inconsistent.

There may be two bugs: dependency invalidation in xmake and a Clang frontend
crash when consuming the resulting PCM set. This evidence is insufficient to
assign the root cause exclusively to either project.

## Workarounds

- Force a clean module rebuild after changing exported interfaces or imports.
- If a clean rebuild is too expensive, remove the newly exported seam until
  the module cache can be rebuilt coherently.
- Preserve Clang's generated `.cppm` and `.sh` artifacts before cleaning.

Serializing the build is not a workaround; the original failure reproduced
with `-j1`.

## What would be needed for an upstream-quality crash reproducer

An actionable next reduction would archive the exact original PCM closure and
then delete imports one at a time while replaying the generated `clang -cc1`
command. The current generated shell file references roughly the complete
Sakuin module graph, so the 65 KiB source/command pair is not independently
replayable without those binary module inputs. Because the original cache was
subsequently rebuilt successfully, that exact failing PCM state is no longer
available.
