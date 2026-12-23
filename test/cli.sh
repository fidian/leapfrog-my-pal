#!/bin/sh
# Checks how the programs treat bad arguments. No device is needed.
cd "$(dirname "$0")/.." || exit 1
dir=$(mktemp -d) || exit 1
trap 'rm -rf "$dir"' EXIT
failures=0

# Usage: refuses DESCRIPTION COMMAND...
# The command must exit with 1 (not crash) and write nothing to stdout.
refuses() {
    description=$1
    shift
    output=$("$@" 2>/dev/null)
    code=$?

    if [ "$code" -ne 1 ] || [ -n "$output" ]; then
        echo "FAIL: $description (exit code $code)"
        failures=1
    fi
}

echo "keep me" > "$dir/file"

for program in ./read_flash ./wipe_flash; do
    refuses "$program without arguments" "$program"
    refuses "$program on a missing file" "$program" "$dir/missing"
    refuses "$program on a regular file" "$program" "$dir/file"
    refuses "$program on a device that is not SCSI" "$program" /dev/null
done

if [ -e "$dir/missing" ]; then
    echo "FAIL: a file was created"
    failures=1
fi

if [ "$(cat "$dir/file")" != "keep me" ]; then
    echo "FAIL: a regular file was changed"
    failures=1
fi

[ "$failures" -eq 0 ] && echo "All command line tests pass"
exit "$failures"
