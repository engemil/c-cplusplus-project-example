#!/bin/sh
set -eu

# Resolve the checkout independently of the caller's working directory.
root=$(CDPATH= cd "$(dirname "$0")/.." && pwd)

usage() {
    cat <<'EOF'
Usage: sh scripts/dev.sh {build|rebuild} [release|debug]
       sh scripts/dev.sh run {release|debug} TEXT
       sh scripts/dev.sh analyze {static|gcc|cppcheck|clang-tidy|sanitize|valgrind}
       sh scripts/dev.sh {build-test|test|coverage|fuzz|format|format-check|package|clean|help}

Commands:
    build               Build word-count (release by default).
    rebuild             Force a rebuild of the selected mode (release by default).
    run                 Build and run word-count without a debugger.
    build-test          Build the unit and CLI test executables without running them.
    test                Run the unit and CLI tests.
    analyze static      Run GCC -fanalyzer, Cppcheck, and clang-tidy.
    analyze gcc         Run GCC -fanalyzer on the C implementation.
    analyze cppcheck    Check the C and C++ sources with Cppcheck.
    analyze clang-tidy  Check the C and C++ sources with clang-tidy.
    analyze sanitize    Run both test suites with GCC ASan and UBSan.
    analyze valgrind    Run both test suites under Valgrind Memcheck.
    coverage            Run instrumented tests and generate LCOV and HTML reports.
    fuzz                Run AFL++ locally against the word-count harness.
    format              Format project C and C++ sources.
    format-check        Check formatting without changing files.
    package             Package the Linux x86-64 release binary and write its SHA-256 checksum.
    clean               Remove build outputs.
    help                Show this help.
EOF
}

fail() {
    printf '%s\n' "$1" >&2
    usage >&2
    exit 2
}

case "${1-help}" in
    build|rebuild)
        [ "$#" -le 2 ] || fail 'Expected at most one build mode.'
        mode=${2-release}
        case "$mode" in
            release|debug) ;;
            *) fail "Unknown build mode: $mode. Expected release or debug." ;;
        esac
        case "$1" in
            build) target=$mode ;;
            rebuild) target=rebuild-$mode ;;
        esac
        ;;
    run)
        [ "$#" -eq 3 ] || fail 'Expected: run {release|debug} TEXT.'
        case "$2" in
            release|debug) ;;
            *) fail "Unknown build mode: $2. Expected release or debug." ;;
        esac
        TEXT="$3" exec make --no-print-directory -C "$root/src" "run-$2"
        ;;
    analyze)
        [ "$#" -eq 2 ] || fail 'Expected: analyze {static|gcc|cppcheck|clang-tidy|sanitize|valgrind}.'
        case "$2" in
            static|gcc|cppcheck|clang-tidy|sanitize|valgrind) target=analyze-$2 ;;
            *) fail "Unknown analysis mode: $2." ;;
        esac
        ;;
    build-test|test|coverage|fuzz|format|format-check|package|clean)
        [ "$#" -eq 1 ] || fail "Unexpected arguments for $1."
        target=$1
        ;;
    help|-h|--help)
        [ "$#" -le 1 ] || fail 'Unexpected arguments for help.'
        usage
        exit 0
        ;;
    *) fail "Unknown command: $1." ;;
esac

exec make -C "$root/src" "$target"
