## Lexer
 - 언어 원문을 조각내는 (어휘 분석을 해서 어휘 단위로 자르는) 프로그램.
 - `lex-`는 그리스어 lexis(단어, 말)이 어원.
   - lex-가 붙은 단어를 보면 일단 "단어"와 관련된 것이구나 라고 추측할 수 있음.
   - lexicon — 사전, 어휘 목록
   - lexical - 단어 차원의
   - lexeme - lex + -eme ("~의 최소 단위")
 - lexeme: token 하나로 분류된 원문 글자 구간 (의미의 최소 단위가 아니라, 토큰 단위로 잘린 원문 조각을 의미)

만약 아래와 같은 줄을 lexer가 처리하면, 아래 lexeme이 생김.

> `int age = 42;` -> `int`, `age`, `=`, `42`, `;`

## Parser
 -  위 lexeme 나열(토큰)들을 읽고, 규칙에 따라 분석하여 구조화를 진행해 Tree 구조로 만드는 프로그램.
   -  위 토큰들의 단순 나열 (`int`, `age`, `=`, `42`, `;`) 이 [타입] [이름] = [식] ; 형태의 변수 선언 구조를 이루는지 문법으로 검사하고, 그 구조를 트리(AST)로 만든다.

### Parse tree / AST
 - Parser가 아래 규칙을 가지고 있고, (`40`, `+`, `2`) 토큰 나열을 분석한다 하자.
   - `Expression → Expression "+" Term | Term`
   - `Term       → INTEGER_LITERAL`
 - Parser는 위 규칙에 따라 아래와 같은 형태로 Parse tree를 만든다.
```
Expression
├── Expression
│   └── Term
│       └── INTEGER_LITERAL("40")
├── "+"
└── Term
    └── INTEGER_LITERAL("2")
```
 - Parse tree는 문법의 세부 요소들을 포함하고 있다, 예를 들면 좌변의 표현식이 40이고, 우변에는 2가 있고, "+" 라는 문자열이 중간에 있고...
 - AST는 문법 규칙을 적용하며 거쳐 온 중간 단계(Expression → Term 같은 비단말 층)를 생략하고, 세미콜론이나 괄호처럼 구조를 알아내는 데만 쓰인 요소들을 남기지 않는다.
```
BinaryAdd
├── Integer(40)
└── Integer(2)
```
