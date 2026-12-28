enum Type {
    TYPE_INTEGER = TOKEN_KW_INT,
    TYPE_DOUBLE = TOKEN_KW_DOUBLE
};

enum ExpressionKind {
    EXPRESSION_ADD  = TOKEN_ADD,
    EXPRESSION_SUB  = TOKEN_SUB,
    EXPRESSION_ITOD = TOKEN_KW_ITOD,
    EXPRESSION_DTOI = TOKEN_KW_DTOI,
    EXPRESSION_ID   = TOKEN_ID,
    EXPRESSION_CONST,
    EXPRESSION_UNIT
};

typedef struct Expression Expression;
struct Expression {
    ExpressionKind kind;
    Expression* lhs = NULL;
    Expression* rhs = NULL;
    Token t;

    static Expression* new_() {
        Expression* e = (Expression*) malloc(sizeof(Expression));
        e->kind = EXPRESSION_ADD;
        e->lhs = e->rhs = NULL;
        return e;
    }
};

struct Declaration {
    Type type;
    da<Token> tokens;
};

struct Assignment {
    Token lhs;
    Expression* rhs = NULL;
};

struct Function {
    Token func_name;
    Type return_type;
    Token return_value;
    da<Declaration> decls;
    da<Assignment>  assignments;
};

enum StatementKind {
    STMT_DECLARATION,
    STMT_ASSIGNMENT,
    STMT_RETURN,
};

void blame_expression(Expression* e) {
    switch (e->kind) {
        case EXPRESSION_UNIT:
        case EXPRESSION_CONST:
        case EXPRESSION_ID: {
            blame_token(e->t);
        } break;
        case EXPRESSION_ITOD:
        case EXPRESSION_DTOI: {
            blame_token(e->t);
        } break;
        case EXPRESSION_ADD:
        case EXPRESSION_SUB: {
            blame_token(e->t);
        } break;
    };
}

struct Parser {
    Lexer &l;
    Token tok;
    size_t pos = 0;
    size_t err_count = 0;

    Parser(Lexer& l) : l(l) {
        advance();
    };

    void report_current_token() {
        err_count += 1;
        blame_token(tok);
    }

    #define report_error(msg, ...) \
        do { \
            printf("ERROR (%d,%d): " msg "\n", tok.line_number, tok.offset + 1 __VA_OPT__(,) __VA_ARGS__); \
            report_current_token(); \
        } while (0)

    void advance() {
        tok = l.get_next_token();
        if (tok.kind != TOKEN_EOF) ++pos;
        while (tok.kind == TOKEN_ERROR) {
            tok = l.get_next_token();
            ++pos;
            err_count += 1;
        }
    }

    bool expect(TokenKind kind, const char* expected_what) {
        if (tok.kind != kind) {
            report_error("expected %s, got %s", expected_what, TTT[tok.kind]);
            return true;
        }
        return false;
    }

    bool expect_and_advance(TokenKind kind, const char* expected_what) {
        bool res = expect(kind, expected_what);
        if (!res) advance();
        return res;
    }

    void panic() {
        while (tok.kind != TOKEN_SEMICOLON && tok.kind != TOKEN_EOF)
            advance();
        if (tok.kind != TOKEN_EOF) advance();
    }

    void panic_to(TokenKind kind) {
        while (tok.kind != TOKEN_SEMICOLON &&
               tok.kind != kind &&
               tok.kind != TOKEN_EOF)
            advance();
        if (tok.kind != TOKEN_EOF) advance();
    }

    bool expect_type() {
        if (tok.kind != TOKEN_KW_INT && tok.kind != TOKEN_KW_DOUBLE) {
            if (tok.kind == TOKEN_ID) {
                StringV name = sym_table.get_name(tok.id);
                report_error("'%.*s' is not a name of a type, try 'int' or 'double' instead",
                             name.length, name.string);
            } else {
                report_error("expected a type name, got %s", TTT[tok.kind]);
            }
            return true;
        }
        return false;
    }

    Function parse_function() {
        Function res {};

        bool failed = false;

        if (expect_type()) {
            failed = true;
            goto skip_func_init;
        }
        res.return_type = (Type) tok.kind;
        advance();

        if (expect(TOKEN_ID, "an identifier")) {
            failed = true;
            goto skip_func_init;
        } else
            res.func_name = tok;
        advance();

        failed =
            expect_and_advance(TOKEN_LPAREN, "an opening parentheses") ||
            expect_and_advance(TOKEN_RPAREN, "a closing parentheses") ||
            expect_and_advance(TOKEN_LBRACE, "an opening brace");

    skip_func_init:
        if (failed) panic_to(TOKEN_LBRACE);

        Declaration decl;
        Assignment asgn;

        size_t return_count = 0;
        StatementKind last = STMT_DECLARATION;
        while (true) {
            switch (tok.kind) {

                case TOKEN_KW_INT: case TOKEN_KW_DOUBLE: {
                    if (last != STMT_DECLARATION)
                        report_error("declarations must all come before assignments");
                    decl = parse_declaration();
                    if (decl.tokens.size == 0) {
                        panic(); break;
                    }
                    res.decls.append(decl);
                } break;

                case TOKEN_ID: {
                    asgn = parse_assignment();
                    if (asgn.rhs == NULL) {
                        panic(); break;
                    }
                    res.assignments.append(asgn);
                    last = STMT_ASSIGNMENT;
                } break;

                case TOKEN_KW_RETURN: {
                    return_count += 1;
                    bool failed = false;
                    advance();
                    if (expect(TOKEN_ID, "return identifier")) {
                        failed = true;
                    } else {
                        // res.return_value = tokens[pos];
                        res.return_value = tok;
                        advance();
                        failed |= expect_and_advance(TOKEN_SEMICOLON, "semicolon");
                    }

                    if (failed) panic();
                    else        last = STMT_RETURN;
                } break;

                case TOKEN_EOF:
                case TOKEN_RBRACE: {
                    goto out_of_loop;
                } break;

                default: {
                    report_error("declarations, assignments or return statements cannot start with %s",
                                 TTT[tok.kind]);
                    panic();
                } break;
            }
        }

    out_of_loop:

        if (res.decls.size == 0) {
            report_error("expected a type name for declaration, got %s", TTT[tok.kind]);
            printf("NOTE: there must be at least one declaration\n");
        } else if (res.assignments.size == 0) {
            report_error("expected an identifier for assignment, got %s", TTT[tok.kind]);
            printf("NOTE: there must be at least one assignment\n");
        }

        if (return_count != 1)
            report_error("function body must have exactly one return statement");
        if (last != STMT_RETURN)
            report_error("function body must end with single proper return statement");

        expect_and_advance(TOKEN_RBRACE, "closing brace");
        expect(TOKEN_EOF, "end of file");

        return res;
    }


    Declaration parse_declaration() {
        Declaration res {};
        bool failed = false;

        if (expect_type()) {
            return res; // input does not start with a type
        }

        // if (tokens[pos].kind == TOKEN_KW_INT) res.type = TYPE_INTEGER;
        // if (tokens[pos].kind == TOKEN_KW_DOUBLE) res.type = TYPE_DOUBLE;
        res.type = (Type) tok.kind;
        advance();

        if (expect(TOKEN_ID, "an identifier")) {
            return res;
        }
        res.tokens.append(tok);
        advance();
        while (tok.kind != TOKEN_SEMICOLON) {
            if (expect_and_advance(TOKEN_COMMA, "comma") ||
                expect(TOKEN_ID, "an identifier"))
            {
                res.tokens.size = 0;
                goto skip_parsing_declaration;
            }
            // res.tokens.append(tokens[pos++]);
            res.tokens.append(tok);
            advance();
        }
        advance();

    skip_parsing_declaration:
        return res;
    }


    Assignment parse_assignment() {
        Assignment res;
        bool failed = false;

        if (expect(TOKEN_ID, "an identifier"))
            return res;

        // res.lhs = tokens[pos];
        res.lhs = tok;
        advance();

        if (expect_and_advance(TOKEN_ASSIGN, "an assignment"))
            return res;

        res.rhs = parse_expression();
        if (res.rhs == NULL) return res;

        if (expect_and_advance(TOKEN_SEMICOLON, "semicolon"))
            res.rhs = NULL;

        return res;
    }


    Expression* parse_expression() {
        Expression* r = parse_small_expression();
        if (r == NULL) return NULL;
        while (tok.kind == TOKEN_ADD || tok.kind == TOKEN_SUB) {
            Expression* tmp = Expression::new_();
            tmp->kind = (ExpressionKind) tok.kind;
            tmp->lhs = r;
            tmp->t = tok;
            advance();
            tmp->rhs = parse_small_expression();
            // tmp->left = tmp->lhs->left;
            if (tmp->rhs == NULL) return NULL;
            // tmp->right = tmp->rhs->right;
            r = tmp;
        }
        return r;
    }


    Expression* parse_small_expression() {
        Expression* r = Expression::new_();
        switch (tok.kind) {
            case TOKEN_ID: {
                r->kind = EXPRESSION_ID;
                r->t = tok;
                advance();
            } break;
            case TOKEN_INTEGER:
            case TOKEN_REAL: {
                r->kind = EXPRESSION_CONST;
                r->t = tok;
                advance();
            } break;
            case TOKEN_LPAREN: {
                r->kind = EXPRESSION_UNIT;
                r->t = tok;
                advance();
                r->lhs = parse_expression();
                if (r->lhs == NULL) return NULL;
                expect_and_advance(TOKEN_RPAREN, "an closing parentheses");
            } break;
            case TOKEN_KW_ITOD: {
                r->kind = EXPRESSION_ITOD;
                advance();
                r->t = tok;
                expect_and_advance(TOKEN_LPAREN, "an opening parentheses");
                r->lhs = parse_expression();
                if (r->lhs == NULL) return NULL;
                expect_and_advance(TOKEN_RPAREN, "an opening parentheses");
            } break;
            case TOKEN_KW_DTOI: {
                r->kind = EXPRESSION_DTOI;
                advance();
                r->t = tok;
                expect_and_advance(TOKEN_LPAREN, "an opening parentheses");
                r->lhs = parse_expression();
                if (r->lhs == NULL) return NULL;
                expect_and_advance(TOKEN_RPAREN, "an opening parentheses");
            } break;
            default: {
                expect(TOKEN_ID, "an identifier, number or parenthesized expression");
                r = NULL;
            } break;
        }
        return r;
    }

};

void print_expression_tree(Expression* e) {
    switch (e->kind) {
        case EXPRESSION_ADD: {
            printf("Add(");
            print_expression_tree(e->lhs);
            printf(", ");
            print_expression_tree(e->rhs);
            printf(")");
        } break;
        case EXPRESSION_SUB: {
            printf("Sub(");
            print_expression_tree(e->lhs);
            printf(", ");
            print_expression_tree(e->rhs);
            printf(")");
        } break;
        case EXPRESSION_ITOD: {
            printf("Itod(");
            print_expression_tree(e->lhs);
            printf(")");
        } break;
        case EXPRESSION_DTOI: {
            printf("Dtoi(");
            print_expression_tree(e->lhs);
            printf(")");
        } break;
        case EXPRESSION_ID: {
            printf("Id(");
            StringV s = sym_table.get_name(e->t.id);
            printf("%.*s", s.length, s.string);
            printf(")");
        } break;
        case EXPRESSION_CONST: {
            printf("Const(");
            Token t = e->t;
            printf("%.*s", t.length, SOURCE.string + t.line_start + t.offset);
            printf(")");
        } break;
        case EXPRESSION_UNIT: {
            printf("Unit(");
            print_expression_tree(e->lhs);
            printf(")");
        } break;
    }
}

void print_decl_tree(Declaration& d) {
    printf("Declaration(");
    printf("%s, IdList(", TTR[d.type]);
    StringV name = sym_table.get_name(d.tokens[0].id);
    printf("%.*s", name.length, name.string);
    for (int j = 1; j < d.tokens.size; ++j) {
        name = sym_table.get_name(d.tokens[j].id);
        printf(", %.*s", name.length, name.string);
    }
    printf("))");
}

void print_asgn_tree(Assignment& a) {
    printf("Assignment(");
    Token t = a.lhs;
    StringV s = sym_table.get_name(t.id);
    printf("%.*s, ", s.length, s.string);
    print_expression_tree(a.rhs);
    printf(")");
}

void print_tree(Function& fn) {
    printf("Function(");
    printf("%s, ", TTR[fn.return_type]);
    Token t = fn.func_name;
    StringV s = sym_table.get_name(t.id);
    printf("%.*s)\n", s.length, s.string);

    size_t indent = 1;
    size_t depth = 1;
    printf("  Declarations(");
    for (int i = 0; i < fn.decls.size; ++i) {
        print_decl_tree(fn.decls[i]);
        if (i < fn.decls.size - 1) {
            ++depth;
            printf(",\n    Declarations(");
        }
    }
    while (depth-- > 0) printf(")");
    puts("");

    indent = 1;
    depth = 1;
    printf("  Assignments(");
    for (int i = 0; i < fn.assignments.size; ++i) {
        print_asgn_tree(fn.assignments[i]);
        if (i < fn.assignments.size - 1) {
            ++depth;
            printf(",\n");
            ++indent;
            for (int j = 0; j < indent; ++j) printf("  ");
            printf("Assignments(");
        }
    }
    while (depth-- > 0) printf(")");
    puts("");

    printf("  Return(");
    t = fn.return_value;
    s = sym_table.get_name(t.id);
    printf("%.*s", s.length, s.string);
    printf(")");

    puts("");
}
