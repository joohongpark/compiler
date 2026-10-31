# 참고서

이 폴더는 이론 참고서다. 처음부터 순서대로 읽는 문서가 아니다. 과정의 순서는 [units/](../units/README.md)가 정하고, 단원 문서의 할 일 목록이 "참고서 X의 N절을 읽는다"라고 가리킬 때 여기를 연다.

"상태" 열의 뜻은 다음과 같다.

- **기초**: 0단계에서 읽은 문서다. 지금 순서에서도 그대로 쓴다.
- **개편됨**: 지금 단원 순서에 맞게 다시 쓴 문서다. 맨 위에 어느 단원까지 아는 독자를 기준으로 썼는지 적혀 있다.
- **개편 전**: 예전 순서(렉서, 파서, 의미 분석을 단계별로 끝까지 배우는 순서)로 쓰인 문서다. 본문의 "N단계", "다음 강의"는 지금 단원 순서와 맞지 않는다. "다시 쓰는 단원"이 오면 그 시점의 학습자에 맞게 다시 쓴다.

| 문서 | 다루는 것 | 상태 | 다시 쓰는 단원 |
|---|---|---|---|
| [소스에서 실행 파일까지](source-to-executable.md) | 컴파일 단계별로 프로그램이 바뀌는 모양 | 기초 | - |
| [문법 기초](grammar-basics.md) | 문법 표기, 유도, 구문 트리, 모호성 | 기초 | - |
| [연산자 문법](operator-grammar.md) | 우선순위, 결합 방향, 좌재귀와 좌인수분해 | 기초 | - |
| [C 수명과 소유권](c-memory-lifetimes.md) | C 객체 수명, 소유권, 슬라이스와 아레나 | 기초 | - |
| [파서 구현](parser-implementation.md) | 재귀 하강과 Pratt, 오류 복구 | 개편 전 | 3 |
| [코드 생성 기초](codegen-basics.md) | AArch64 명령, 스택 슬롯, 어셈블러와 링커 | 개편 전 | 3 |
| [정규 언어](regular-languages.md) | 정규식, DFA, NFA, 톰프슨 구성, 부분집합 구성. 실행 모형 [code/automata.py](code/automata.py) | 개편됨 (1단원 기준) | - |
| [렉서 설계](lexer-design.md) | 렉서의 책임, 최장 일치와 우선순위, 마지막 수락 지점, peek/advance/match, Mini-C의 경계 결정 | 개편됨 (1단원 기준) | - |
| [타입 검사](type-checking.md) | 타입 검사, 반환 경로, 진단 설계 | 개편 전 | 5 |
| [트리 순회 해석기](tree-walk-interpreter.md) | 환경과 콜스택, 실행 의미 | 개편 전 | 5 |
| [이름과 스코프](names-and-scopes.md) | 이름 해석, 스코프 스택, 선행 참조 | 개편 전 | 6 |
| [IR과 CFG](ir-and-cfg.md) | 세 주소 코드, 기본 블록, 제어 흐름 그래프 | 개편 전 | 8 |
| [호출 규약](abi-and-functions.md) | AAPCS64, 스택 프레임, 함수 호출 | 개편 전 | 9 |
| [하향식 파싱](top-down-parsing.md) | nullable, FIRST/FOLLOW, LL(1) | 개편 전 | 12 |
| [상향식 파싱](bottom-up-parsing.md) | 이동-환원, LR(0) 항목, SLR | 개편 전 | 12 |
| [바이트코드 VM](bytecode-vm.md) | 바이트코드 설계와 스택 VM | 개편 전 | 15 |
| [데이터 흐름 분석](dataflow-analysis.md) | liveness와 고정점 계산 | 개편 전 | 16 |
| [최적화](optimization.md) | 상수 접기와 전파, 죽은 코드 제거, 보존 조건 | 개편 전 | 17 |
| [컴파일러 테스트](compiler-testing.md) | fuzzing, 성질 기반·메타모픽 테스트 | 개편 전 | 18 |

본문에서 다른 참고서는 「연산자 문법」처럼 낫표로 묶은 짧은 이름으로 가리킨다.
