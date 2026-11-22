#ifndef SYMBOL_DFA_H
#define SYMBOL_DFA_H

#include <stddef.h>

#include "lexer.h"
#include "slice.h"

/* 4단원 실습. 표 기반 DFA로 기호 토큰을 인식한다.
   컴파일러 본체(minic)에는 연결하지 않고, tests/test_symbol_dfa.c만 이 함수를 부른다.

   대상 토큰은 다섯 개다:  <  <=  =  ==  &&
   그 밖의 글자(>, !, | 포함)로 시작하는 입력은 대상 토큰이 없는 경우다.

   input의 맨 앞에서 시작하는 가장 긴 대상 토큰을 찾는다(최장 일치).
   찾으면 그 길이(1 또는 2)를 돌려주고 *kind에 토큰 종류를 적는다.
   맨 앞에서 시작하는 대상 토큰이 없으면 0을 돌려주고 *kind는 건드리지 않는다.
   input.length를 넘어서 읽지 않는다. */
size_t symbol_dfa_match(StringSlice input, TokenKind *kind);

#endif
