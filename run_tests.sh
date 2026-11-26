#!/bin/bash
PASS=0
FAIL=0

echo "=================================================="
echo "     UrduLang 15-Case Automated Test Suite"
echo "=================================================="

check_valid() {
    file=$1
    expected=$2
    ./build/urdulang "$file" output.json > /dev/null 2>&1
    status=$?
    actual=$(grep '"output":' output.json | sed -E 's/.*"output": "(.*)",/\1/')
    if [ $status -eq 0 ] && [ "$actual" == "$expected" ]; then
        echo "[PASS] $file -> Output: $actual"
        PASS=$((PASS+1))
    else
        echo "[FAIL] $file -> Expected: '$expected', Got: '$actual' (exit=$status)"
        FAIL=$((FAIL+1))
    fi
}

check_invalid() {
    file=$1
    ./build/urdulang "$file" output.json > /dev/null 2>&1
    status=$?
    if [ $status -ne 0 ]; then
        echo "[PASS] $file -> Correctly caught compilation error"
        PASS=$((PASS+1))
    else
        echo "[FAIL] $file -> Expected error, but succeeded!"
        FAIL=$((FAIL+1))
    fi
}

check_valid "tests/case01_arith.urdu" "26\n"
check_valid "tests/case02_float_promo.urdu" "12.5\n"
check_valid "tests/case03_ifelse.urdu" "20\n"
check_valid "tests/case04_dangling_else.urdu" "2\n"
check_valid "tests/case05_while_factorial.urdu" "120\n"
check_valid "tests/case06_logical.urdu" "1\n"
check_valid "tests/case07_nested_scopes.urdu" "50\n10\n"
check_valid "tests/case08_unary_modulo.urdu" "-5\n2\n"
check_valid "tests/case09_sum_even.urdu" "12\n"
check_valid "tests/case10_complex_expr.urdu" "15\n"

check_invalid "tests/case11_err_lexical.urdu"
check_invalid "tests/case12_err_syntax.urdu"
check_invalid "tests/case13_err_undeclared.urdu"
check_invalid "tests/case14_err_redecl.urdu"
check_invalid "tests/case15_err_type_mismatch.urdu"

echo "=================================================="
echo "Summary: $PASS Passed, $FAIL Failed (Total: 15)"
echo "=================================================="
