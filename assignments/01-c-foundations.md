# 01. C 기초 복구와 메모리 소유권

## 목표

컴파일러 구현에 반복해서 필요한 세 자료 구조를 C11로 직접 구현하며 포인터, 수명, 재할당, 정수 overflow 처리 능력을 확인한다.

이 과제는 시작 진단 피드백 후 난이도를 조정할 수 있다. 진단 답변 전에는 설계만 읽고, 구현은 바로 시작하지 않아도 된다.

## 공통 규칙

- 공개 함수마다 입력, 출력, 소유권, 실패 조건을 주석으로 기록한다.
- 할당 실패를 무시하지 않는다.
- 크기 계산에서 `size_t` overflow 가능성을 검사한다.
- 테스트가 내부 구현 세부사항에 의존하지 않게 한다.
- `make`의 엄격한 경고와 sanitizer를 모두 통과한다.

## 과제 A: String slice

소유하지 않는 문자열 뷰를 설계한다.

```c
typedef struct {
    const char *data;
    size_t length;
} StringSlice;
```

다음 연산을 구현한다.

- 두 slice의 동등성 비교
- prefix 검사
- 안전한 sub-slice 생성
- 64비트 정수 파싱과 overflow 보고

문서에는 slice가 가리키는 메모리보다 오래 살아남으면 안 되는 이유를 예로 설명한다.

## 과제 B: 동적 배열

최소한 `uint8_t` 또는 임의의 고정 크기 원소를 담는 동적 배열을 설계한다.

- 초기화와 해제
- 한 원소 추가
- 여러 원소 추가
- 용량 확장
- 범위 검사 접근

다음 실패를 테스트한다.

- 필요한 용량 계산 overflow
- 원소 수와 원소 크기의 곱 overflow
- 할당 실패를 주입했을 때 기존 데이터 보존

overflow 검사는 곱셈·덧셈을 수행하기 전에 해야 한다. overflow가 이미 일어난 작은 값으로 할당에 성공하면 실제 필요보다 작은 buffer에 쓰게 되므로, 이 검사는 최적화가 아니라 범위 안전 조건이다.

```c
if (element_size != 0 && count > SIZE_MAX / element_size) {
    return false;
}

if (additional > SIZE_MAX - length) {
    return false;
}
```

배열 구조체를 값으로 복사하면 heap buffer가 아니라 `data` 포인터만 복사되어 소유자가 둘이 되고, 양쪽이 `free`하면 double free가 된다. 복사 정책을 하나 정해 문서화한다: 단순 복사 금지, 기존 소유자를 비우는 move 연산 제공, 또는 buffer까지 복제하는 clone 연산 제공.

`realloc` 결과를 임시 포인터에 먼저 저장해야 하는 이유를 회고에 쓴다.

## 과제 C: Arena allocator

AST 노드를 한꺼번에 해제하기 위한 arena를 구현한다.

- 정렬을 고려한 할당
- 새 block 추가
- 전체 해제
- 선택: 현재 arena의 총 예약·사용 바이트 통계

다음 invariant를 정의하고 테스트한다.

- 반환 주소가 요청한 정렬을 만족한다.
- 이미 반환한 주소는 arena 전체 해제 전까지 유효하다.
- 새 block을 추가해도 이전 주소가 바뀌지 않는다.
- 크기 계산 overflow 시 할당을 시도하지 않는다.

할당 함수 내부의 권장 순서는 다음과 같다.

1. cursor를 요청한 정렬에 맞춘다.
2. 정렬 계산 자체가 overflow하지 않았는지 확인한다.
3. 정렬된 위치부터 `size`바이트가 현재 block에 들어가는지 확인한다.
4. 들어가면 주소를 반환하고 cursor를 전진시킨다.
5. 부족하면 기존 block을 이동하지 않고 새 block을 연결한다.

## 설계 제출

구현 전에 다음 표를 작성한다.

| 객체 | 메모리 소유자 | 유효 기간 | 이동 가능 여부 | 해제 책임 |
|---|---|---|---|---|
| `StringSlice` |  |  |  |  |
| 동적 배열 buffer |  |  |  |  |
| arena block |  |  |  |  |
| arena가 반환한 주소 |  |  |  |  |

## 평가 질문

1. slice와 NUL 종료 문자열의 계약은 어떻게 다른가?
2. 동적 배열의 capacity를 두 배로 늘리는 전략의 분할 상환 비용은 무엇인가?
3. `new_capacity * element_size`에서 overflow를 어떻게 검사하는가?
4. arena가 개별 객체 해제를 지원하지 않아도 AST에 적합한 이유는 무엇인가?
5. arena 내부 block을 `realloc`으로 키우면 어떤 invariant가 깨지는가?

## 통과 기준

- 공개 API의 소유권 계약이 모호하지 않다.
- 정상·경계·실패 경로 테스트가 있다.
- 엄격한 경고 없이 빌드된다.
- AddressSanitizer와 UndefinedBehaviorSanitizer를 통과한다.
- 평가 질문에 새 예시를 들어 설명할 수 있다.

