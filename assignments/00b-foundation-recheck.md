# 00b. 기초 보강 재확인

## 방법

다음 강의를 순서대로 읽은 뒤 답한다.

1. `lessons/00a-source-to-executable.md`
2. `lessons/00b1-grammar-basics.md`
3. `lessons/00b2-operator-grammar.md`
4. `lessons/00c-c-memory-lifetimes.md`

강의 문서를 참고해도 되지만 문장을 그대로 복사하지 말고 다른 예와 자신의 이유를 사용한다. 한 번에 모두 풀지 않고 강의 하나를 마칠 때 관련 문제만 풀어도 된다.

## 문제

1. 소스 `count = count + 1;`에서 token kind와 lexeme을 구분해 모든 토큰을 나열하라. `EOF`도 포함한다.

2. 다음 식의 AST를 들여쓰기된 트리로 표현하라. 괄호와 세미콜론을 별도 AST node로 둘 것인지도 설명하라.

```c
result = (3 + 4) * 5;
```

3. 다음 소스가 AST에서 단순 IR로 내려갈 때 어떤 temporary와 연산이 필요할지 제안하라.

```c
y = a * b + c;
```

4. 다음 네 실패를 lexing, parsing, name resolution, type checking, runtime 중 하나로 분류하고 이유를 적어라.

```text
int main() { return #; }
int main( { return 0; }
int main() { return unknown; }
int main() { bool x = 3; return 0; }
int main() { return 10 / 0; }
```

5. 다음 문법이 `8 - 3 - 1`을 두 방식으로 해석할 수 있음을 괄호로 보이고, 왼쪽 결합이 되도록 고쳐라.

```text
Expr -> Expr "-" Expr | INT
```

6. 다음 좌재귀 문법을 반복을 사용하는 EBNF로 바꿔라.

```text
List -> List "," IDENT | IDENT
```

7. 다음 함수가 반환한 값이 왜 안전하지 않은지 객체 수명과 포인터를 모두 언급해 설명하라. 안전한 API 대안 하나도 제안하라.

```c
typedef struct {
    const int *data;
    size_t length;
} IntSlice;

IntSlice values(void) {
    int local[] = {1, 2, 3};
    return (IntSlice){local, 3};
}
```

8. 동적 배열의 buffer가 `realloc`으로 이동했다. 배열의 옛 시작 주소뿐 아니라 옛 buffer의 세 번째 원소를 가리키던 포인터도 사용할 수 없는 이유를 설명하라.

9. source buffer를 한 번 heap에 읽고 모든 token lexeme을 slice로 보관한다고 가정한다. source buffer, token array, AST를 어떤 순서로 해제해야 하는지 제안하고 이유를 적어라.

10. AST arena의 현재 block 공간이 부족하다. 기존 block을 `realloc`하는 방식과 새 block을 연결하는 방식을 비교하고 어느 쪽을 선택할지 설명하라.

## 판정 기준

- 1--4번: 컴파일 파이프라인과 표현 구분
- 5--6번: 문법과 좌재귀
- 7--10번: C 수명과 소유권

세 영역 모두 70% 이상이고 전체적으로 핵심 오개념이 없으면 기초 개념 관문을 통과한다. 미달 영역만 새로운 문제로 재평가한다.
