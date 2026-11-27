# c-cplusplus-project-example

A Linux C/C++ template. GCC builds the C17 word counter and the C++17 command-line program, `word-count`. The application has no third-party dependencies.

Develop on Linux locally or in a Docker or Podman dev container. Use GNU Make directly, POSIX script (`sh scripts/dev.sh`), or use the configured VS Code tasks.


## Prerequisites

> Note that the setup below assumes you are using Debian or Ubuntu on Linux.

- Container Engine (required for dev container development)
    - Docker:
        ```sh
        curl -fsSL https://get.docker.com -o get-docker.sh
        sudo sh ./get-docker.sh
        ```
    - Podman with the `podman-compose` provider:
        ```sh
        sudo apt update && sudo apt install -y podman podman-compose
        ```
- VS Code, go to `https://code.visualstudio.com/docs/setup/linux` and follow the instructions (Linux specific).
    - VS Code Extensions:
        - Dev Containers `https://marketplace.visualstudio.com/items?itemName=ms-vscode-remote.remote-containers`
        - These already included inside the dev container:
            - C/C++ `https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools`
            - EditorConfig `https://marketplace.visualstudio.com/items?itemName=EditorConfig.EditorConfig`
            - C++ TestMate `https://marketplace.visualstudio.com/items?itemName=matepek.vscode-catch2-test-adapter`
            - Coverage Gutters `https://marketplace.visualstudio.com/items?itemName=ryanluker.vscode-coverage-gutters`

> Run the examples from the project root. From another directory, give `sh` the path to `scripts/dev.sh`.


## Environment Setup

### Dev container

In VS Code, run **Dev Containers: Reopen in Container** and select **C/C++ Project Example (Docker)** or **C/C++ Project Example (Podman)**.

For Podman, configure the host provider as described in `.devcontainer/podman/README.md` first.

The container is configured to do everything needed to prepare the project.

You can skip Local setup without a dev container from here.


### Local setup without a dev container

This is the "manual" approach. Install the development dependencies:

```sh
sudo apt-get update
sudo apt-get install -y \
    afl++ build-essential clang-format-19 clang-tidy-19 cppcheck gdb git lcov libc6-dbg \
    libgtest-dev libgmock-dev valgrind
```


## Build & Run

```sh
sh scripts/dev.sh build release  # or just: sh scripts/dev.sh build
sh scripts/dev.sh build debug
```

| Mode | Compiler settings | Output |
| --- | --- | --- |
| Release (default) | `-O2 -DNDEBUG -Wall -Wextra -Wpedantic` | `src/build/release/word-count-<version>` |
| Debug | `-O0 -g -Wall -Wextra -Wpedantic -Werror` | `src/build/debug/word-count-<version>-debug` |

If you change compiler or linker flags, force a rebuild of the affected mode with `sh scripts/dev.sh rebuild release` or `sh scripts/dev.sh rebuild debug`. Make does not detect flag changes on its own.

`-DNDEBUG` disables standard `assert()` checks; it has no effect on the current application, which has none.

(todo: figure out if we should have assert() or not?!)


### Run the application

Build if needed and run (without a debugger):

```sh
sh scripts/dev.sh run release 'one two'
sh scripts/dev.sh run debug 'one two'
```

You can also run the executable directly once it has been built:

```sh
version=$(cat VERSION)
./src/build/release/word-count-"$version" 'one two'             # prints 2
./src/build/release/word-count-"$version" '  one   two three  ' # prints 3
./src/build/release/word-count-"$version" ''                    # prints 0
```

`word-count` takes one argument, a string, and prints how many words it contains. Spaces, tabs, and other ASCII whitespace separate words.


## Clean

```sh
sh scripts/dev.sh clean
```

This removes `src/build/`


## Debug (in VS Code) the application

In **Run and Debug**, select **Debug Application (GDB)** and press **F5**. Enter any input for the application, for example: `one two`.


## Testing and code quality

### Unit tests and CLI (integration) tests

```sh
sh scripts/dev.sh build-test
sh scripts/dev.sh test
```

We have two test suites:
- `tests/unit/`, uses GoogleTest to call the C word counter from C++, including differnet scenario cases.
    - GoogleMock is available for tests, incase you need to replace a dependency. The word counter itself needs no mock.
- `tests/integration/`, uses GoogleTest to launch the built `word-count` executable and check stdout, stderr, and exit status. Make sets `WORD_COUNT_BIN` to the executable for the selected build mode.

In VS Code, run **Build Tests (Unit + CLI)** before opening **Testing** on a fresh checkout. TestMate discovers both suites and runs the CLI tests against the debug build.


### Dynamic analysis

```sh
sh scripts/dev.sh analyze sanitize
sh scripts/dev.sh analyze valgrind
```

- **GCC ASan/UBSan** builds instrumented executables in `src/build/sanitize/` and runs both suites. AddressSanitizer includes leak detection on supported Linux systems.
- **Valgrind Memcheck** runs both suites on the regular debug binaries and follows the spawned CLI. Memory errors and definite or possible leaks fail the run. `libc6-dbg` provides the glibc symbols Valgrind needs on Debian/Ubuntu. Do not run Valgrind on the sanitizer binaries.


### Static analysis

```sh
sh scripts/dev.sh analyze static
```

- **GCC `-fanalyzer`** analyzes the C implementation.
- **Cppcheck** scans the C and C++ application sources.
- **clang-tidy** checks those same sources for bug-prone patterns using `.clang-tidy`.

These checks do not run the program.


### Fuzzing (local only)

> NB! For reliable crash detection, AFL++ expects a non-piped `kernel.core_pattern`. Running directly on the host does not fix an incompatible crash handler such as Apport: containers share this kernel setting. If you want to leave your host settings unchanged, run AFL++ in a Linux VM with a non-piped core pattern.

Fuzz testing with AFL++.

```sh
sh scripts/dev.sh fuzz
```

For a short smoke test when the crash-handler or CPU-governor check blocks startup:

```sh
AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 AFL_SKIP_CPUFREQ=1 sh scripts/dev.sh fuzz
```



The command builds a separate harness with `afl-clang-fast`. The packaged GCC plugin can reject updates to the distro GCC build even when the reported version matches. Only the fuzz build uses Clang; regular builds still use GCC.

The harness reads up to 4 KiB from stdin and compares `count_words()` with an independent tokenizer. AFL++ starts with `tests/fuzz/corpus/` and stores its queue and findings in `src/build/fuzz/findings/`. Press **Ctrl+C** to stop; rerun the command to resume.

The crash-handler override can make crashes appear as timeouts. The CPU-governor override only skips a performance check. For a short smoke run `AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 sh scripts/dev.sh fuzz` lets you proceed, but it can make crash detection unreliable.

> NB! Pipeline/CI does not install AFL++ or run the fuzzer.


### Code coverage

```sh
sh scripts/dev.sh coverage
```

This reruns the unit and CLI suites with GCC coverage instrumentation on the application sources and generates line and branch coverage. Each run starts with fresh counters. There is no percentage gate.

- **HTML:** Open `src/build/coverage/html/index.html`.
- **VS Code:** Run **Code Coverage**, then **Coverage Gutters: Watch** from the Command Palette. Generate the report in the same environment as the editor so the source paths match.
- **Other tools:** Read `src/build/coverage/lcov.info`.


### Formatting

```sh
sh scripts/dev.sh format       # rewrite C/C++ sources and headers
sh scripts/dev.sh format-check # report differences without editing
```

Both commands use `clang-format-19` and the root `.clang-format`. They cover project C/C++ sources and headers in `src/` and `tests/`, including unstaged new files, but skip generated files under `src/build/`.

> NB! Pipeline/CI runs only `format-check`, without modifying files.


## Command reference

These are equivalent ways to run the same workflows/commands.

| Workflow | VS Code task | Shell command | Make command |
| --- | --- | --- | --- |
| Build release | **Build (Release)** | `sh scripts/dev.sh build release` | `make -C src release` |
| Build debug | **Build (Debug)** | `sh scripts/dev.sh build debug` | `make -C src debug` |
| Rebuild release | **Rebuild (Release)** | `sh scripts/dev.sh rebuild release` | `make -C src rebuild-release` |
| Rebuild debug | **Rebuild (Debug)** | `sh scripts/dev.sh rebuild debug` | `make -C src rebuild-debug` |
| Package the Linux x86-64 release | **Package (Linux x86-64)** | `sh scripts/dev.sh package` | `make -C src package` |
| Build and run release | **Run (Release)** | `sh scripts/dev.sh run release 'one two'` | `make -C src run-release TEXT='one two'` |
| Build and run debug without GDB | **Run (Debug)** | `sh scripts/dev.sh run debug 'one two'` | `make -C src run-debug TEXT='one two'` |
| Remove build outputs | **Clean** | `sh scripts/dev.sh clean` | `make -C src clean` |
| Build both test suites without running them | **Build Tests (Unit + CLI)** | `sh scripts/dev.sh build-test` | `make -C src build-test` |
| Run unit and CLI tests normally | **Run Tests (Unit + CLI)** | `sh scripts/dev.sh test` | `make -C src test` |
| Run both suites with GCC sanitizers | **Analyze Runtime (ASan + UBSan)** | `sh scripts/dev.sh analyze sanitize` | `make -C src analyze-sanitize` |
| Run both suites under Memcheck | **Analyze Runtime (Valgrind Memcheck)** | `sh scripts/dev.sh analyze valgrind` | `make -C src analyze-valgrind` |
| Run all static analyzers | **Analyze Source (GCC, Cppcheck, clang-tidy)** | `sh scripts/dev.sh analyze static` | `make -C src analyze-static` |
| Run GCC `-fanalyzer` only | — | `sh scripts/dev.sh analyze gcc` | `make -C src analyze-gcc` |
| Run Cppcheck only | — | `sh scripts/dev.sh analyze cppcheck` | `make -C src analyze-cppcheck` |
| Run clang-tidy only | — | `sh scripts/dev.sh analyze clang-tidy` | `make -C src analyze-clang-tidy` |
| Format C/C++ sources | **Format (C/C++)** | `sh scripts/dev.sh format` | `make -C src format` |
| Check formatting | **Format Check (C/C++)** | `sh scripts/dev.sh format-check` | `make -C src format-check` |
| Generate coverage | **Code Coverage** | `sh scripts/dev.sh coverage` | `make -C src coverage` |
| Fuzz (manual, not in CI) | **Fuzz Word Count (AFL++)** | `sh scripts/dev.sh fuzz` | `make -C src fuzz` |
| Show available commands | — | `sh scripts/dev.sh help` | — |


## Development Tools Overview

| Tool type | Tools | Purpose |
| --- | --- | --- |
| Development environment | Debian, Docker or Podman, VS Code Dev Containers | Run the same Linux toolchain in either container profile. |
| Version control | Git | Track the checkout and identify project sources for formatting. |
| Build commands | GNU Make, POSIX `sh`, VS Code tasks | Expose the same workflows through Make, `scripts/dev.sh`, and VS Code. |
| Compiler and linker | GCC (`gcc`, `g++`) | Compile C17 and C++17 and link the application. |
| Compiler warnings | GCC `-Wall -Wextra -Wpedantic` | Report warnings when compiling C and C++. |
| Editor and debugger | VS Code C/C++, GDB | Use GCC for IntelliSense and GDB for debugging the application. |
| Editor conventions | `.editorconfig`, EditorConfig extension | Apply whitespace conventions in supported editors. |
| Source formatting | `clang-format-19` | Apply the checked-in C/C++ style with `format` and verify it without edits with `format-check`. |
| Static analysis | GCC `-fanalyzer`, Cppcheck | Run GCC's analyzer on the C implementation and Cppcheck on C and C++ application sources. |
| Static analysis | `clang-tidy-19` | Check the C and C++ application sources for bug-prone patterns without a compilation database. |
| Dynamic analysis | GCC AddressSanitizer and UndefinedBehaviorSanitizer | Instrument both test suites for memory errors and undefined behavior. ASan includes leak detection on supported Linux targets. |
| Dynamic analysis | Valgrind Memcheck | Check the regular debug binaries, including the spawned CLI, separately from the sanitizer build. |
| Tests and mocking | GoogleTest, GoogleMock, C++ TestMate | Test the C API directly and launch the CLI in a separate integration suite. GoogleMock is available but unused; the example has no dependency worth mocking. |
| Fuzzing | AFL++ | Run the word-count harness manually with the seed corpus. Not part of CI. |
| Coverage instrumentation | GCC `--coverage` | Record line and branch execution as the unit and CLI tests run. |
| Coverage reporting | `gcov`, LCOV, `genhtml`, Coverage Gutters | Read GCC coverage data, generate an LCOV tracefile and an HTML report, and display line coverage in VS Code. |


## Pipeline

The **GitHub Actions workflow** (`.github/workflows/ci.yml`) runs **Verify** on pushes and pull requests to `main`, version tag pushes, and manual runs. Only a matching version tag can publish a release, check the "publish a release"-section below.

```mermaid
flowchart LR
    trigger["Push or PR to main<br/>version tag push or manual run"] --> setup["Install tools<br/>Check out source"]
    setup --> checks["Check formatting<br/>Run static analysis"]
    checks --> tests["Build release and debug<br/>Run tests and runtime analysis"]
    tests --> coverage["Generate and upload coverage"]
    coverage -->|Version tag only| publish["Validate tag<br/>Package and publish"]
```

Run the verification steps locally:

```sh
make -C src -j2 format-check analyze-static
make -C src -j2 release debug test analyze-sanitize analyze-valgrind
sh scripts/dev.sh coverage
```

### Find results on GitHub

Open **Actions → CI**, select a run, then open **Jobs → Verify** and expand the relevant step for diagnostics. From a pull request, open **Checks** and select **Verify**. In the run summary, download the **coverage** artifact for `lcov.info` and the HTML report.

### Find results from the terminal

With the **GitHub CLI (`gh`)** (https://cli.github.com/) installed and signed in:

```sh
gh run list --workflow CI
run_id=1234567890                     # replace with the ID from the list
gh run view "$run_id" --log-failed
gh run download "$run_id" --name coverage --dir ./coverage-report
```


## Packaging and Release

`VERSION` is the single source for the software version and executable filenames. Edit it and rebuild; no clean build is needed.

We use **Semantic Versioning** (https://semver.org/):

```
MAJOR.MINOR.PATCH[-PRERELEASE][+BUILD_METADATA]
```

- Increment `MAJOR` for breaking changes
- `MINOR` for backward-compatible features
- `PATCH` for backward-compatible fixes
- `-PRERELEASE` (`-X.N`) is a prelease mark `X` (`dev`, `alpha`, `beta`, `rc` (release candidate)). `N` starting at `1`. Examples: `1.1.0-dev.1`, `1.1.0-alpha.1`, `1.1.0-beta.1`, `1.1.0-rc.2`. They sort before `1.1.0`, in that order.
- `+BUILD_METADATA` (`+gXXXXXXX`) is the first seven hexadecimal characters (`XXXXXXX`) of the Git commit ID with a `g` to indiate git commit. (`git rev-parse HEAD | cut -c1-7`). Examples: `1.1.0+gabc1234`, `1.1.0-rc.2+gabc1234`.

The release build already produces the versioned Linux executable.

```sh
version=$(cat VERSION)
./src/build/release/word-count-"$version" --version            # prints word-count 1.0.0 when VERSION is 1.0.0
./src/build/release/word-count-"$version" -- --version         # prints 1
```

Put `--` before the text to treat it literally, even when it is `--version`.

### Package locally

Run `sh scripts/dev.sh package` from the project root. The command builds the release binary and packages it with `LICENSE`.

The archive (`word-count-<version>-linux-x86_64.tar.gz`) and its `.sha256` file go to `src/build/package/`. Verify the checksum before extracting:

```sh
archive="word-count-$(cat VERSION)-linux-x86_64.tar.gz"
cd src/build/package &&
    sha256sum -c "$archive.sha256" &&
    tar -xzf "$archive"
```

### Install (manually) a release

Download the `.tar.gz` and matching `.sha256` from **GitHub Releases** (https://github.com/engemil/c-cplusplus-project-example/releases). In the download directory, verify, extract, and install (replace `1.0.0` with the downloaded version):

```sh
version=1.0.0
archive="word-count-$version-linux-x86_64.tar.gz"
sha256sum -c "$archive.sha256" &&
    tar -xzf "$archive" &&
    mkdir -p "$HOME/.local/bin" &&
    install -m 755 "word-count-$version" "$HOME/.local/bin/word-count" &&
    "$HOME/.local/bin/word-count" --version
```

Add `$HOME/.local/bin` to your `PATH` if you want to invoke `word-count` by name.


### Publish a release

To publish a release:

1. Set new version in `VERSION`, following the guidelines in **SECTION?**.
2. Commit the changes.
3. Tag the commit, and push it:
    ```sh
    version=$(cat VERSION)
    git tag -a "v$version" -m "Release $version" &&
        git push origin "v$version"
    ```

    **In VS Code (instead of the terminal):**

    1. Make sure the commit you want to release is the current commit on `main`.
    2. Open the Command Palette (`Ctrl+Shift+P`) and run **Git: Create Tag...**. Enter the tag name (e.g. `v1.0.0`), then an annotation (e.g. `Release 1.0.0`).
    3. Run **Git: Push (Follow Tags)**. This pushes the current branch and any missing annotated tags reachable from it. Use the terminal command above if you only want to push the release tag.

The tag must be `v` followed by the exact contents of `VERSION`:

- Stable: `VERSION=1.0.0` → `v1.0.0`.
- Prerelease: `VERSION=1.1.0-rc.2` → `v1.1.0-rc.2`.
    - Use `dev.N`, `alpha.N`, `beta.N`, or `rc.N`, with `N` starting at `1`.
    - GitHub labels these **Pre-release**; they don't replace the latest stable release.
- `+g…` build metadata is for local builds only. Don't include it in a release version or tag.

CI verifies the tagged commit, builds the (Linux x86-64) package, and attaches the `.tar.gz` and `.sha256` to the GitHub Release.

If verification fails or the tag doesn't match `VERSION`, nothing is published.


## License

MIT License, see `LICENSE` for details.
