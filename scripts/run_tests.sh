#!/usr/bin/env bash
# Chạy mọi chương trình test đã build. Chạy trong Git Bash:  bash scripts/run_tests.sh
cd "$(dirname "$0")/.."
status=0
for t in bin/test_*; do
    [ -f "$t" ] || continue
    echo "===== $t ====="
    "$t" || status=1
done
exit $status
