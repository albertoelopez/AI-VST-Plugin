#!/bin/bash

STATE_DIR=".ralph"
STATE_FILE="$STATE_DIR/state.md"
PID_FILE="$STATE_DIR/ralph.pid"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

if [[ -f "$PID_FILE" ]]; then
    PID=$(cat "$PID_FILE")
    if kill -0 "$PID" 2>/dev/null; then
        echo -e "${YELLOW}Stopping Ralph loop (PID: $PID)...${NC}"
        kill "$PID"
        rm -f "$PID_FILE"
        echo -e "${GREEN}Ralph loop stopped.${NC}"
    else
        echo -e "${YELLOW}No active Ralph loop found (stale PID file).${NC}"
        rm -f "$PID_FILE"
    fi
else
    echo -e "${YELLOW}No Ralph loop PID file found.${NC}"
    echo "Checking for running processes..."

    PIDS=$(pgrep -f "ralph-loop.sh" 2>/dev/null || true)
    if [[ -n "$PIDS" ]]; then
        echo -e "${YELLOW}Found ralph-loop processes: $PIDS${NC}"
        echo "Kill them? (y/n)"
        read -r response
        if [[ "$response" == "y" ]]; then
            echo "$PIDS" | xargs kill 2>/dev/null || true
            echo -e "${GREEN}Processes killed.${NC}"
        fi
    else
        echo -e "${GREEN}No Ralph loops running.${NC}"
    fi
fi

if [[ -f "$STATE_FILE" ]]; then
    echo ""
    echo "Last state:"
    head -20 "$STATE_FILE"
fi
