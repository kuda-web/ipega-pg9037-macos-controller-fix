#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
FILE_LIST=$(mktemp "${TMPDIR:-/tmp}/pg9037-sanitize.XXXXXX")
FAILURES=$(mktemp "${TMPDIR:-/tmp}/pg9037-failures.XXXXXX")
trap 'rm -f "$FILE_LIST" "$FAILURES"' EXIT HUP INT TERM

command -v rg >/dev/null 2>&1 || {
    printf 'Error: rg (ripgrep) is required.\n' >&2
    exit 2
}
command -v file >/dev/null 2>&1 || {
    printf 'Error: file is required.\n' >&2
    exit 2
}

find "$PROJECT_DIR" -type f \
    ! -path "$PROJECT_DIR/.git/*" \
    ! -path "$PROJECT_DIR/.work/*" \
    ! -path "$PROJECT_DIR/build/*" \
    ! -path "$PROJECT_DIR/build-*/*" \
    ! -path "$PROJECT_DIR/tmp/*" \
    ! -path "$PROJECT_DIR/output/*" \
    ! -path "*/__pycache__/*" \
    -print | LC_ALL=C sort > "$FILE_LIST"

record_failure() {
    printf '%s\n' "$1" >> "$FAILURES"
}

while IFS= read -r candidate; do
    relative=${candidate#"$PROJECT_DIR"/}
    extension=$(printf '%s' "${candidate##*.}" | tr '[:upper:]' '[:lower:]')
    case "$extension" in
        jar|dylib|so|dll|o|a|class|log|crash)
            record_failure "forbidden artifact: $relative"
            ;;
    esac

    mime=$(file -b --mime-type "$candidate")
    case "$mime" in
        text/*|application/json|application/xml|application/x-empty)
            ;;
        *)
            record_failure "non-text file: $relative ($mime)"
            ;;
    esac
done < "$FILE_LIST"

MAC_USER=$(id -un)
HOME_PREFIX="/""Users/"
P1="gh""p_"
P2="github""_pat_"
P3="s""k-[A-Za-z0-9_-]{20,}"
P4="API_""KEY"
P5="SEC""RET"
P6="TOK""EN"
P7="PASS""WORD"
P8="PRIVATE"" KEY"
P9="BEGIN"" OPENSSH"
P10="bear""er[[:space:]]+[A-Za-z0-9._~+/-]{12,}"

PATTERN="${HOME_PREFIX}|${P1}|${P2}|${P3}|${P4}|${P5}|${P6}|${P7}|${P8}|${P9}|${P10}"
EMAIL_PATTERN='[[:alnum:]._%+-]+@[[:alnum:].-]+\.[[:alpha:]]{2,}'
MAC_PATTERN='(^|[^[:xdigit:]])([[:xdigit:]]{2}:){5}[[:xdigit:]]{2}([^[:xdigit:]]|$)'
UUID_PATTERN='(^|[^[:xdigit:]])[[:xdigit:]]{8}-[[:xdigit:]]{4}-[1-5][[:xdigit:]]{3}-[89abAB][[:xdigit:]]{3}-[[:xdigit:]]{12}([^[:xdigit:]]|$)'

while IFS= read -r candidate; do
    relative=${candidate#"$PROJECT_DIR"/}
    if rg -n -i -e "$PATTERN" -e "$EMAIL_PATTERN" -e "$MAC_PATTERN" -e "$UUID_PATTERN" "$candidate" >/dev/null; then
        record_failure "sensitive pattern: $relative"
    fi
    if [ -n "$MAC_USER" ] && rg -n -F -i "$MAC_USER" "$candidate" >/dev/null; then
        record_failure "local account name: $relative"
    fi
done < "$FILE_LIST"

EM_DASH=$(printf '\342\200\224')
while IFS= read -r candidate; do
    relative=${candidate#"$PROJECT_DIR"/}
    if rg -n -F "$EM_DASH" "$candidate" >/dev/null; then
        record_failure "em dash: $relative"
    fi
done < "$FILE_LIST"

if [ -s "$FAILURES" ]; then
    printf 'Sanitization failed:\n' >&2
    LC_ALL=C sort -u "$FAILURES" >&2
    exit 1
fi

count=$(wc -l < "$FILE_LIST" | tr -d ' ')
printf 'Sanitization passed for %s public files.\n' "$count"
