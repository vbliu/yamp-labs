struct ParseRes {
    Node* head = NULL;
    Node* tail = NULL;
    size_t end_idx = 0;
};

/*
 * S -> UNIT S | UNIT* S | UNIT+ S
 *      UNIT   | UNIT*   | UNIT+
 * UNIT -> ( GROUP ) | [ OR ] | CHAR
 * GROUP -> G_ELEM \| GROUP  |  G_ELEM
 * G_ELEM -> S
 * OR -> RANGE OR | CHAR OR
 * RANGE -> CHAR - CHAR
 */

ParseRes S(const char* str);
ParseRes UNIT(const char* str);
ParseRes GROUP(const char* str);
ParseRes GROUP_UNIT(const char* str);
ParseRes GROUP_SUBUNIT(const char* str);
ParseRes OR(const char* str);

ParseRes S(const char* str) {
    Node* n = new_node();
    Node* root = n;

    size_t idx = 0;
    while (str[idx] != 0) {
        ParseRes r = UNIT(str + idx);
        idx += r.end_idx;
        if (str[idx] == '*') {
            idx += 1;
            Node* nn = new_node();
            n->children.append({0, r.head});
            n->children.append({0, nn});
            r.tail->children.append({0, nn});
            nn->children.append({0, n});
            n = nn;
        } else if (str[idx] == '+') {
            idx += 1;
            n->children.append({0, r.head});
            n = r.tail;

            Node* nn = new_node();
            n->children.append({0, r.head});
            n->children.append({0, nn});
            r.tail->children.append({0, nn});
            nn->children.append({0, n});
            n = nn;
        } else {
            n->children.append({0, r.head});
            n = r.tail;
        }
    }

    return (ParseRes) { root, n, idx };
}

ParseRes UNIT(const char* str) {
    Node* n = new_node();
    ParseRes r;
    switch (str[0]) {
        case '(':
            r = GROUP(str + 1);
            r.end_idx += 1;
            if (str[r.end_idx] != ')') {
                printf("ERROR: expected ')', got %c\n", str[r.end_idx]);
                exit(1);
            }
            r.end_idx += 1;
            return r;

        case '[':
            r = OR(str + 1);
            r.end_idx += 1;
            if (str[r.end_idx] != ']') {
                printf("ERROR(%s:%d): expected ']', got %c\n", __FILE__, __LINE__, str[r.end_idx]);
                exit(1);
            }
            r.end_idx += 1;
            return r;

        default:
            Node* nn = new_node();
            n->children.append({u128( 1 ) << str[0], nn});
            return (ParseRes) { n, nn, 1 };
    }
}

ParseRes OR(const char* str) {
    Node* n = new_node();
    Node* nn = new_node();

    u128 chars = 0;
    size_t i = 0;
    for (; str[i] != 0 && str[i] != ']'; ++i) {
        if (str[i + 1] == '-' && str[i + 2] != 0 && str[i + 2] != ']') {
            for (size_t c = str[i]; c <= str[i + 2]; ++c)
                chars |= (u128( 1 ) << c);
            i += 2;
        } else {
            chars |= (u128( 1 ) << str[i]);
        }
    }

    n->children.append({chars, nn});

    return (ParseRes) { n, nn, i };
}

ParseRes GROUP(const char* str) {
    Node* beg = new_node();
    Node* end = new_node();

    size_t idx = 0;
    while (str[idx] != ')' && str[idx] != 0) {
        ParseRes r = GROUP_UNIT(str + idx);
        idx += r.end_idx;
        if (str[idx] == '|') idx += 1;

        beg->children.append({0, r.head});
        r.tail->children.append({0, end});
    }

    return (ParseRes) { beg, end, idx };
}

ParseRes GROUP_UNIT(const char* str) {
    Node* n = new_node();
    Node* root = n;

    size_t idx = 0;
    while (str[idx] != '|' && str[idx] != ')' && str[idx] != 0) {
        ParseRes r = GROUP_SUBUNIT(str + idx);
        idx += r.end_idx;
        if (str[idx] == '*') {
            idx += 1;
            Node* nn = new_node();
            n->children.append({0, r.head});
            n->children.append({0, nn});
            r.tail->children.append({0, nn});
            nn->children.append({0, n});
            n = nn;
        } else if (str[idx] == '+') {
            idx += 1;
            n->children.append({0, r.head});
            n = r.tail;

            Node* nn = new_node();
            n->children.append({0, r.head});
            n->children.append({0, nn});
            r.tail->children.append({0, nn});
            nn->children.append({0, n});
            n = nn;
        } else {
            n->children.append({0, r.head});
            n = r.tail;
        }
    }

    return (ParseRes) { root, n, idx };
}

ParseRes GROUP_SUBUNIT(const char* str) {
    Node* n = new_node();
    ParseRes r;
    switch (str[0]) {
        case '(':
            printf("ERROR: groups inside groups are not supported");
            exit(1);

        case '[':
            r = OR(str + 1);
            r.end_idx += 1;
            if (str[r.end_idx] != ']') {
                printf("ERROR(%s:%d): expected ']', got %c\n", __FILE__, __LINE__, str[r.end_idx]);
                exit(1);
            }
            r.end_idx += 1;
            return r;

        default:
            Node* nn = new_node();
            n->children.append({u128( 1 ) << str[0], nn});
            return (ParseRes) { n, nn, 1 };
    }
}


Node* get_nfa_graph() {
    const u128 eof_char    = 0b1;
    Node* eof_node = new_node();
    eof_node->accepts = TOKEN_EOF;

    Node* res = new_node();

    res->children.append({eof_char, eof_node});

    #ifndef NO_MID_INFO
    puts("PROCESSING TOKEN REGEXES:");
    #endif
    for (size_t i = TOKEN_ID; i < TOKEN_COUNT; ++i) {
        #ifndef NO_MID_INFO
        printf("\t%s... ", TTT[i]);
        #endif
        // ParseRes r = S(token_info[i].str_regex);
        ParseRes r = S(TTREGEX[i]);
        r.tail->accepts = (TokenKind) i;
        res->children.append({0, r.head});
        #ifndef NO_MID_INFO
        puts("DONE");
        #endif
    }

    return res;
}
