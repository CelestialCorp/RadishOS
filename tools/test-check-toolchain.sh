#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
FIXTURE_DIR="$(mktemp -d)"
trap 'rm -rf "$FIXTURE_DIR"' EXIT

write_tool() {
    local name="$1" version_line="$2"
    cat > "$FIXTURE_DIR/$name" <<EOF
#!/usr/bin/env bash
printf '%s\\n' '$version_line'
EOF
    chmod +x "$FIXTURE_DIR/$name"
}

run_case() {
    local name="$1" mode="$2" clang_version="$3" lld_version="$4" expected="$5"
    local log="$FIXTURE_DIR/$name.log" status=0
    write_tool clang-fixture "$clang_version"
    write_tool lld-fixture "$lld_version"
    write_tool readelf-fixture "GNU readelf fixture"

    if PATH="$FIXTURE_DIR:$PATH" RADISHOS_TOOLCHAIN_MODE="$mode" \
        CLANG=clang-fixture LLD=lld-fixture READELF=readelf-fixture \
        bash "$ROOT_DIR/tools/check-toolchain.sh" >"$log" 2>&1; then
        status=0
    else
        status=$?
    fi
    if [[ "$status" -ne "$expected" ]]; then
        cat "$log" >&2
        echo "Toolchain policy test failed: $name expected exit $expected, got $status" >&2
        exit 1
    fi
    if [[ "$expected" -ne 0 ]] && ! grep -Fq "unsupported toolchain version" "$log"; then
        cat "$log" >&2
        echo "Toolchain policy test failed: $name did not report rejection" >&2
        exit 1
    fi
    echo "Toolchain policy test: $name PASS"
}

run_case official-23 official "Debian clang version 23.1.8" "Debian LLD 23.1.8" 0
run_case development-19 dev "Debian clang version 19.1.7" "Debian LLD 19.1.7" 0
run_case official-rejects-19 official "Debian clang version 19.1.7" "Debian LLD 19.1.7" 1
run_case development-rejects-unsupported dev "Debian clang version 19.1.70" "Debian LLD 19.1.70" 1
run_case development-rejects-mismatch dev "Debian clang version 19.1.7" "Debian LLD 19.1.8" 1
