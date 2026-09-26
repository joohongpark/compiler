# 진행 상태 인계 메모 (2026-09-26)

다른 세션에서 이어받기 위한 임시 파일이다. 인계가 끝나면 삭제해도 된다. 영구 기록은 `PROGRESS.md`와 Claude 메모리(`~/.claude/projects/-home-puju-compiler/memory/`)에 있다.

## 1. 현재 위치

- 단계: 0단계(진단과 도구 준비). 기초 강의 4편 이해 점검과 기초 보강 재확인 **통과**(2026-09-20).
- 진행 중: `assignments/01-c-foundations.md` **과제 A(StringSlice)**. 첫 구현을 리뷰했고, 학습자가 버그를 고치는 중.
- 최신 커밋: `30e36ba` (README 분업 명문화, 과제 A 계약 확정, slice 테스트 스위트 제공).
- 미커밋: `src/slice.h`, `src/slice.c` — **학습자 작업물**. 학습자가 고쳐서 직접 커밋한다. Claude가 건드리지 않는다.

## 2. 학습자가 지금 해야 할 일 (파일 단위)

| 파일 | 할 일 |
|---|---|
| `src/slice.h` (수정) | include guard 추가, `<stddef.h>` `<stdint.h>` `<stdbool.h>`를 구조체 정의 앞에, `#define INT64_MAX` 삭제(표준 매크로 재정의). 주석은 `slice_from_cstr`(유효 기간)과 `slice_sub`/`slice_parse_i64`(실패 시 out 불변)만 문장으로 |
| `src/slice.c` (수정) | 버그 4개 수정(아래 3절) |

새로 만들 파일 없음. `tests/test_slice.c`, `tests/test_runner.h`, `Makefile`, `docs/build.md`는 제공물이라 건드리지 않는다.

완료 기준:
```
make check      # tests/test_slice.c 24개 전부 통과
make sanitize   # 같은 테스트가 ASan/UBSan 아래에서도 통과
git add src/ && git commit && git push
```
그다음 과제 문서 끝의 **평가 질문 5개**에 답을 보내면 과제 A 리뷰 종료.

## 3. 리뷰에서 발견된 버그 (첫 제출 기준, 재검증용)

1. `slice.h`가 자립하지 않음 — `int64_t` 미선언으로 엄격 플래그에서 컴파일 실패. `INT64_MAX` 재정의 충돌.
2. `slice_eq`: 길이를 비교하지 않음. `eq("foo","fo")`가 true.
3. `slice_starts_with`: 조건 방향 반대(`s.length > prefix.length`면 false). 빈 prefix에서 false, prefix가 더 길면 s 범위 밖 읽기.
4. `slice_sub`: `start + length`의 size_t wrap 미검사. `sub(s, 2, SIZE_MAX-1)`가 true.
5. `slice_parse_i64`: 오른→왼 누적으로 `i * digit` 및 `digit *= 10`이 signed overflow(UB). `val + i*digit < 0` 사후 판정은 UB 관찰에 의존. UBSan이 `slice.c:62`에서 검출. 방향: 왼→오 누적 + 곱하기 전 판정. **판정 부등식은 과제 03 Q14의 문제이므로 답을 주지 않는다.**

현재 제공 스위트 실행 결과: 6개 실패(eq 2, starts_with 2, sub 2). parse는 UBSan 없이는 우연히 통과하므로 `make sanitize`가 잡는다.

## 4. 합의된 학습 파이프라인 (README "구현 단계의 분업"에 명문화)

- **학습자**: 컴파일러 로직·자료 구조 구현, 과제가 고정하지 않은 설계 결정, 리뷰 지적 수정, 평가 질문 답변, 1단계부터 "깨질 것 같은 언어 입력" 제안(golden 입력 파일).
- **제공(Claude)**: 파일 뼈대, Makefile 규칙, 테스트 러너, **테스트 스위트를 구현 전에 빨간 상태로**, 반례 실행·sanitizer 결과, 도구 설명(`docs/build.md`).
- 원칙: 제공 테스트가 강제하는 동작은 반드시 과제 계약 문장에 명시. 구현 완료 정의 = 제공 테스트 초록 + `make sanitize` 통과 + 리뷰. 계약 주석은 실제 계약이 있는 함수만.
- 0단계 유틸리티에는 학습자 반례 제안 없음(C 함수에는 부적합). 반례 제안은 1단계 렉서부터 `.mc` 입력 파일 형태로.
- 도움 사다리: 힌트 → 반례 → 의사코드 → 부분 코드 → 참고 구현. 기반 시설(러너 등)은 처음부터 참고 구현 제공.

## 5. 다음 단계 순서

1. 과제 A 마무리(위 2절) → 평가 질문 5개 → 리뷰.
2. **과제 B(동적 배열)** 시작 시 Claude가 먼저 제공: API 이름을 고정한 계약 문장(과제 문서 갱신), `tests/test_dynarray.c` 빨간 스위트, Makefile 규칙(test-slice 규칙 복사). 할당 실패 주입은 함수 포인터/매크로 훅으로.
3. **과제 C(아레나)** 같은 방식. 구조·의사코드 기준은 `lessons/00c` 7절. 정렬 식·큰 요청 정책·블록 크기는 학습자 설계.
4. 과제 02(명세 검토) → 강의 01a·01b → 과제 03(렉서 이론). 그 뒤 1단계 렉서 구현(golden 테스트 형식으로 전환).

## 6. 세션 운영 메모

- 이 리눅스(x86_64)는 세션 호스트. 실제 네이티브 실행 대상은 학습자의 AArch64 Mac(ADR 0001 유지). 학습자 소스는 이 머신 저장소에서 편집되고 있음(untracked로 나타남).
- `gh auth` 완료(joohongpark). push 전 `git pull --rebase` — 학습자가 GitHub 웹에서 노트를 자주 수정한다.
- 학습자 노트: `note/001-basics.md`, `note/002-grammar.md`, `note/00c-c-memory.md`. 요청 시 오개념 검토.
- 문체 규칙(사용자 지적으로 확립): 수사적 연결 문구 금지, 사실 문장으로 시작, 비교는 표, 절차는 번호 목록. 강의 작성 시 CS143/CS4120/Crafting Interpreters 참조(`CURRICULUM.md` "강의 문서 작성 기준 자료").
- 학습자 습관 메모: 요구된 구체물(예제·이유·kind 표기) 생략 경향 → 채점에서 계속 확인. 반복 지적된 용어: "포인터의 수명"이 아니라 "가리키던 할당의 수명".
