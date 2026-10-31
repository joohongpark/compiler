"""「정규 언어」(reference/regular-languages.md)의 DFA, NFA, 톰프슨 구성, 부분집합 구성을
그대로 옮긴 실행 모형이다. 본문의 표를 손으로 먼저 채운 뒤 실행해서 비교한다.

    python3 reference/code/automata.py dfa 42        # INT_LITERAL DFA 실행 추적
    python3 reference/code/automata.py star aaa      # 'a*' NFA 실행 추적
    python3 reference/code/automata.py nfa '<='      # '<|<=' NFA 실행 추적
    python3 reference/code/automata.py thompson      # '<|<=' NFA의 전이 목록
    python3 reference/code/automata.py subset        # '<|<=' 부분집합 구성 표
    python3 reference/code/automata.py ends11        # '11로 끝나는' NFA의 부분집합 구성 표
    python3 reference/code/automata.py minimize      # '<|<=' DFA의 최소화
    python3 reference/code/automata.py pm            # '(+|-)=' 부분집합 구성과 최소화
    python3 reference/code/automata.py ident         # 직접 채운 IDENT 전이표 검사

이 파일은 이론의 모형이다. Mini-C 렉서는 C로, 4단원에서 직접 짠다.
"""

import sys

EPS = None  # ε-전이의 기호


# ---------------------------------------------------------------- DFA (3절)

class DFA:
    """전이표 delta[(상태, 문자 묶음)] = 다음 상태. 모든 칸이 채워져 있어야 한다."""

    def __init__(self, start, accept, delta, classify):
        self.start = start
        self.accept = set(accept)
        self.delta = delta
        self.classify = classify  # 문자 하나 -> 문자 묶음 이름

    def run(self, text, trace=False):
        state = self.start
        for ch in text:
            nxt = self.delta[(state, self.classify(ch))]
            if trace:
                print(f"  {state} --{ch!r}({self.classify(ch)})--> {nxt}")
            state = nxt
        ok = state in self.accept
        if trace:
            print(f"  입력 끝, 마지막 상태 {state}: {'수락' if ok else '거부'}")
        return ok


def digit_or_other(ch):
    return "digit" if "0" <= ch <= "9" else "other"


INT_LITERAL = DFA(
    start="S",
    accept={"D"},
    delta={
        ("S", "digit"): "D", ("S", "other"): "F",
        ("D", "digit"): "D", ("D", "other"): "F",
        ("F", "digit"): "F", ("F", "other"): "F",
    },
    classify=digit_or_other,
)


# ---------------------------------------------------------------- NFA (4절)

class NFA:
    """trans[(상태, 기호)] = 다음 상태들의 집합. 기호가 EPS이면 ε-전이다."""

    def __init__(self):
        self.trans = {}
        self.count = 0
        self.start = None
        self.accept = None

    def new_state(self):
        self.count += 1
        return self.count - 1

    def add(self, src, sym, dst):
        self.trans.setdefault((src, sym), set()).add(dst)

    def eps_closure(self, states):
        """states에서 ε-전이만 따라 갈 수 있는 상태 전부. 출발 상태도 포함한다."""
        result = set(states)
        work = list(states)
        while work:
            s = work.pop()
            for t in self.trans.get((s, EPS), ()):
                if t not in result:
                    result.add(t)
                    work.append(t)
        return frozenset(result)

    def move(self, states, sym):
        """states의 각 상태에서 기호 sym 하나로 갈 수 있는 상태 전부."""
        result = set()
        for s in states:
            result |= self.trans.get((s, sym), set())
        return result

    def run(self, text, trace=False):
        current = self.eps_closure({self.start})
        if trace:
            print(f"  시작: ε-폐포({{{self.start}}}) = {fmt(current)}")
        for ch in text:
            moved = self.move(current, ch)
            current = self.eps_closure(moved)
            if trace:
                print(f"  {ch!r}: move = {fmt(moved)}, ε-폐포 = {fmt(current)}")
        ok = self.accept in current
        if trace:
            print(f"  입력 끝: 수락 상태({self.accept}) {'포함 → 수락' if ok else '없음 → 거부'}")
        return ok


def fmt(states):
    return "{" + ", ".join(str(s) for s in sorted(states)) + "}" if states else "∅"


# ------------------------------------------------- 톰프슨 구성 (4.3절)
# 조각 하나 = (시작 상태, 수락 상태). 조각마다 시작 하나, 수락 하나다.

def sym(nfa, c):
    i, f = nfa.new_state(), nfa.new_state()
    nfa.add(i, c, f)
    return i, f


def concat(nfa, r, s):
    nfa.add(r[1], EPS, s[0])
    return r[0], s[1]


def alt(nfa, r, s):
    i, f = nfa.new_state(), nfa.new_state()
    nfa.add(i, EPS, r[0])
    nfa.add(i, EPS, s[0])
    nfa.add(r[1], EPS, f)
    nfa.add(s[1], EPS, f)
    return i, f


def star(nfa, r):
    i, f = nfa.new_state(), nfa.new_state()
    nfa.add(i, EPS, r[0])
    nfa.add(i, EPS, f)
    nfa.add(r[1], EPS, r[0])
    nfa.add(r[1], EPS, f)
    return i, f


def less_or_less_equal():
    """정규식 '<|<=' 를 톰프슨 구성으로 조립한다."""
    nfa = NFA()
    left = sym(nfa, "<")                                  # 0 --<--> 1
    right = concat(nfa, sym(nfa, "<"), sym(nfa, "="))     # 2 --<--> 3 -ε-> 4 --=--> 5
    nfa.start, nfa.accept = alt(nfa, left, right)         # 6 -ε-> 0, 2 / 1, 5 -ε-> 7
    return nfa


def a_star():
    """정규식 'a*' 를 톰프슨 구성으로 조립한다."""
    nfa = NFA()
    nfa.start, nfa.accept = star(nfa, sym(nfa, "a"))     # 0 --a--> 1, 새 시작 2, 새 수락 3
    return nfa


def plus_or_minus_equal():
    """정규식 '(+|-)=' 를 톰프슨 구성으로 조립한다. '+='와 '-='를 인식한다."""
    nfa = NFA()
    sign = alt(nfa, sym(nfa, "+"), sym(nfa, "-"))        # 0 --+--> 1, 2 -----> 3 / 4 -ε-> 0, 2 / 1, 3 -ε-> 5
    nfa.start, nfa.accept = concat(nfa, sign, sym(nfa, "="))   # 5 -ε-> 6 --=--> 7
    return nfa


def ends_with_11():
    """5절의 '0과 1로 된 문자열 중 11로 끝나는 것' NFA. ε-전이가 없다."""
    nfa = NFA()
    q0, q1, q2 = nfa.new_state(), nfa.new_state(), nfa.new_state()
    nfa.add(q0, "0", q0)
    nfa.add(q0, "1", q0)
    nfa.add(q0, "1", q1)
    nfa.add(q1, "1", q2)
    nfa.start, nfa.accept = q0, q2
    return nfa


# ------------------------------------------------- 부분집합 구성 (5절)

def subset_construction(nfa, alphabet, trace=False):
    """DFA 상태 하나 = NFA 상태 집합 하나. 빈 집합은 실패 상태다."""
    start = nfa.eps_closure({nfa.start})
    names = {start: "A"}
    order = [start]
    delta = {}
    i = 0
    while i < len(order):
        current = order[i]
        i += 1
        for c in alphabet:
            nxt = nfa.eps_closure(nfa.move(current, c))
            if nxt not in names:
                names[nxt] = "F" if not nxt else chr(ord("A") + len([n for n in names if n]))
                order.append(nxt)
            delta[(names[current], c)] = names[nxt]
    if trace:
        print("| DFA 상태 | NFA 상태 집합 | " + " | ".join(f"입력 {c}" for c in alphabet) + " | 수락? |")
        print("|---" * (len(alphabet) + 3) + "|")
        for s in order:
            row = " | ".join(delta[(names[s], c)] for c in alphabet)
            ok = "예" if nfa.accept in s else "아니오"
            print(f"| {names[s]} | {fmt(s)} | {row} | {ok} |")
    accept = {names[s] for s in order if nfa.accept in s}
    return DFA(names[start], accept, delta, classify=lambda ch: ch)


# ------------------------------------------------- DFA 최소화 (5.5절)

def minimize(dfa, alphabet, trace=False):
    """분할 정제. 수락/비수락 두 그룹에서 출발해, 같은 그룹 안에서 어떤 기호로
    서로 다른 그룹으로 가는 상태들을 떼어 낸다. 더 떼어 낼 것이 없으면 끝난다."""
    states = sorted({dfa.start} | {s for s, _ in dfa.delta} | set(dfa.delta.values()))
    groups = [g for g in (sorted(s for s in states if s in dfa.accept),
                          sorted(s for s in states if s not in dfa.accept)) if g]
    round_no = 0
    while True:
        if trace:
            print(f"  {round_no}회차: " + "  ".join("{" + ", ".join(g) + "}" for g in groups))
        index = {s: i for i, g in enumerate(groups) for s in g}
        new_groups = []
        for g in groups:
            by_sig = {}
            for s in g:
                sig = tuple(index[dfa.delta[(s, c)]] for c in alphabet)
                by_sig.setdefault(sig, []).append(s)
            new_groups.extend(by_sig.values())
        if len(new_groups) == len(groups):
            break
        groups = new_groups
        round_no += 1
    if trace:
        merged = [g for g in groups if len(g) > 1]
        print("  합칠 상태: " + ("  ".join("{" + ", ".join(g) + "}" for g in merged) if merged else "없음"))
    return groups


# ------------------------------------------------- 직접 채우는 IDENT 전이표

def ident_class(ch):
    if ("a" <= ch <= "z") or ("A" <= ch <= "Z"):
        return "letter"
    if "0" <= ch <= "9":
        return "digit"
    if ch == "_":
        return "underscore"
    return "other"


# [A-Za-z_][A-Za-z0-9_]* 의 전이표를 직접 채운다. 모든 (상태, 문자 묶음) 칸이 있어야 한다.
# 예: IDENT_DELTA = {("S", "letter"): "...", ...}
IDENT_START = None
IDENT_ACCEPT = set()
IDENT_DELTA = {}


def check_ident():
    if IDENT_START is None:
        print("IDENT_START, IDENT_ACCEPT, IDENT_DELTA를 먼저 채운다.")
        return
    dfa = DFA(IDENT_START, IDENT_ACCEPT, IDENT_DELTA, ident_class)
    states = {IDENT_START} | {s for s, _ in IDENT_DELTA} | set(IDENT_DELTA.values())
    missing = [(s, c) for s in sorted(states)
               for c in ("letter", "digit", "underscore", "other") if (s, c) not in IDENT_DELTA]
    if missing:
        print("비어 있는 칸:", missing)
        return
    cases = {"a": True, "_tmp": True, "z9_": True, "Q": True,
             "": False, "7up": False, "a-b": False, "a b": False}
    bad = [t for t, want in cases.items() if dfa.run(t) != want]
    print("통과" if not bad else f"틀린 입력: {bad}")


# ---------------------------------------------------------------- 실행

def main(argv):
    cmd = argv[1] if len(argv) > 1 else ""
    if cmd == "dfa" and len(argv) == 3:
        INT_LITERAL.run(argv[2], trace=True)
    elif cmd == "star" and len(argv) == 3:
        a_star().run(argv[2], trace=True)
    elif cmd == "nfa" and len(argv) == 3:
        less_or_less_equal().run(argv[2], trace=True)
    elif cmd == "thompson":
        nfa = less_or_less_equal()
        print(f"시작 {nfa.start}, 수락 {nfa.accept}")
        for (s, c), ts in sorted(nfa.trans.items(), key=lambda kv: kv[0][0]):
            print(f"  {s} --{'ε' if c is EPS else c}--> {fmt(ts)}")
    elif cmd == "subset":
        subset_construction(less_or_less_equal(), ["<", "="], trace=True)
    elif cmd == "ends11":
        subset_construction(ends_with_11(), ["0", "1"], trace=True)
    elif cmd == "minimize":
        minimize(subset_construction(less_or_less_equal(), ["<", "="]), ["<", "="], trace=True)
    elif cmd == "pm":
        dfa = subset_construction(plus_or_minus_equal(), ["+", "-", "="], trace=True)
        print()
        minimize(dfa, ["+", "-", "="], trace=True)
    elif cmd == "ident":
        check_ident()
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
