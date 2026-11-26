#!/bin/sh
set -eu

case "$#:${1-}" in
    1:format|1:format-check) ;;
    *) printf 'Usage: sh %s {format|format-check}\n' "$0" >&2; exit 2 ;;
esac

CDPATH= cd "$(dirname -- "$0")/.."
export LC_ALL=C

if ! command -v clang-format-19 >/dev/null 2>&1; then
    printf '%s\n' 'clang-format-19 is required; see README.md.' >&2
    exit 127
fi

files=$(mktemp)
trap 'rm -f -- "$files"' 0
trap 'exit 1' HUP INT TERM

# Use the working-tree contents of tracked and new files, with repository ignore rules only.
git ls-files -z --cached --others --deduplicate --exclude-per-directory=.gitignore \
    -- src tests ':(exclude)src/build' > "$files"

xargs -0 -r sh -c '
    mode=$1
    shift
    # Filter each batch before passing it to clang-format.
    for file do
        shift
        case "$file" in
            *.c|*.cc|*.cpp|*.cxx|*.h|*.hh|*.hpp|*.hxx) ;;
            *) continue ;;
        esac
        [ -f "$file" ] && [ ! -L "$file" ] || continue
        actual=$(realpath --relative-to=. -- "$file") || exit "$?"
        [ "$actual" = "$file" ] || continue
        set -- "$@" "$file"
    done
    [ "$#" -gt 0 ] || exit 0

    case "$mode" in
        format) set -- -i "$@" ;;
        format-check) set -- --dry-run --Werror "$@" ;;
    esac
    exec clang-format-19 --style=file:.clang-format --fail-on-incomplete-format "$@"
' sh "$1" < "$files"
