/* 1단원 스텁. units/01-return-2.md의 풀이 예제를 따라 채운다. */
#include "parser.h"
#include "lexer.h"

typedef struct {
    const DynArray *tokens;
    size_t index;          /* 다음에 읽을 토큰 */
    Arena *arena;
    Diag *diag;
} Parser;

static Node *parse_expression(Parser *p);

/* 다음 토큰을 보기만 한다. 마지막 토큰이 TOK_EOF이고 advance가 그 너머로
   가지 않으므로 index는 항상 범위 안이다. tokens는 파싱 중에 바뀌지 않으므로
   da_at이 돌려준 포인터는 파싱이 끝날 때까지 유효하다. */
static const Token *peek(const Parser *p) {
    return da_at(p->tokens, p->index);
}

/* EOF가 아니라면, 다음 토큰으로 전진한다. */
static const Token *advance(Parser *p) {
    const Token *t = peek(p);
    if (t->kind != TOK_EOF) {
        p->index += 1;
    }
    return t;
}

/* 다음 토큰이 kind면 소비해서 돌려준다. 아니면 그 토큰 위치에 진단을 내고 NULL. */
static const Token *expect(Parser *p, TokenKind kind) {
    const Token *t = peek(p);
    if (t->kind != kind) {
        diag_error(p->diag, STAGE_PARSE, t->pos, "expected %s, found %s",
                   token_kind_name(kind), token_kind_name(t->kind));
        return NULL;
    }
    return advance(p);
}

static Node *new_node(Parser *p, NodeKind kind, SourcePos pos) {
    Node *n = arena_alloc(p->arena, sizeof(Node), _Alignof(Node));
    if (n == NULL) {
        diag_error(p->diag, STAGE_PARSE, pos, "out of memory");
        return NULL;
    }
    n->kind = kind;
    n->pos = pos;
    return n;
}



/* primary = "(" expression ")" | INT_LITERAL ; */
static Node *parse_primary(Parser *p) {
    const Token *t = peek(p);
    /* "(" */
    if (t->kind == TOK_LPAREN) {
        advance(p);
        /* expression ")" */
        Node *value = parse_expression(p);
        if (value == NULL || expect(p, TOK_RPAREN) == NULL) {
            return NULL;
        }
        return value;
    }
    /* INT_LITERAL */
    const Token *lit = expect(p, TOK_INT_LITERAL);
    if (lit == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_INT_LITERAL, lit->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.int_literal.value = lit->value;
    return n;
}

/* unary = ( "+" | "-" ) unary | primary ; */
static Node *parse_unary(Parser *p) {
    const Token *t = peek(p);
    /* "+" | "-" */
    if (t->kind == TOK_PLUS || t->kind == TOK_MINUS ) {
        advance(p);
        /* unary */
        Node *unary = parse_unary(p);
        if (unary == NULL) {
            return NULL;
        }
        Node *n = new_node(p, NODE_UNARY, t->pos);
        if (n == NULL) {
            return NULL;
        }
        n->as.unary.op = t->kind == TOK_PLUS ? UNARY_PLUS : UNARY_MINUS;
        n->as.unary.target = unary;
        return n;
    }
    /* primary */
    Node *primary = parse_primary(p);
    if (primary == NULL) {
        return NULL;
    }
    return primary;
}

/* 이항 연산자 토큰을 AST의 연산자로 바꾼다. 부르는 쪽이 이항 연산자 토큰만 넘긴다. */
static BinaryOp binary_op_of(TokenKind kind) {
    switch (kind) {
        case TOK_PLUS:
            return BINARY_PLUS;
        case TOK_MINUS:
            return BINARY_MINUS;
        case TOK_ASTERISK:
            return BINARY_MULTIPLY;
        case TOK_SLASH:
            return BINARY_DIVIDE;
        case TOK_PERCENT:
            return BINARY_REM;
        default:
            return BINARY_PLUS;
    }
}

/* factor = unary { ( "*" | "/" | "%" ) unary } ; */
static Node *parse_factor(Parser *p) {
    Node *parent_unary = parse_unary(p);
    if (parent_unary == NULL) {
        return NULL;
    }
    while (true) {
        const Token *t = peek(p);
        /* "*" | "/" | "%" */
        if (t->kind == TOK_ASTERISK || t->kind == TOK_SLASH || t->kind == TOK_PERCENT ) {
            advance(p);
            /* unary */
            Node *right_unary = parse_unary(p);
            if (right_unary == NULL) {
                return NULL;
            }
            Node *n = new_node(p, NODE_BINARY, t->pos);
            if (n == NULL) {
                return NULL;
            }
            n->as.binary.op = binary_op_of(t->kind);
            n->as.binary.lhs = parent_unary;
            n->as.binary.rhs = right_unary;
            parent_unary = n;
        } else {
            return parent_unary;
        }
    }
}

/* term = factor { ( "+" | "-" ) factor } ; */
static Node *parse_term(Parser *p) {
    Node *parent_factor = parse_factor(p);
    if (parent_factor == NULL) {
        return NULL;
    }
    while (true) {
        const Token *t = peek(p);
        /* "+" | "-" */
        if (t->kind == TOK_PLUS || t->kind == TOK_MINUS ) {
            advance(p);
            /* factor */
            Node *right_factor = parse_factor(p);
            if (right_factor == NULL) {
                return NULL;
            }
            Node *n = new_node(p, NODE_BINARY, t->pos);
            if (n == NULL) {
                return NULL;
            }
            n->as.binary.op = binary_op_of(t->kind);
            n->as.binary.lhs = parent_factor;
            n->as.binary.rhs = right_factor;
            parent_factor = n;
        } else {
            return parent_factor;
        }
    }
}

/* expression = term ; */
static Node *parse_expression(Parser *p) {
    Node *term = parse_term(p);
    return term;
}

/* statement = "return" expression ";" ; */
static Node *parse_statement(Parser *p) {
    const Token *kw = expect(p, TOK_KW_RETURN);
    if (kw == NULL) {
        return NULL;
    }
    Node *value = parse_expression(p);
    if (value == NULL || expect(p, TOK_SEMICOLON) == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_RETURN, kw->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.return_stmt.value = value;
    return n;
}

/* function = "int" IDENT "(" ")" "{" statement "}" ; */
static Node *parse_function(Parser *p) {
    /* "int" */
    const Token *kw = expect(p, TOK_KW_INT);
    if (kw == NULL) {
        return NULL;
    }
    /* IDENT */
    const Token *name = expect(p, TOK_IDENT);
    if (name == NULL) {
        return NULL;
    }
    /* "(" ")" "{" */
    if (expect(p, TOK_LPAREN) == NULL || expect(p, TOK_RPAREN) == NULL || expect(p, TOK_LBRACE) == NULL) {
        return NULL;
    }
    /* statement */
    Node *body = parse_statement(p);
    if (body == NULL) {
        return NULL;
    }
    /* "}" */
    if (expect(p, TOK_RBRACE) == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_FUNCTION, kw->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.function.name = name->text;
    n->as.function.body = body;
    return n;
}

/* program = function EOF ; */
static Node *parse_program(Parser *p) {
    Node *fn = parse_function(p);
    if (fn == NULL || expect(p, TOK_EOF) == NULL) {
        return NULL;
    }
    return fn;
}

Node *parse(const DynArray *tokens, Arena *arena, Diag *diag) {
    Parser p = { tokens, 0, arena, diag };
    return parse_program(&p);
}