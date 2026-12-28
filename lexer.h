#include "token.h"
#include "node.h"
#include "regex.cpp"

struct SChild;
struct State;

struct State {
    da<SChild> children;
    TokenKind accepts = TOKEN_ERROR;
};

struct SChild {
    u128 chars = u128(0);
    size_t next = 0;
};

struct Token {
    TokenKind kind;
    size_t line_number, line_start, offset;
    union {
        size_t id;        // as an index into sym_table for IDs
        size_t length;    // for integers and doubles to store total len
    };
};

struct SymTable {
    da<StringV>              itos;
    HashMap<StringV, size_t> stoi;

    size_t register_name(const StringV& name) {
        if (!stoi.has_key(name)) {
            stoi.add(name, itos.size);
            itos.append(name);
        }
        return stoi[name];
    }

    StringV get_name(size_t idx) {
        return itos[idx];
    }
};

SymTable sym_table;


class Lexer {
    const StringV source;
    da<State> dfa;
    size_t err_cnt = 0;

    size_t line = 1;
    size_t line_start = 0;
    size_t column = 0;

    size_t idx = 0;

public:
    Lexer(StringV source)
        : source(source)
    {
        initialize_dfa();
    }

    ~Lexer() {
        dfa.destroy();
    }

    size_t get_error_count() {
        return err_cnt;
    }

    Token get_next_token() {
        while (idx < source.length && isspace(source[idx])) {
            if (source[idx] == '\n') {
                line += 1;
                line_start = idx + 1;
                column = -1;
            }
            ++idx; ++column;
        }

        if (idx == source.length) {
            return (Token) {
                TOKEN_EOF, line, line_start, column, 0
            };
        }

        size_t start_idx = idx;
        size_t start_column = column;

        size_t state = consume();
        TokenKind acc = dfa[state].accepts;

        if (
            (acc == TOKEN_INTEGER || acc == TOKEN_REAL) && isdigit(source[idx])
        ) {
            report_error("illegal numeric suffix", start_idx - start_column);
            while (isdigit(source[idx])) ++idx;
            err_cnt += 1;
            return (Token) {
                TOKEN_ERROR, line, line_start, start_idx - start_column, idx - start_idx
            };
        }

        if (
            (acc == TOKEN_INTEGER || acc == TOKEN_REAL) && isalpha(source[idx])
        ) {
            report_error("bad number", start_idx - start_column);
            consume();
            err_cnt += 1;
            return (Token) {
                TOKEN_ERROR, line, line_start, start_idx - start_column, idx - start_idx
            };
        }

        size_t id = idx - start_idx;
        if (acc == TOKEN_ID) {
            StringV name = { source.string + start_idx, idx - start_idx };
            id = sym_table.register_name(name);
        }

        if (acc != TOKEN_ERROR) {
            return (Token) {
                acc, line, line_start, start_idx - line_start, id
            };
        }

        report_error("unexpected character", start_idx - start_column);
        idx += 1;
        column += 1;
        err_cnt += 1;
        return (Token) {
            TOKEN_ERROR, line, line_start, start_idx - start_column, idx - start_idx
        };
    }

    size_t consume() {
        size_t state = 0;
        bool transitioned = true;
        while (transitioned) {
            transitioned = false;
            for (size_t i = 0; i < dfa[state].children.size; ++i) {
                if (dfa[state].children[i].chars & (u128(1) << source[idx])) {
                    state = dfa[state].children[i].next;
                    idx += 1;
                    column += 1;
                    transitioned = true;
                    break;
                }
            }
        }
        return state;
    }

    void report_error(const char* message, size_t line_beginning) {
        size_t line_end = idx;
        while (source[line_end] != '\n' && source[line_end] != 0) ++line_end;
        printf("ERROR (%zu,%zu): %s\n", line, column, message);
        blame_range(line_beginning, line_end, idx, idx + 1);
    }

private:

    void gather_nfa_info(
            Node* root,
            HashMap<Node*, size_t>& states_hm,      da<Node*>&  states_da,
            HashMap<u128, bool>&    transitions_hm, da<u128>&   transitions_da,
            HashMap<size_t, bool>&  accept_hm,      da<size_t>& accept_da
        ) {
        if (root == NULL) return;

        states_hm.add(root, states_da.size);
        states_da.append(root);

        if (root->accepts != TOKEN_ERROR) {
            accept_hm.add(states_da.size - 1, true);
            accept_da.append(states_da.size - 1);
        }

        for (size_t i = 0; i < root->children.size; ++i) {
            u128 chars = root->children[i].chars;
            Node* next = root->children[i].next;

            if (chars != 0 && !transitions_hm.has_key(chars)) {
                transitions_hm.add(chars, true);
                transitions_da.append(chars);
            }

            if (!states_hm.has_key(next))
                gather_nfa_info(next, states_hm, states_da, transitions_hm, transitions_da, accept_hm, accept_da);
        }
    }

    v_states ECLOSE(da<State>& nfa, size_t idx) {
        da<size_t> indices_to_check;
        indices_to_check.append(idx);
        v_states res;
        res.toggle_on(idx);

        for (size_t i = 0; i < indices_to_check.size; ++i) {
            size_t idx_ = indices_to_check[i];
            for (size_t j = 0; j < nfa[idx_].children.size; ++j) {
                SChild c = nfa[idx_].children[j];
                if (c.chars == u128(0) && !res.is_on(c.next)) {
                    res.toggle_on(c.next);
                    indices_to_check.append(c.next);
                }
            }
        }

        return res;
    }

    v_states transition(da<State>& nfa, da<v_states>& eclosures, v_states states, u128 chars) {
        v_states first;

        for (size_t i = 0; i < nfa.size; ++i) {
            if (!states.is_on(i)) continue;

            for (size_t j = 0; j < nfa[i].children.size; ++j) {
                if (chars == (chars & nfa[i].children[j].chars)) {
                    first.or_eqs(eclosures[nfa[i].children[j].next]);
                }
            }
        }

        return first;
    }

    void initialize_dfa() {

        if (dfa.size != 0) return;

        HashMap<Node*, size_t> states_hm;
        da<Node*>              states_da;
        HashMap<u128, bool>    transitions_hm;
        da<u128>               transitions_da;
        HashMap<size_t, bool>  accept_hm;
        da<size_t>             accept_da;

        Node* root = get_nfa_graph();

        #ifndef NO_MID_INFO
        printf("GATHERING NFA INFO... ");
        #endif
        gather_nfa_info(root,
            states_hm, states_da,
            transitions_hm, transitions_da,
            accept_hm, accept_da
        );
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        v_states accepting_states;
        for (size_t i = 0; i < accept_da.size; ++i)
            accepting_states.toggle_on(accept_da[i]);

        #ifndef NO_MID_INFO
        printf("FLATTENING INITIAL NFA... ");
        #endif
        da<State> nfa;
        for (size_t i = 0; i < states_da.size; ++i) {
            State s;
            for (size_t j = 0; j < states_da[i]->children.size; ++j)
                s.children.append({states_da[i]->children[j].chars, states_hm[states_da[i]->children[j].next]});
            s.accepts = states_da[i]->accepts;
            nfa.append(s);
        }
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        // puts("PRINTING INITIAL NFA:");
        // print_automaton(nfa);

        #ifndef NO_MID_INFO
        printf("CALCULATING ECLOSURES... ");
        #endif
        da<v_states> eclosures;
        for (size_t i = 0; i < nfa.size; ++i)
            eclosures.append(ECLOSE(nfa, i));
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        #ifndef NO_MID_INFO
        printf("DEDUPLICATING TRANSITIONS... ");
        #endif
        bool any_changes = true;
        while (any_changes) {
            any_changes = false;
            for (size_t i = 0; i < transitions_da.size; ++i) {
                for (size_t j = 0; j < i; ++j) {
                    u128 common = transitions_da[i] & transitions_da[j];
                    if (transitions_da[i] == transitions_da[j]) {
                        transitions_da.remove(i);
                        any_changes = true;
                    } else if (transitions_da[j] == common) {
                        transitions_da[i] &= ~transitions_da[j];
                        any_changes = true;
                    } else if (transitions_da[i] == common) {
                        transitions_da[j] &= ~transitions_da[i];
                        any_changes = true;
                    } else if (common != 0) {
                        transitions_da[i] &= ~common;
                        transitions_da[j] &= ~common;
                        if (!transitions_hm.has_key(common)) {
                            transitions_da.append(common);
                            transitions_hm.add(common, true);
                            any_changes = true;
                        }
                    }
                }
            }
        }
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        #ifndef NO_MID_INFO
        printf("CONSTRUCTING SUBSETS... ");
        #endif
        HashMap<v_states, size_t> forward;
        da<v_states> dfa;
        da<State>& dfa_states = this->dfa;
        dfa.append(eclosures[0]);
        dfa_states.append((State) {0});
        for (size_t i = 0; i < dfa.size; ++i) {
            da<SChild> tmp;
            for (size_t j = 0; j < transitions_da.size; ++j) {
                v_states t = transition(nfa, eclosures, dfa[i], transitions_da[j]);
                if (t.is_empty()) continue;
                if (!forward.has_key(t)) {
                    forward.add(t, dfa.size);
                    dfa.append(t);
                    dfa_states.append((State) {0});
                }

                dfa_states[i].children.append({transitions_da[j], forward[t]});
            }
        }
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        #ifndef NO_MID_INFO
        printf("RESTORING ACCEPTING STATES... ");
        #endif
        for (size_t i = 0; i < dfa_states.size; ++i) {
            v_states inters = dfa[i].intersection(accepting_states);
            if (!inters.is_empty()) {
                for (size_t j = 0; j < nfa.size; ++j) {
                    if (!dfa[i].is_on(j)) continue;
                    if (nfa[j].accepts != 0) {
                        dfa_states[i].accepts = nfa[j].accepts;
                    }
                }
            }
        }
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif

        states_da.destroy();
        transitions_da.destroy();
        accept_da.destroy();
        nfa.destroy();
        eclosures.destroy();
        dfa.destroy();
    }

};

void print_token(Token& t) {
    printf("%s\t%d,%d\t|\t", TTT[t.kind], t.line_number, t.offset + 1);
    switch (t.kind) {
        case TOKEN_ID: {
            const StringV& name = sym_table.get_name(t.id);
            printf("%.*s", name.length, name.string);
        } break;
        case TOKEN_INTEGER:
        case TOKEN_REAL: {
            printf("%.*s", t.length, SOURCE.string + t.line_start + t.offset);
        } break;
        default:            printf("%s", TTR[t.kind]); break;
    }
    puts("");
}

void blame_token(Token t) {
    size_t line_end = t.line_start;
    while (SOURCE[line_end] != '\n' && SOURCE[line_end] != '\0') ++line_end;
    size_t length = t.length;
    if (t.kind == TOKEN_ID) length = sym_table.get_name(t.id).length;
    size_t start = t.line_start + t.offset;
    blame_range(t.line_start, line_end, start, start + length);
}
