# Mini-C Compiler Study

이 저장소는 C11로 작은 C 계열 언어의 컴파일러를 직접 만들며 컴파일러 이론을 학습하기 위한 작업 공간이다.

과정의 목표는 단순히 예제 코드를 완성하는 데 있지 않다. 완료 시점에는 다음 능력을 독립적으로 보여야 한다.

- 정규 언어와 문맥 자유 문법을 이용해 렉서와 파서를 설계한다.
- 이름 해석, 스코프, 타입 검사와 진단을 구현한다.
- AST, 중간 표현, 제어 흐름 그래프의 역할과 변환 과정을 설명한다.
- 바이트코드 VM과 호스트 네이티브 백엔드를 구현한다.
- 기본 데이터 흐름 분석과 최적화를 구현하고 정당화한다.
- 처음 보는 작은 언어 또는 HTML 부분집합의 명세로부터 파서를 독립적으로 만든다.

## 학습 원칙

각 단원은 다음 순서로 진행한다.

1. 사전 질문으로 기존 이해를 확인한다.
2. 핵심 이론을 공부하고 손으로 문제를 푼다.
3. 설계안을 먼저 작성한 뒤 C로 구현한다.
4. 자동 테스트, sanitizer, 반례 테스트를 통과시킨다.
5. 코드 리뷰와 구두 설명 평가를 받는다.
6. 평가 관문을 통과한 뒤 다음 단원으로 이동한다.

도움을 받을 때는 방향 힌트, 반례, 의사코드, 부분 코드, 참고 구현 순으로 도움의 강도를 높인다. 이해도 평가 전에는 가능한 한 학습자가 핵심 코드를 직접 작성한다.

### 구현 단계의 분업

구현 단계의 학습 대상은 컴파일러 로직과 그 설계 결정이다. 기반 시설은 학습 대상이 아니므로 제공한다.

| 학습자가 직접 한다 | 제공된다 |
|---|---|
| 컴파일러 로직(자료 구조, 단계별 알고리즘) 구현 | 파일 뼈대와 빌드 규칙 |
| 과제가 고정하지 않은 자료 구조·인터페이스 설계 | 테스트 러너와 테스트 스위트 — 구현 전에 실패하는 상태로 |
| 리뷰에서 나온 지적의 수정 | 반례 실행과 sanitizer 결과 |
| 평가 질문에 자기 말로 답하기 | Make 등 도구의 짧은 설명 |
| 1단계부터: 자기 컴파일러를 깨뜨릴 것 같은 언어 입력 제안(golden 테스트 입력) | |

구현의 완료 정의는 "제공된 테스트가 전부 통과하고, `make sanitize`가 통과하고, 리뷰를 마친 상태"다. 제공되는 테스트가 강제하는 동작은 모두 과제의 계약 문장에 명시되어 있어야 한다. 계약 주석은 소유권·수명·실패 시 상태처럼 실제 계약이 있는 함수에만 쓴다.

## 설명과 출처 원칙

- 각 강의는 이전 대화나 수정 이력을 몰라도 문서만으로 읽히는 독립된 글이어야 한다.
- 피드백을 FAQ나 해명 문단으로 뒤에 누적하지 않는다. 관련 개념이 처음 나오는 위치를 다시 쓰고, 중복된 설명은 제거한다.
- 하나의 개념은 정의, 예, 단계상 책임을 한곳에서 설명한다. 뒤에서는 필요한 만큼만 참조한다.
- 생소한 용어는 표준 한국어 이름과 직관, 정확한 정의를 먼저 제시한다. 영어 원어는 처음에 한 번만 병기하고 이후 설명은 한국어로 통일한다.
- 저명한 이론의 개념, 실제 compiler의 관례, Mini-C 프로젝트의 설계 결정을 서로 구분한다.
- `IDENT`, `KW_INT` 같은 내부 이름이 표준인지 예시인지 명시한다.
- 출처는 실제 compiler나 언어 명세에 관한 주장을 뒷받침할 때 해당 문장에 1차 자료 링크로 붙인다. 별도의 긴 출처 목록은 만들지 않는다.
- 문헌마다 `token`처럼 용례가 달라질 수 있는 단어는 이 과정에서 사용할 의미를 별도 계약으로 정의한다.

## 문서

- [CURRICULUM.md](CURRICULUM.md): 24주 기본 과정과 필수 산출물
- [LANGUAGE.md](LANGUAGE.md): 구현할 Mini-C v1의 규범적 명세
- [PROGRESS.md](PROGRESS.md): 평가 결과와 보충 학습 기록
- [lessons/00-foundations.md](lessons/00-foundations.md): 기초 보강 모듈 안내
- [lessons/00a-source-to-executable.md](lessons/00a-source-to-executable.md): 소스부터 실행 파일까지 단계별 추적
- [lessons/00b1-grammar-basics.md](lessons/00b1-grammar-basics.md): 문법 표기, 유도, 구문 트리, 모호성
- [lessons/00b2-operator-grammar.md](lessons/00b2-operator-grammar.md): 우선순위, 결합 방향, 좌재귀와 좌인수분해
- [lessons/00c-c-memory-lifetimes.md](lessons/00c-c-memory-lifetimes.md): C 객체 수명, 소유권, 슬라이스와 아레나
- [lessons/01a-regular-languages.md](lessons/01a-regular-languages.md): 정규 언어, 정규식, NFA/DFA와 부분집합 구성
- [lessons/01b-lexer-design.md](lessons/01b-lexer-design.md): 최장 일치, 오류 정책, 수제 렉서 설계
- [lessons/02a-parsing-theory.md](lessons/02a-parsing-theory.md): nullable, FIRST/FOLLOW, LL(1)
- [lessons/02b-bottom-up-parsing.md](lessons/02b-bottom-up-parsing.md): 이동-환원, LR(0) 항목과 SLR
- [lessons/02c-parser-implementation.md](lessons/02c-parser-implementation.md): 재귀 하강과 Pratt, 오류 복구
- [lessons/03a-names-and-scopes.md](lessons/03a-names-and-scopes.md): 이름 해석, 스코프 스택, 선행 참조
- [lessons/03b-type-checking.md](lessons/03b-type-checking.md): 타입 검사, 반환 경로, 진단 설계
- [lessons/04-tree-walk-interpreter.md](lessons/04-tree-walk-interpreter.md): 환경과 콜스택, 트리 순회 해석기
- [lessons/05a-ir-and-cfg.md](lessons/05a-ir-and-cfg.md): 세 주소 코드, 기본 블록, CFG
- [lessons/05b-bytecode-vm.md](lessons/05b-bytecode-vm.md): 바이트코드 설계와 스택 VM
- [lessons/06a-codegen-basics.md](lessons/06a-codegen-basics.md): AArch64 코드 생성 기초
- [lessons/06b-abi-and-functions.md](lessons/06b-abi-and-functions.md): AAPCS64, 스택 프레임, 함수 호출
- [lessons/07a-dataflow-analysis.md](lessons/07a-dataflow-analysis.md): liveness와 고정점 계산
- [lessons/07b-optimization.md](lessons/07b-optimization.md): 상수 접기·전파, 죽은 코드 제거
- [lessons/08-testing-and-quality.md](lessons/08-testing-and-quality.md): fuzzing, 성질·메타모픽 테스트
- [assignments/00-diagnostic.md](assignments/00-diagnostic.md): 첫 무채점 진단
- [assignments/00-diagnostic-feedback.md](assignments/00-diagnostic-feedback.md): 문항별 진단 결과
- [assignments/00b-foundation-recheck.md](assignments/00b-foundation-recheck.md): 기초 보강 재확인
- [assignments/01-c-foundations.md](assignments/01-c-foundations.md): C 기초 복구 실습
- [assignments/02-spec-review.md](assignments/02-spec-review.md): 문법·의미 규칙 검토 과제
- [assignments/03-lexical-theory.md](assignments/03-lexical-theory.md): 렉서 이론·설계 평가
- [docs/decisions/0001-toolchain-and-native-target.md](docs/decisions/0001-toolchain-and-native-target.md): 도구 체인과 AArch64 백엔드 결정

## 구현 대상

첫 프로젝트는 `Mini-C`다. C 전체 호환을 목표로 하지 않는다.

핵심 범위는 정수와 불리언, 변수, 식, 블록, 조건문, 반복문, 함수, 재귀, 정적 타입 검사다. 포인터와 배열은 네이티브 백엔드가 안정된 뒤 추가한다. 전처리기, 부동소수점, 가변 인자, 복잡한 암시적 형 변환은 첫 버전에서 제외한다.
