enum NameKind {
    NAME_FUNCTION,
    NAME_VARIABLE,
};

struct NameInfo {
    NameKind kind;
    Type type;
    Token decl_pos;
    bool used = false;
    bool initialized = false;
};

struct TypeChecker {
    size_t err_count = 0;

    void check(Function& fn) {
        HashMap<size_t, NameInfo> names; // sym_table entry to NameInfo

        Token id = fn.func_name;
        names.add(id.id, (NameInfo) {
            .kind = NAME_FUNCTION,
            .type = fn.return_type,
            .decl_pos = fn.func_name,
            .used = true,
            .initialized = true,
        });

        for (int i = 0; i < fn.decls.size; ++i) {
            Declaration &d = fn.decls[i];
            for (int j = 0; j < d.tokens.size; ++j) {
                Token t = d.tokens[j];
                if (names.has_key(t.id)) {
                    ++err_count;
                    printf("ERROR (%d,%d): redeclaration of a variable\n", t.line_number, t.offset + 1);
                    blame_token(t);
                    t = names[t.id].decl_pos;
                    printf("NOTE (%d,%d): first declared here\n", t.line_number, t.offset + 1);
                    blame_token(t);
                } else {
                    names.add(t.id, (NameInfo) {
                        .kind = NAME_VARIABLE,
                        .type = d.type,
                        .decl_pos = d.tokens[j],
                    });
                }
            }
        }

        for (int i = 0; i < fn.assignments.size; ++i) {
            Assignment &a = fn.assignments[i];

            Type expected_type = TYPE_INTEGER;
            Token t = a.lhs;
            if (!names.has_key(t.id)) {
                ++err_count;
                puts("ERROR: use of undeclared variable");
                blame_token(a.lhs);
            } else {
                expected_type = names[t.id].type;
            }

            Type typ = typecheck_expression(a.rhs, names);
            if (typ != expected_type) {
                ++err_count;
                printf("ERROR: cannot assign a value of type '%s' to a variable of type '%s'\n",
                        TTR[typ], TTR[expected_type]);

                size_t idx = t.line_start + t.offset;
                while (SOURCE[idx] != '=') ++idx;
                Token tmp = { TOKEN_ASSIGN, t.line_number, t.line_start, idx - t.line_start, 1 };
                blame_token(tmp);

                printf("NOTE: declared here\n");

                blame_token(names[t.id].decl_pos);
            }

            if (names.has_key(t.id))
                names[t.id].initialized = true;
        }

        Token t = fn.return_value;
        if (!names.has_key(t.id)) {
            ++err_count;
            puts("ERROR: undeclared variable");
            blame_token(fn.return_value);
        } else if (names[t.id].type != fn.return_type) {
            ++err_count;
            puts("ERROR: function return type and variable type do not match");
            blame_token(fn.return_value);
        } else if (!names[t.id].initialized) {
            ++err_count;
            puts("ERROR: returning uninitialized variable");
            blame_token(fn.return_value);
        }
    }

    Type typecheck_expression(Expression* e, const HashMap<size_t, NameInfo>& info) {
        switch (e->kind) {
            case EXPRESSION_SUB:
            case EXPRESSION_ADD: {
                Type tl = typecheck_expression(e->lhs, info),
                     tr = typecheck_expression(e->rhs, info);
                if (tl != tr) {
                    ++err_count;
                    printf("ERROR: operation is not supported with operands of types %s and %s\n", TTR[tl], TTR[tr]);
                    blame_expression(e);
                }
                return tl;
            } break;
            case EXPRESSION_ITOD: {
                Type t = typecheck_expression(e->lhs, info);
                if (t != TYPE_INTEGER) {
                    ++err_count;
                    puts("ERROR: argument of itod must be an integer");
                    blame_expression(e);
                }
                return TYPE_DOUBLE;
            } break;
            case EXPRESSION_DTOI: {
                Type t = typecheck_expression(e->lhs, info);
                if (t != TYPE_DOUBLE) {
                    ++err_count;
                    printf("ERROR: argument of dtoi must be of type double (got %s)\n", TTR[t]);
                    blame_expression(e);
                }
                return TYPE_INTEGER;
            } break;
            case EXPRESSION_ID: {
                Token t = e->t;
                if (!info.has_key(t.id)) {
                    ++err_count;
                    puts("ERROR: use of undeclared variable");
                    blame_expression(e);
                    return TYPE_INTEGER;
                }
                NameInfo i = info[t.id];
                if (i.kind == NAME_FUNCTION) {
                    ++err_count;
                    puts("ERROR: cannot use function in expressions");
                    blame_expression(e);
                    puts("NOTE: declared here");
                    blame_token(i.decl_pos);
                    return TYPE_INTEGER;
                }
                if (!i.initialized) {
                    ++err_count;
                    puts("ERROR: using uninitialized variable");
                    blame_expression(e);
                }
                return i.type;
            } break;
            case EXPRESSION_CONST: {
                if (e->t.kind == TOKEN_INTEGER) return TYPE_INTEGER;
                else                            return TYPE_DOUBLE;
            } break;
            case EXPRESSION_UNIT: {
                return typecheck_expression(e->lhs, info);
            } break;
            default: return TYPE_INTEGER;
        }
    }
};

void print_backwards_expr(Expression* e) {
    switch (e->kind) {
        case EXPRESSION_ADD: {
            print_backwards_expr(e->lhs);
            print_backwards_expr(e->rhs);
            printf(" +");
        } break;
        case EXPRESSION_SUB: {
            print_backwards_expr(e->lhs);
            print_backwards_expr(e->rhs);
            printf(" -");
        } break;
        case EXPRESSION_ITOD: {
            print_backwards_expr(e->lhs);
            printf(" itod");
        } break;
        case EXPRESSION_DTOI: {
            print_backwards_expr(e->lhs);
            printf(" dtoi");
        } break;
        case EXPRESSION_ID: {
            StringV s = sym_table.get_name(e->t.id);
            printf(" %.*s", s.length, s.string);
        } break;
        case EXPRESSION_CONST: {
            Token t = e->t;
            printf(" %.*s", t.length, SOURCE.string + t.line_start + t.offset);
        } break;
        case EXPRESSION_UNIT: {
            print_backwards_expr(e->lhs);
        } break;
    }
}

void print_backwards(Function& fn) {
    Token t = fn.func_name;
    StringV s = sym_table.get_name(t.id);
    // printf("%.*s() ", s.length, s.string);
    // printf("%s\n", TTR[fn.return_type]);

    for (int i = 0; i < fn.decls.size; ++i) {
        auto& arr = fn.decls[i].tokens;
        // printf("  ");
        for (int j = 0; j < arr.size; ++j) {
            t = arr[j];
            s = sym_table.get_name(t.id);
            printf("  %.*s ", s.length, s.string);
            printf("%s\n", TTR[fn.decls[i].type]);
        }
    }

    for (int i = 0; i < fn.assignments.size; ++i) {
        t = fn.assignments[i].lhs;
        s = sym_table.get_name(t.id);
        printf("  %.*s", s.length, s.string);
        print_backwards_expr(fn.assignments[i].rhs);
        puts(" =");
    }

    t = fn.return_value;
    s = sym_table.get_name(t.id);
    printf("  %.*s ", s.length, s.string);
    puts("return\n");
}

