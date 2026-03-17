#!/bin/bash
# =============================================================================
# run_demo.sh — Build and run the ComPduRCanIf_CommunicationStackDemo
# Usage: ./scripts/run_demo.sh [scenario]
#   scenario: 1-5 (optional, default: run all)
# =============================================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "============================================================"
echo "  ComPduRCanIf_CommunicationStackDemo — Build & Run"
echo "============================================================"

cd "$PROJECT_DIR"

echo "[1/2] Building..."
make all
echo "[2/2] Running demo..."
echo ""

if [ -n "$1" ]; then
    ./ComPduRCanIf_Demo "$1"
else
    ./ComPduRCanIf_Demo
fi
