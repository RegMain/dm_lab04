#pragma once

enum TRIE_ERROR {
  TRIE_OK = 0,
  TRIE_ERROR_NULL_ARGUMENT = 1,
  TRIE_ERROR_NO_MEMORY = 2,
  TRIE_ERROR_WRONG_CHARACTER = 201,
  TRIE_ERROR_NOT_FOUND = 202
};

typedef struct trie {
    double value;
    int has_value;
    struct trie* next[26];
} trie;

int trie_create(trie **tree, int has_value, double value);

int trie_set(trie *tree, char *variable, double value);

int trie_get(trie *tree, char *variable, double *value);

void trie_delete(trie *tree);
