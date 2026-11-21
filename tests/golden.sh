#!/bin/bash
# 제공물. 골든 테스트 하네스.
#
# 사용법: tests/golden.sh <minic 실행 파일> <단원 디렉터리>...
#
# 각 단원 디렉터리의 구조:
#   valid/NAME.mc       올바른 프로그램. minic으로 컴파일해 실행한 종료 코드를
#                       정답과 비교한다. 정답은 NAME.exit 파일이 있으면 그 값,
#                       없으면 같은 파일을 clang으로 C로 컴파일해 실행한 종료 코드.
#                       NAME.exit의 내용이 runtime-error이면 런타임 오류로 끝나야 한다.
#                       v1의 런타임 오류는 brk 명령이 일으키는 SIGTRAP이므로
#                       종료 상태 133(128 + 5)을 기대한다.
#   tokens/NAME.mc      렉서만 검사하는 입력. 파서가 아직 받지 못하는 토큰도 넣을 수 있다.
#   tokens/NAME.tokens  minic --tokens NAME.mc의 기대 출력. 한 줄에 토큰 하나:
#                       "<줄>:<열> <토큰 종류 이름> "<원문>"". 공백과 탭이 이어진 곳은
#                       공백 하나로 바꾼 뒤 비교하므로 칸 맞춤은 달라도 된다.
#   invalid/NAME.mc     거부되어야 하는 프로그램.
#   invalid/NAME.expect 한 줄: "<단계> <줄>:<열>". 예: "parse 1:23"
#                       minic이 종료 코드 1로 끝나고, 표준 오류에
#                       ":<줄>:<열>: error[<단계>]"가 있어야 통과한다.
set -u
shopt -s nullglob

if [ $# -lt 2 ]; then
    echo "usage: $0 <minic> <unit-dir>..." >&2
    exit 2
fi
MINIC=$1
shift

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

report_fail() {
    echo "FAIL $1: $2"
    if [ -s "$tmp/err" ]; then
        sed 's/^/    | /' "$tmp/err"
    fi
    fail=$((fail + 1))
}

for dir in "$@"; do
    dir=${dir%/}
    for src in "$dir"/valid/*.mc; do
        if [ -f "${src%.mc}.exit" ]; then
            expected=$(tr -d '[:space:]' < "${src%.mc}.exit")
        else
            if ! cc -x c -w -include stdbool.h "$src" -o "$tmp/ref" 2> "$tmp/err"; then
                report_fail "$src" "clang could not compile the reference"
                continue
            fi
            "$tmp/ref"
            expected=$?
        fi
        : > "$tmp/err"
        "$MINIC" "$src" -o "$tmp/out.s" 2> "$tmp/err"
        status=$?
        if [ $status -ne 0 ]; then
            report_fail "$src" "minic exited with $status (expected 0)"
            continue
        fi
        if ! cc "$tmp/out.s" -o "$tmp/prog" 2> "$tmp/err"; then
            report_fail "$src" "assembler or linker rejected the output"
            continue
        fi
        # 신호로 끝난 프로세스에 대해 bash가 찍는 "Trace/BPT trap" 같은 줄을 숨긴다.
        { "$tmp/prog"; } 2> /dev/null
        actual=$?
        if [ "$expected" = "runtime-error" ]; then
            if [ "$actual" != 133 ]; then
                : > "$tmp/err"
                report_fail "$src" "exit code $actual, expected a runtime error (133, SIGTRAP from brk)"
                continue
            fi
            pass=$((pass + 1))
            continue
        fi
        if [ "$actual" != "$expected" ]; then
            : > "$tmp/err"
            report_fail "$src" "exit code $actual, expected $expected"
            continue
        fi
        pass=$((pass + 1))
    done

    for src in "$dir"/tokens/*.mc; do
        expect_file="${src%.mc}.tokens"
        if [ ! -f "$expect_file" ]; then
            : > "$tmp/err"
            report_fail "$src" "missing ${expect_file##*/}"
            continue
        fi
        : > "$tmp/err"
        "$MINIC" --tokens "$src" > "$tmp/tokens.raw" 2> "$tmp/err"
        status=$?
        if [ $status -ne 0 ]; then
            report_fail "$src" "minic --tokens exited with $status (expected 0)"
            continue
        fi
        sed -E 's/[[:space:]]+/ /g' "$tmp/tokens.raw" > "$tmp/tokens.actual"
        sed -E 's/[[:space:]]+/ /g' "$expect_file" > "$tmp/tokens.expected"
        # diff의 '<' 줄이 기대한 출력, '>' 줄이 실제 출력이다.
        if ! diff "$tmp/tokens.expected" "$tmp/tokens.actual" > "$tmp/err"; then
            report_fail "$src" "token dump differs ('<' expected, '>' actual)"
            continue
        fi
        pass=$((pass + 1))
    done

    for src in "$dir"/invalid/*.mc; do
        expect_file="${src%.mc}.expect"
        if [ ! -f "$expect_file" ]; then
            : > "$tmp/err"
            report_fail "$src" "missing ${expect_file##*/}"
            continue
        fi
        read -r stage pos < "$expect_file"
        : > "$tmp/err"
        "$MINIC" "$src" -o "$tmp/out.s" 2> "$tmp/err"
        status=$?
        if [ $status -ne 1 ]; then
            report_fail "$src" "minic exited with $status (expected 1; 128 or more means a crash)"
            continue
        fi
        if ! grep -qF ":$pos: error[$stage]" "$tmp/err"; then
            report_fail "$src" "expected a diagnostic at $pos from stage '$stage'"
            continue
        fi
        pass=$((pass + 1))
    done
done

echo "golden: $pass passed, $fail failed"
[ $fail -eq 0 ]
