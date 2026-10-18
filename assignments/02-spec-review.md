# 02. Mini-C 명세 검토

> 과정 구조 변경(2026-10-18)에 따라 A절과 7번은 완료되었고, 나머지 문항은 해당 단원에서 다룬다. 위치는 [CURRICULUM.md](../CURRICULUM.md)의 "기존 과제의 위치" 표를 따른다.

## 목적

구현 전에 언어 명세를 읽고 문법과 의미 규칙에서 모호함, 충돌, 빠진 경계 조건을 찾아내는 연습이다. 좋은 컴파일러 구현은 코딩보다 먼저 입력 언어의 계약을 명확히 한다.

먼저 `LANGUAGE.md`를 읽는다. 외부 자료는 사용해도 되지만, 답에는 자신의 판단 근거를 적는다.

## A. 프로그램 판정

각 프로그램이 올바른지 판정한다. 잘못되었다면 lexing, parsing, name resolution, type checking, control-flow analysis, runtime 중 어느 단계가 보고해야 하는지 적는다.

### 1

```c
int main() {
    int x = 1;
    {
        bool x = true;
    }
    return x;
}
```

### 2

```c
int main() {
    int x = x;
    return x;
}
```

### 3

```c
int later(int x) {
    return earlier(x);
}

int earlier(int x) {
    return x + 1;
}

int main() {
    return later(41);
}
```

### 4

```c
int main() {
    if (1) return 1;
    return 0;
}
```

### 5

```c
int main() {
    int x = 0;
    false && ((x = 1) == 1);
    return x;
}
```

### 6

```c
int choose(bool yes) {
    if (yes)
        return 1;
}

int main() {
    return choose(true);
}
```

## B. 구문과 AST

7. `a = b = 1 + 2 * 3 == 7 || false`의 연산자 결합 구조를 괄호로 완전히 표시하라.
8. 위 식에서 assignment의 왼쪽을 문법 단계가 아니라 의미 분석 단계에서 검사하는 장단점을 설명하라.
9. dangling-else 규칙이 적용되는 다음 코드를 들여쓰기만으로 의미가 드러나게 다시 써라.

```c
if (a)
    if (b)
        f();
    else
        g();
```

10. `void f() { return; }`의 AST에서 생략된 return expression을 어떻게 표현할지 제안하라.

## C. 명세 비평

11. 명세에서 구현자가 서로 다르게 해석할 가능성이 있는 문장 하나를 찾아 더 엄밀하게 고쳐 써라.
12. `int` overflow 의미가 C와 어떻게 다른지 설명하고 C 해석기에서 생길 수 있는 버그를 예로 들어라.
13. 모든 지역 변수를 기본값으로 초기화하는 결정의 장점과 학습상 단점을 각각 하나 제시하라.
14. ASCII 제한을 유지할지 UTF-8 식별자를 v1부터 지원할지 하나를 선택하고 근거를 적어라.
15. v1에 꼭 추가하거나 제거해야 한다고 생각하는 기능 하나를 제안하고, 구현 복잡도와 학습 효과를 비교하라.

## 제출과 평가

`assignments/02-spec-review-answer.md` 또는 대화로 제출한다. 이 과제는 다음을 평가한다.

- 문법과 의미 분석 단계를 구분하는가?
- 명세 문장으로부터 일관되게 결과를 유도하는가?
- 경계 조건과 반례를 스스로 찾는가?
- 구현 난이도와 언어 설계의 이점을 함께 비교하는가?

진단 결과에 따라 필수 제출 범위를 조정한다. 명세 비평 답변에서 발견된 실제 결함은 `LANGUAGE.md`에 반영한다.

