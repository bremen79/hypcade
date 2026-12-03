#!/usr/bin/env bash
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
# Prefer Google's Central mirror; retry throttling without masking build errors.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

log_dir=artifacts/ci-gradle-logs
mkdir -p -- "$log_dir"
delay=15
for attempt in 1 2 3 4; do
    log_file="$log_dir/attempt-$attempt.log"
    set +e
    ./gradlew --no-daemon --console=plain --stacktrace -PhypcadeCentralMirror=true "$@" 2>&1 | tee "$log_file"
    result=${PIPESTATUS[0]}
    set -e
    if (( result == 0 )); then
        exit 0
    fi
    if ! grep -Fq 'Received status code 429 from server' "$log_file"; then
        exit "$result"
    fi
    if (( attempt == 4 )); then
        exit "$result"
    fi
    echo "Maven HTTP 429: retrying Gradle in $delay seconds (attempt $((attempt + 1))/4)."
    sleep "$delay"
    delay=$((delay * 2))
done
