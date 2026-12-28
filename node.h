struct Child;
struct Node;

struct Node {
    da<Child> children;
    TokenKind accepts = TOKEN_ERROR;
};

struct Child {
    u128 chars;
    Node* next;
};

Node* new_node(void) {
    return (Node*) calloc(1, sizeof(Node));
}
