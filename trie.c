#include "trie.h"
#include <stdlib.h>
#include <string.h>

int trie_create(trie **tree, int has_value, double value) {
    if (!tree) {
        return TRIE_ERROR_NULL_ARGUMENT;
    }

    trie *node = (trie *)malloc(sizeof(trie));
    if (!node) {
        return TRIE_ERROR_NO_MEMORY;
    }

    node->has_value = has_value;
    if (has_value) {
        node->value = value;
    }

    for (int i = 0; i < 26; ++i) {
        node->next[i] = NULL;
    }
    *tree = node;
    return TRIE_OK;
}

int trie_set(trie *tree, char *variable, double value) {
    if (!tree || !variable) {
        return TRIE_ERROR_NULL_ARGUMENT;
    }

    int code;
    int is_last = strlen(variable) == 0;
    if (is_last) {
        tree->has_value = 1;
        tree->value = value;
        return TRIE_OK;
    }

    if (variable[0] - 'a' < 0 || variable[0] - 'a' > 25) {
        return TRIE_ERROR_WRONG_CHARACTER;
    }

    if (tree->next[variable[0] - 'a']) {
        code = trie_set(tree->next[variable[0] - 'a'], variable + 1, value);
        return code;
    } else {
        trie *node;
        code = trie_create(&node, is_last, value);
        if (code) {
            return code;
        }
        tree->next[variable[0] - 'a'] = node;
        code = trie_set(tree->next[variable[0] - 'a'], variable + 1, value);
        return code;
    }
}

int trie_get(trie *tree, char *variable, double *value) {
    if (!tree || !variable || !value) {
        return TRIE_ERROR_NULL_ARGUMENT;
    }

    if (strlen(variable) == 0) {
        if (tree->has_value) {
            *value = tree->value;
            return TRIE_OK;
        } else {
            return TRIE_ERROR_NOT_FOUND;
        }
    }

    if (variable[0] - 'a' < 0 || variable[0] - 'a' > 25) {
        return TRIE_ERROR_WRONG_CHARACTER;
    }

    if (tree->next[variable[0] - 'a']) {
        int code = trie_get(tree->next[variable[0] - 'a'], variable + 1, value);
        return code;
    } else {
        return TRIE_ERROR_NOT_FOUND;
    }
}

void trie_delete(trie *tree) {
    if (!tree) return;
    for (int i = 0; i < 26; ++i) {
        trie_delete(tree->next[i]);
    }
    free(tree);
}
