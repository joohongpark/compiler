# 컴파일러 독학 커리큘럼

## 과정 수준

- 기준: 컴퓨터공학과 3--4학년 전공과목
- 기본 기간: 24주
- 권장 학습량: 주당 6--8시간
- 구현 언어: C11
- 선택 후속 과정: Rust 재구현
- 최종 난이도: 작은 언어 명세를 받고 프런트엔드를 독립적으로 설계할 수 있는 수준

기간은 마감이 아니라 예상치다. 각 단계의 평가 관문을 통과해야 다음 단계로 이동한다.

## 컴파일 파이프라인

```text
source
  -> tokens
  -> AST
  -> name resolution and type checking
  -> typed AST
  -> linear IR
  -> control-flow graph
  -> bytecode or machine-oriented IR
  -> executable code
```

바이트코드 VM은 실행 의미론을 검증하는 기준 구현으로 사용한다. 네이티브 백엔드는 호스트가 Apple Silicon이면 AArch64, Intel Mac이면 x86-64를 기본 대상으로 삼는다.

## 0단계: 진단과 도구 준비 — 1--2주

### 이론

- 컴파일러, 인터프리터, VM, assembler, linker의 역할
- C 객체 수명, 포인터, 배열, 구조체, 함수 포인터
- undefined behavior와 컴파일러 구현에서의 위험
- 단위 테스트, golden test, differential test

### 구현

- 엄격한 경고를 사용하는 C11 빌드
- 작은 테스트 러너
- 동적 배열, 문자열 슬라이스, arena allocator
- AddressSanitizer와 UndefinedBehaviorSanitizer 실행 명령

### 통과 증거

- 진단 평가 완료
- 소유권과 수명을 설명한 자료 구조 설계
- 의도적으로 만든 메모리 오류를 sanitizer가 검출하는 실험

## 1단계: 어휘 분석 — 3--4주

### 이론

- alphabet, string, language
- 정규식, NFA, DFA, subset construction
- DFA 최소화 개념
- maximal munch와 키워드 우선순위
- Unicode를 제외한 바이트 기반 소스 위치 추적

### 구현

- 정수, 식별자, 키워드, 연산자, 구분자 렉싱
- 주석과 공백 처리
- line/column 및 byte offset 보존
- 잘못된 문자와 종료되지 않은 리터럴 진단

### 평가 관문

- 간단한 정규식을 NFA와 DFA로 변환한다.
- 중첩 구조를 정규 언어로 처리할 수 없는 이유를 설명한다.
- 렉서가 adversarial test와 sanitizer를 통과한다.

## 2단계: 구문 분석 — 5--7주

### 이론

- CFG, 유도, parse tree, AST
- 문법의 모호성, 우선순위, 결합법칙
- nullable, FIRST, FOLLOW
- 좌재귀 제거와 left factoring
- LL(1), LR(0), SLR, shift/reduce conflict
- 재귀 하강과 Pratt parsing
- panic-mode 오류 복구

### 구현

- 문장과 선언은 재귀 하강으로 파싱
- 식은 Pratt parser로 파싱
- AST 출력기와 source span
- 최소 두 개의 구문 오류를 한 번의 실행에서 보고하는 복구

### 평가 관문

- 주어진 문법의 FIRST/FOLLOW 집합을 계산한다.
- 작은 LR(0) item 집합을 손으로 구성한다.
- 모호한 식 문법을 수정하고 결과를 설명한다.
- AST snapshot test와 잘못된 입력 corpus를 통과한다.

## 3단계: 의미 분석 — 8--10주

### 이론

- 선언과 정의, lexical scope, shadowing
- symbol table과 이름 해석
- 정적 타입 규칙과 타입 환경
- lvalue/rvalue, 암시적 변환의 위험
- 오류 진단의 primary span과 secondary span

### 구현

- 중첩 스코프와 심볼 테이블
- 중복 선언과 미정의 이름 검사
- 함수 시그니처와 호출 검사
- 연산자별 타입 검사
- 여러 의미 오류를 수집하는 진단기

### 평가 관문

- 이름 해석과 타입 검사가 별도 단계인 이유를 설명한다.
- shadowing, forward reference 정책을 설계하고 정당화한다.
- 올바른 프로그램과 잘못된 프로그램 corpus를 구분한다.

## 4단계: 실행 의미론과 해석기 — 11--12주

### 이론

- 환경과 저장소의 차이
- 식의 평가 순서
- activation record와 call stack
- recursion과 return 전파
- short-circuit evaluation

### 구현

- typed AST를 실행하는 트리 순회 해석기
- 함수 호출, 재귀, 지역 변수
- 런타임 오류와 stack trace

### 평가 관문

- 예제 프로그램의 환경과 스택 변화를 손으로 추적한다.
- 평가 순서와 short-circuit 반례를 설명한다.
- 이후 VM 및 네이티브 결과와 비교할 기준 테스트를 만든다.

## 5단계: IR과 바이트코드 VM — 13--15주

### 이론

- AST와 IR을 분리하는 이유
- three-address code와 temporary
- basic block, leader, CFG
- stack machine과 register machine의 차이
- SSA, phi node, dominance의 입문 개념

### 구현

- typed AST에서 선형 IR 생성
- basic block과 CFG 구성
- label, jump, conditional branch, call, return
- bytecode assembler와 stack VM
- 해석기와 VM의 differential test

### 평가 관문

- 짧은 프로그램을 직접 TAC와 CFG로 변환한다.
- stack effect가 균형을 이루는지 분석한다.
- 같은 입력에서 해석기와 VM 결과가 일치한다.

## 6단계: 네이티브 코드 생성 — 16--19주

### 이론

- instruction selection
- 레지스터, 플래그, 메모리 주소 지정
- 호스트 ABI와 calling convention
- stack alignment, caller/callee-saved register
- prologue, epilogue, relocation과 linker의 역할

### 구현

- 산술식과 비교식 코드 생성
- 지역 변수와 제어 흐름
- 함수 호출, 인자, 반환, 재귀
- 시스템 assembler/linker를 이용한 실행 파일 생성
- 선택: 배열과 포인터

### 평가 관문

- 재귀 함수의 스택 프레임을 그린다.
- 호출 전후 보존해야 하는 상태를 설명한다.
- VM과 네이티브 실행 결과가 무작위 입력에서도 일치한다.

## 7단계: 분석과 최적화 — 20--22주

### 이론

- lattice, transfer function, fixed point
- use/def, liveness
- reaching definitions 개요
- constant folding과 constant propagation
- dead code elimination
- register allocation: graph coloring과 linear scan

### 구현

- 지역 상수 접기
- CFG 기반 도달 불가능 블록 제거
- liveness 분석
- dead temporary 제거
- 선택: linear-scan register allocator

### 평가 관문

- 작은 CFG의 liveness를 고정점까지 계산한다.
- 각 최적화의 보존 조건과 위험한 반례를 제시한다.
- 최적화 전후의 observable behavior가 같음을 테스트한다.

## 8단계: 품질과 최종 전이 평가 — 23--24주

### 이론

- parser와 compiler의 fuzzing
- property-based testing과 metamorphic testing
- 잘못된 입력에 대한 견고성
- 컴파일러 correctness의 범위와 한계

### 구현

- 전체 회귀 테스트 모음
- lexer/parser fuzz target
- 오류 메시지 golden test
- 설계 문서와 알려진 제한 사항

### 최종 전이 과제

처음 보는 작은 언어 명세를 바탕으로 다음을 독립 수행한다.

1. 토큰과 문법을 정의한다.
2. 모호성과 오류 정책을 분석한다.
3. 렉서, 파서, AST를 구현한다.
4. 테스트 전략과 반례를 작성한다.
5. 설계 선택을 구두로 방어한다.

두 번째 과제로 태그, 속성, 텍스트, entity, 중첩을 지원하는 HTML 부분집합 파서를 구현한다. 완전한 HTML5 호환 파서는 이 과정의 범위를 벗어나며 별도 고급 프로젝트로 취급한다.

## 선택 심화 과정

핵심 과정을 통과한 뒤 다음 중에서 선택한다.

- parser generator: SLR 또는 LALR 테이블 생성
- SSA construction과 SSA 기반 최적화
- graph-coloring register allocator
- closure와 garbage collection을 갖춘 언어 확장
- WebAssembly 백엔드
- Rust로 프런트엔드부터 재구현하고 C 버전과 비교

## 참고 자료 사용법

- *Engineering a Compiler*: 주 이론서
- *Crafting Interpreters*: 해석기와 VM 구현 감각
- *Modern Compiler Implementation in C*: C 구현과 백엔드 참고
- *Compilers: Principles, Techniques, and Tools*: 형식 이론 참고서

어떤 교재도 코드를 그대로 옮기는 용도로 사용하지 않는다. 읽은 내용을 현재 `Mini-C` 설계로 다시 표현하고, 구현 선택을 설명할 수 있어야 한다.

### 강의 문서 작성 기준 자료

이 저장소의 강의 문서(`lessons/`)를 새로 쓰거나 개정할 때는 다음 공개 강의 자료에서 해당 주제의 설명 방식을 먼저 확인하고, 예제 전개 순서, 반례, 연습 문제 구성을 참조한다. 학습자가 다른 설명을 원할 때를 위해 각 강의 끝의 "더 읽을거리"에도 관련 자료를 연결한다.

- [Crafting Interpreters 온라인판](https://craftinginterpreters.com/contents.html): 구현 중심 전개와 문법-코드 대응
- [Stanford CS143 핸드아웃](https://web.stanford.edu/class/archive/cs/cs143/cs143.1128/handouts/): 주제별 이론 정리와 연습 문제
- [Cornell CS 4120 강의 노트](https://www.cs.cornell.edu/courses/cs4120/2023sp/notes/): 간결한 형식 이론과 반례

