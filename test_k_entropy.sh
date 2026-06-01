#!/usr/bin/env bash

# ==============================================================================
#  _            _             _
# | |_ ___  ___| |_ ___ _ __ | |_ _ __ ___  _ __  _   _
# | __/ _ \/ __| __/ _ \ '_ \| __| '__/ _ \| '_ \| | | |
# | ||  __/\__ \ ||  __/ | | | |_| | | (_) | |_) | |_| |
#  \__\___||___/\__\___|_| |_|\__|_|  \___/| .__/ \__, |
#                                          |_|    |___/
#
# test_k_entropy.sh — Cryptographic Validation & Diagnostic Suite
# Author: 0xph4nt0m.sec (fury577-dev)
# ==============================================================================

set -o pipefail

# Visual terminal ANSI color codes
CYAN='\033[1;36m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
RED='\033[1;31m'
PURPLE='\033[1;35m'
RESET='\033[0m'

SUCCESS_COUNT=0
TOTAL_TESTS=0

announce_test() {
    printf "${CYAN}[*] Running Test %d: %s...${RESET}\n" "$((TOTAL_TESTS + 1))" "$1"
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
}

test_passed() {
    printf "${GREEN}[✓] Test %d Passed!${RESET}\n\n" "$TOTAL_TESTS"
    SUCCESS_COUNT=$((SUCCESS_COUNT + 1))
}

test_failed() {
    printf "${RED}[✗] Test %d Failed: %s${RESET}\n\n" "$TOTAL_TESTS" "$1"
}

print_header() {
    echo -e "${PURPLE}==================================================${RESET}"
    echo -e "${PURPLE}          k-entropy CRYPTOGRAPHIC SUITE           ${RESET}"
    echo -e "${PURPLE}==================================================${RESET}"
}

print_header

# ------------------------------------------------------------------------------
# Test 1: Compile Check
# ------------------------------------------------------------------------------
announce_test "Strict Compiler Suite Verification"
make clean &>/dev/null
make
if [[ $? -eq 0 && -f "./k-entropy" ]]; then
    test_passed
else
    test_failed "Compilation failed under strict flags (-Werror)."
    exit 1
fi

# ------------------------------------------------------------------------------
# Test 2: Help Panel Validation
# ------------------------------------------------------------------------------
announce_test "Help Option Output Check"
HELP_OUT=$(./k-entropy -h)
if [[ $? -eq 0 && "$HELP_OUT" == *"Usage:"* ]]; then
    test_passed
else
    test_failed "Help panel failed to display correctly."
fi

# ------------------------------------------------------------------------------
# Test 3: Kernel Diagnostics Query
# ------------------------------------------------------------------------------
announce_test "Kernel Entropy ioctl Diagnostics"
./k-entropy --diagnose
if [[ $? -eq 0 ]]; then
    test_passed
else
    test_failed "ioctl RNDGETENTCNT system call failed."
fi

# ------------------------------------------------------------------------------
# Test 4: Default Bytes Hex Harvest
# ------------------------------------------------------------------------------
announce_test "Default 32-Byte Hex Harvest Length"
HEX_OUT=$(./k-entropy)
# Hex string should be exactly 64 characters + newline = 65 characters/bytes (using wc -c)
CHAR_COUNT=$(echo -n "$HEX_OUT" | wc -c)
if [[ $? -eq 0 && $CHAR_COUNT -eq 64 && "$HEX_OUT" =~ ^[0-9a-f]+$ ]]; then
    echo -e "  • Harvested Hex: ${YELLOW}${HEX_OUT}${RESET}"
    test_passed
else
    test_failed "Default hex output incorrect length ($CHAR_COUNT instead of 64) or invalid hex characters."
fi

# ------------------------------------------------------------------------------
# Test 5: Variable Length Base64 Harvest
# ------------------------------------------------------------------------------
announce_test "Base64 formatting validation (60-byte scale)"
B64_OUT=$(./k-entropy --bytes 60 --format base64)
# 60 bytes base64 encoded should be exactly 80 characters long
CHAR_COUNT=$(echo -n "$B64_OUT" | wc -c)
if [[ $? -eq 0 && $CHAR_COUNT -eq 80 && "$B64_OUT" =~ ^[A-Za-z0-9+/=]+$ ]]; then
    echo -e "  • Harvested Base64: ${YELLOW}${B64_OUT}${RESET}"
    test_passed
else
    test_failed "Base64 scale harvest failed. Length: $CHAR_COUNT, Expected: 80."
fi

# ------------------------------------------------------------------------------
# Test 6: Binary Formatting Structural Validation
# ------------------------------------------------------------------------------
announce_test "Binary bit-stream structure validation"
BIN_OUT=$(./k-entropy -b 4 -f binary)
# 4 bytes binary should be 4 groups of 8 bits separated by spaces: "01010101 10101010 00001111 11110000"
if [[ $? -eq 0 && "$BIN_OUT" =~ ^[01]{8}\ [01]{8}\ [01]{8}\ [01]{8}$ ]]; then
    echo -e "  • Harvested Binary: ${YELLOW}${BIN_OUT}${RESET}"
    test_passed
else
    test_failed "Binary formatting alignment malformed: '$BIN_OUT'"
fi

# ------------------------------------------------------------------------------
# Test 7: Speed Benchmark (Latency check)
# ------------------------------------------------------------------------------
announce_test "High-speed latency benchmark (128-byte raw execution)"
START_TIME=$(date +%s%N)
./k-entropy -b 128 -f raw > /tmp/k_raw_test.bin
STATUS=$?
END_TIME=$(date +%s%N)
ELAPSED_NS=$((END_TIME - START_TIME))
ELAPSED_MS=$((ELAPSED_NS / 1000000))
ELAPSED_MS_FRAC=$(((ELAPSED_NS % 1000000) / 1000))
ELAPSED_TIME="${ELAPSED_MS}.${ELAPSED_MS_FRAC}"

RAW_SIZE=$(wc -c < /tmp/k_raw_test.bin 2>/dev/null)
rm -f /tmp/k_raw_test.bin

if [[ $STATUS -eq 0 && $RAW_SIZE -eq 128 ]]; then
    echo -e "  • Execution Duration: ${YELLOW}${ELAPSED_TIME} ms${RESET}"
    test_passed
else
    test_failed "Raw execution speed benchmark or byte capture failed (Size: $RAW_SIZE, Status: $STATUS)."
fi

# ------------------------------------------------------------------------------
# Test Summary
# ------------------------------------------------------------------------------
echo -e "${PURPLE}==================================================${RESET}"
if [[ $SUCCESS_COUNT -eq $TOTAL_TESTS ]]; then
    echo -e "${GREEN}    ✓ ALL ${SUCCESS_COUNT}/${TOTAL_TESTS} TESTS PASSED SUCCESSFULLY!    ${RESET}"
else
    echo -e "${RED}    ✗ VERIFICATION FAILURE: Only ${SUCCESS_COUNT}/${TOTAL_TESTS} tests passed!   ${RESET}"
fi
echo -e "${PURPLE}==================================================${RESET}"

[[ $SUCCESS_COUNT -eq $TOTAL_TESTS ]] && exit 0 || exit 1
