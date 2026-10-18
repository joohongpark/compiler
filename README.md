# Mini-C Compiler Study

이 저장소는 C11로 작은 C 계열 언어의 컴파일러를 직접 만들며 컴파일러 이론을 학습하기 위한 작업 공간이다.

과정의 목표는 단순히 예제 코드를 완성하는 데 있지 않다. 완료 시점에는 다음 능력을 독립적으로 보여야 한다.

- 정규 언어와 문맥 자유 문법을 이용해 렉서와 파서를 설계한다.
- 이름 해석, 스코프, 타입 검사와 진단을 구현한다.
- AST, 중간 표현, 제어 흐름 그래프의 역할과 변환 과정을 설명한다.
- 바이트코드 VM과 호스트 네이티브 백엔드를 구현한다.
- 기본 데이터 흐름 분석과 최적화를 구현하고 정당화한다.
- 처음 보는 작은 언어 또는 HTML 부분집합의 명세로부터 파서를 독립적으로 만든다.

## 교육 방법론

이 과정의 이론 내용은 정규 컴파일러 과목과 같다. 바뀌는 것은 배우는 순서와 형식이다. 이론을 먼저 모두 배우고 구현하는 순서 대신, 작은 컴파일러를 처음부터 끝까지 동작시키고 단원마다 기능 하나를 더하며, 그 기능이 요구하는 이론을 그 시점에 배운다. 아래 원칙은 이론에 근거한 코드를 짜는 능력 일반에 관한 교육 연구에서 가져왔고, 컴파일러에 한정되지 않는다.

### 원칙

1. **작은 전체 과제에서 시작한다.** 각 단원은 소스에서 실행 파일까지 전체 경로를 거치는 과제이며, 과제의 범위만 점점 넓어진다. 부분 기술만 따로 연습하는 것은 전체 과제에 필요할 때로 한정한다. 근거는 [4C/ID 모형](https://openlearning.mit.edu/mit-faculty/research-based-learning-findings/four-component-instructional-design-4cid)의 전체 과제 학습이며, 컴파일러에서는 [Ghuloum의 점진적 구성법](https://www.schemeworkshop.org/2006/11-ghuloum.pdf)이 같은 구조다.
2. **문제가 먼저, 이론은 그 문제의 답으로 온다.** 단원은 지금 컴파일러가 처리하지 못하는 구체적인 프로그램 하나로 시작한다. 근거는 [Merrill의 교수 제1원리](https://en.wikipedia.org/wiki/First_Principles_of_Instruction)의 문제 중심 원칙이다.
3. **처음 보는 도구는 풀이 예제를 먼저 따라가고, 익숙한 도구는 먼저 시도한다.** 초심자에게는 풀이 예제가 문제 풀이보다 효과적이고, 실력이 오르면 같은 예제가 방해가 된다([전문성 역전 효과](https://en.wikipedia.org/wiki/Expertise_reversal_effect)). 먼저 시도하고 실패한 뒤 설명을 듣는 방식은 사전 지식이 있을 때만 효과가 있다([생산적 실패](https://edutopia.org/article/if-youre-not-failing-youre-not-learning)). 먼저 시도하는 시간은 20~30분을 상한으로 하고, 넘으면 다음 도움을 요청한다.
4. **실행하기 전에 결과를 예측한다.** 테스트를 돌리기 전에 결과를 적고, 실행해 비교하고, 기존 코드를 고친 뒤 새 코드를 짠다. 근거는 [PRIMM](https://static.raspberrypi.org/files/curriculum/quickreads/11-Pedagogy_Summary_PRIMM_V4_2023.pdf)이다. Mini-C는 거의 유효한 C이므로 clang의 결과가 기본 정답이 된다. 정의가 C와 다른 경우(LANGUAGE.md 7절)는 테스트에 기대값을 직접 적는다.
5. **구현은 매번 같은 설계 절차를 따른다.** 데이터 모양 정의, 계약, 예시 입력과 기대 출력, 함수 틀, 구현, 테스트 순서다. 근거는 [How to Design Programs의 설계 절차](https://en.wikipedia.org/wiki/How_to_Design_Programs)다.
6. **단계마다 데이터의 모양을 명시적으로 그린다.** 토큰 열, 트리, 기호 표, 스택 프레임처럼 각 단계가 무엇을 받아 무엇을 내놓는지를 그림으로 고정한다. 근거는 실행 모델을 명시적으로 가르치라는 [notional machine](https://arxiv.org/html/2412.01545v1) 연구다.
7. **만든 것을 표준 이론의 언어로 다시 쓴다.** 구현이 동작한 뒤 방금 짠 것을 문법, 오토마타, 타입 규칙, 데이터 흐름 방정식으로 다시 쓰고 손으로 문제를 푼다. 이 단계가 이론이 남는 지점이다. 구현 중에 자연스럽게 만나지 않는 이론(DFA 최소화, LR 파싱 등)은 우회 단원으로 명시해 배운다.
8. **다시 읽지 말고 떠올린다.** 단원 시작마다 지난 단원의 질문을 보지 않고 답한다. 근거는 [인출 연습](https://cft.vanderbilt.edu/?p=22452)이다.
9. **도움은 시범에서 시작해 점차 철수한다.** 새 도구를 처음 쓰는 단원에서는 강사가 생각 과정을 말하며 함께 짜고, 이후 단원에서는 목표 입력과 테스트만 준다. 근거는 [인지적 도제](https://www.aft.org/node/18441)의 시범, 코칭, 비계, 철수다.

도움을 요청할 때의 강도는 방향 힌트, 반례, 의사코드, 부분 코드, 참고 구현 순으로 높인다.

### 한 단원의 형식

1. **떠올리기**: 지난 단원 질문 2~3개에 보지 않고 답한다.
2. **목표 입력**: 지금 컴파일러가 처리하지 못하는 프로그램 하나와 기대 결과.
3. **시범 또는 시도**: 새 도구면 풀이 예제를 따라가고, 아는 도구면 먼저 시도한다.
4. **예측과 실행**: 결과를 먼저 적고, 테스트를 돌려 clang 또는 기대값과 비교한다.
5. **개념**: 관찰한 차이를 설명하는 개념을 배운다. 해당 강의 문서(`lessons/`)의 절을 참고서로 펼친다.
6. **구현**: 설계 절차를 따라 짜고, 제공된 실패 테스트를 통과시킨다.
7. **형식화**: 방금 만든 것을 이론의 언어로 다시 쓰고 손 문제를 푼다.
8. **돌아보기**: 이번 단원의 설계 결정 하나와 그 이유를 노트(`note/`)에 2~3문장으로 남긴다. "이 검사를 어느 단계에 두었고 왜 거기인가"처럼 단계 구분에 관한 결정을 우선한다.

단원의 완료 정의는 제공 테스트 통과, `make sanitize` 통과, 확인 질문 답변, 돌아보기 노트다.

### 리뷰

리뷰는 정확성 버그와 메모리 안전성을 지적한다. 지적마다 재현하는 반례 하나를 붙이고, 한 번에 모아서 보낸다. 주석 문장과 문체는 학습자가 요청할 때만 본다.

### 구현 단계의 분업

구현 단계의 학습 대상은 컴파일러 로직과 그 설계 결정이다. 기반 시설은 학습 대상이 아니므로 제공한다.

| 학습자가 직접 한다 | 제공된다 |
|---|---|
| 컴파일러 로직(자료 구조, 단계별 알고리즘) 구현 | 파일 뼈대와 빌드 규칙 |
| 과제가 고정하지 않은 자료 구조·인터페이스 설계 | 테스트 러너와 테스트 스위트 — 구현 전에 실패하는 상태로 |
| 리뷰에서 나온 지적의 수정 | 반례 실행과 sanitizer 결과 |
| 평가 질문에 자기 말로 답하기 | Make 등 도구의 짧은 설명 |
| 1단원부터: 자기 컴파일러를 깨뜨릴 것 같은 언어 입력 제안(golden 테스트 입력) | 단원 문서: 목표 입력, 풀이 예제, 확인 질문 |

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

- [CURRICULUM.md](CURRICULUM.md): 단원 순서, 단원별 이론과 강의 대응, 평가 시점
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
- [assignments/02-spec-review.md](assignments/02-spec-review.md): 문법·의미 규칙 검토 과제. 문항별로 1부 단원에 배치
- [assignments/03-lexical-theory.md](assignments/03-lexical-theory.md): 렉서 이론·설계 평가. 4단원 형식화
- [units/01-return-2.md](units/01-return-2.md): 1단원. `return 2;`를 실행 파일로
- [docs/decisions/0001-toolchain-and-native-target.md](docs/decisions/0001-toolchain-and-native-target.md): 도구 체인과 AArch64 백엔드 결정

## 구현 대상

첫 프로젝트는 `Mini-C`다. C 전체 호환을 목표로 하지 않는다.

핵심 범위는 정수와 불리언, 변수, 식, 블록, 조건문, 반복문, 함수, 재귀, 정적 타입 검사다. 포인터와 배열은 네이티브 백엔드가 안정된 뒤 추가한다. 전처리기, 부동소수점, 가변 인자, 복잡한 암시적 형 변환은 첫 버전에서 제외한다.
