#!/bin/bash

set -euo pipefail

PROMPT=""
MAX_ITERATIONS=10
COMPLETION_PROMISE=""
STATE_DIR=".ralph"
STATE_FILE="$STATE_DIR/state.md"
LOG_FILE="$STATE_DIR/ralph.log"
ITERATION_OUTPUT="$STATE_DIR/iteration"
PID_FILE="$STATE_DIR/ralph.pid"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

usage() {
    echo "Usage: $0 PROMPT [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --max-iterations N       Maximum iterations (default: 10)"
    echo "  --completion-promise TEXT  Statement that must be TRUE to exit early"
    echo "  --reset                  Reset iteration counter and start fresh"
    echo "  --continue               Continue from last iteration"
    echo ""
    echo "Example:"
    echo "  $0 \"Build the project structure from PRD.md\" --max-iterations 15 --completion-promise \"Project scaffolded with tests passing\""
    exit 1
}

log() {
    local timestamp
    timestamp=$(date '+%Y-%m-%d %H:%M:%S')
    echo -e "[$timestamp] $1" | tee -a "$LOG_FILE"
}

check_claude_cli() {
    if ! command -v claude &> /dev/null; then
        echo -e "${RED}Error: 'claude' CLI not found. Install Claude Code first.${NC}"
        exit 1
    fi
}

RESET=false
CONTINUE=false

while [[ $# -gt 0 ]]; do
    case $1 in
        --max-iterations)
            MAX_ITERATIONS="$2"
            shift 2
            ;;
        --completion-promise)
            COMPLETION_PROMISE="$2"
            shift 2
            ;;
        --reset)
            RESET=true
            shift
            ;;
        --continue)
            CONTINUE=true
            shift
            ;;
        --help|-h)
            usage
            ;;
        *)
            if [[ -z "$PROMPT" ]]; then
                PROMPT="$1"
            else
                PROMPT="$PROMPT $1"
            fi
            shift
            ;;
    esac
done

if [[ -z "$PROMPT" && "$CONTINUE" == false ]]; then
    echo -e "${RED}Error: No prompt provided${NC}"
    usage
fi

check_claude_cli

mkdir -p "$STATE_DIR"
mkdir -p "$ITERATION_OUTPUT"

echo $$ > "$PID_FILE"

cleanup() {
    rm -f "$PID_FILE"
    log "Ralph loop terminated"
}
trap cleanup EXIT INT TERM

if [[ "$RESET" == true ]]; then
    rm -f "$STATE_FILE"
    rm -f "$STATE_DIR"/*.md
    log "${YELLOW}Reset: Cleared previous state${NC}"
fi

if [[ -f "$STATE_FILE" && "$CONTINUE" == true ]]; then
    CURRENT_ITERATION=$(grep "^iteration:" "$STATE_FILE" 2>/dev/null | awk '{print $2}' || echo "0")
    CURRENT_ITERATION=$((CURRENT_ITERATION + 1))
    SAVED_PROMPT=$(grep "^prompt:" "$STATE_FILE" 2>/dev/null | cut -d' ' -f2- || echo "")
    if [[ -n "$SAVED_PROMPT" ]]; then
        PROMPT="$SAVED_PROMPT"
    fi
elif [[ -f "$STATE_FILE" ]]; then
    CURRENT_ITERATION=$(grep "^iteration:" "$STATE_FILE" 2>/dev/null | awk '{print $2}' || echo "0")
    CURRENT_ITERATION=$((CURRENT_ITERATION + 1))
else
    CURRENT_ITERATION=1
fi

update_state() {
    local status="$1"
    cat > "$STATE_FILE" << EOF
---
iteration: $CURRENT_ITERATION
max_iterations: $MAX_ITERATIONS
prompt: $PROMPT
completion_promise: $COMPLETION_PROMISE
status: $status
last_updated: $(date -Iseconds)
---

# Ralph Wiggum Loop State

## Configuration
- **Iteration:** $CURRENT_ITERATION / $MAX_ITERATIONS
- **Status:** $status
- **Started:** $(date)

## Task
$PROMPT

## Completion Promise
${COMPLETION_PROMISE:-"(none - will run until max iterations)"}

## Progress Log
EOF
}

build_iteration_prompt() {
    local iter=$1
    cat << EOF
# Ralph Wiggum Autonomous Loop - Iteration $iter of $MAX_ITERATIONS

## Your Task
$PROMPT

## Context
- This is iteration $iter of $MAX_ITERATIONS
- Check existing files and git history for previous work
- Build upon what exists, don't start from scratch
- Use the TodoWrite tool to track your progress

## Completion Criteria
${COMPLETION_PROMISE:+"When this is TRUE, output exactly: \"COMPLETION_PROMISE_MET: $COMPLETION_PROMISE\""}
${COMPLETION_PROMISE:-"Complete the task to the best of your ability within this iteration."}

## Rules
1. Work incrementally - each iteration should make measurable progress
2. Commit meaningful changes with descriptive messages
3. If blocked, document the blocker clearly
4. Do NOT output the completion promise unless it is genuinely TRUE
5. Focus on quality over speed

Begin working on the task now.
EOF
}

check_completion() {
    local output_file="$1"
    if [[ -n "$COMPLETION_PROMISE" ]]; then
        if grep -q "COMPLETION_PROMISE_MET:" "$output_file" 2>/dev/null; then
            return 0
        fi
    fi
    return 1
}

echo ""
echo -e "${BLUE}╔════════════════════════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║           ${YELLOW}RALPH WIGGUM AUTONOMOUS LOOP${BLUE}                     ║${NC}"
echo -e "${BLUE}╠════════════════════════════════════════════════════════════╣${NC}"
echo -e "${BLUE}║${NC} Task: ${GREEN}${PROMPT:0:50}...${NC}"
echo -e "${BLUE}║${NC} Max Iterations: ${YELLOW}$MAX_ITERATIONS${NC}"
if [[ -n "$COMPLETION_PROMISE" ]]; then
echo -e "${BLUE}║${NC} Promise: ${GREEN}${COMPLETION_PROMISE:0:45}...${NC}"
fi
echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
echo ""

while [[ $CURRENT_ITERATION -le $MAX_ITERATIONS ]]; do
    echo ""
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo -e "${YELLOW}  ITERATION $CURRENT_ITERATION / $MAX_ITERATIONS${NC}"
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"

    update_state "running"
    log "Starting iteration $CURRENT_ITERATION"

    ITERATION_PROMPT=$(build_iteration_prompt $CURRENT_ITERATION)
    ITER_OUTPUT_FILE="$ITERATION_OUTPUT/iteration-$CURRENT_ITERATION.md"

    PROMPT_FILE=$(mktemp)
    echo "$ITERATION_PROMPT" > "$PROMPT_FILE"

    echo -e "${GREEN}Running Claude...${NC}"

    if [[ $CURRENT_ITERATION -eq 1 ]]; then
        if claude -p "$ITERATION_PROMPT" 2>&1 | tee "$ITER_OUTPUT_FILE"; then
            log "Iteration $CURRENT_ITERATION completed successfully"
        else
            log "${RED}Iteration $CURRENT_ITERATION failed${NC}"
        fi
    else
        if claude -p --continue "$ITERATION_PROMPT" 2>&1 | tee "$ITER_OUTPUT_FILE"; then
            log "Iteration $CURRENT_ITERATION completed successfully"
        else
            log "${RED}Iteration $CURRENT_ITERATION failed${NC}"
        fi
    fi

    rm -f "$PROMPT_FILE"

    if check_completion "$ITER_OUTPUT_FILE"; then
        echo ""
        echo -e "${GREEN}╔════════════════════════════════════════════════════════════╗${NC}"
        echo -e "${GREEN}║              COMPLETION PROMISE MET!                        ║${NC}"
        echo -e "${GREEN}╚════════════════════════════════════════════════════════════╝${NC}"
        update_state "completed"
        log "Completion promise met at iteration $CURRENT_ITERATION"
        exit 0
    fi

    echo "$CURRENT_ITERATION" >> "$STATE_DIR/history.log"

    CURRENT_ITERATION=$((CURRENT_ITERATION + 1))
    update_state "iteration_complete"

    if [[ $CURRENT_ITERATION -le $MAX_ITERATIONS ]]; then
        echo ""
        echo -e "${YELLOW}Preparing next iteration in 3 seconds...${NC}"
        sleep 3
    fi
done

echo ""
echo -e "${YELLOW}╔════════════════════════════════════════════════════════════╗${NC}"
echo -e "${YELLOW}║           MAX ITERATIONS REACHED ($MAX_ITERATIONS)                       ║${NC}"
echo -e "${YELLOW}╚════════════════════════════════════════════════════════════╝${NC}"
update_state "max_iterations_reached"
log "Max iterations ($MAX_ITERATIONS) reached"

echo ""
echo "Review outputs in: $ITERATION_OUTPUT/"
echo "State file: $STATE_FILE"
echo "Log file: $LOG_FILE"
