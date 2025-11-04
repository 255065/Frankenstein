#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#define MAX_WORD_COUNT 15000
#define MAX_SUCCESSOR_COUNT (MAX_WORD_COUNT / 2)

char book[500000]; // Adjust size as needed

/// Array of tokens registered so far.
/// No duplicates are allowed.
char *tokens[MAX_WORD_COUNT];
/// `tokens`'s current size
size_t tokens_size = 0;

/// Array of successor tokens
/// One token can have many successor tokens. `succs[x]` corresponds to
/// `token[x]`'s successors.
/// We store directly tokens instead of token_ids, because we will directly
/// print them. If we wanted to delete the book, then it would make more sense
/// to store `token_id`s
char *succs[MAX_WORD_COUNT][MAX_SUCCESSOR_COUNT];
/// `succs`'s current size
size_t succs_sizes[MAX_WORD_COUNT];

void read_book_file() {
    FILE *f = fopen("Freankenstein.txt", "r");
    if (!f) {
        perror("Failed to open Freankenstein.txt");
        exit(EXIT_FAILURE);
    }
    size_t n = fread(book, 1, sizeof(book) - 1, f);
    book[n] = '\0';
    fclose(f);
}

/// Overwrites non-printable characters in `book` with a space.
/// Non-printable characters may lead to duplicates like
/// `"\xefthe" and "the"` even both print `the`.
void replace_non_printable_chars_with_space() {
  for (size_t i = 0; book[i] != '\0'; ++i) {
    unsigned char c = (unsigned char)book[i];
    if (c < 32 || c > 126) {
      book[i] = ' ';
    }
  }
}

/// Returns the id (index) of the token, creating it if necessary.
///
/// Returns token id if token exists in \c tokens, otherwise creates a new entry
/// in \c tokens and returns its token id.
///
/// \param token token to look up (or insert)
/// \return Index of `token` in \c tokens array
size_t token_id(char *token) {
  size_t id;
  for (id = 0; id < tokens_size; ++id) {
    if (strcmp(tokens[id], token) == 0) {
      return id;
    }
  }
  tokens[id] = token;
  ++tokens_size;
  return id;
}

/// Appends the token \c succ to the successors list of \c token.
void append_to_succs(char *token, char *succ) {
  size_t *next_empty_index_ptr = &succs_sizes[token_id(token)];

  if (*next_empty_index_ptr >= MAX_SUCCESSOR_COUNT) {
    printf("Successor array full.");
    exit(EXIT_FAILURE);
  }

  succs[token_id(token)][(*next_empty_index_ptr)++] = succ;
}

/// Creates tokens on \c book and fills \c tokens and \c succs using
/// the functions \c token_id and \c append_to_succs.
void tokenize_and_fill_succs(char *delimiters, char *str) {
  char *prev = NULL;
  char *tok = strtok(str, delimiters);
  while (tok != NULL) {
    /* register token (deduplicates by text) */
    token_id(tok);
    if (prev != NULL) {
      append_to_succs(prev, tok);
    }
    prev = tok;
    tok = strtok(NULL, delimiters);
  }
}

/// Returns last character of a string
char last_char(char *str) {
  size_t len = strlen(str);
  if (len == 0) return '\0';
  return str[len - 1];
}

/// Returns whether the token ends with `!`, `?` or `.`.
bool token_ends_a_sentence(char *token) {
  char c = last_char(token);
  return (c == '.' || c == '!' || c == '?');
}

/// Returns a random `token_id` that corresponds to a `token` that starts with a
/// capital letter.
/// Uses \c tokens and \c tokens_size.
size_t random_token_id_that_starts_a_sentence() {
  if (tokens_size == 0) {
    fprintf(stderr, "No tokens available\n");
    exit(EXIT_FAILURE);
  }

  /* Collect all tokens that start with an uppercase letter */
  size_t *candidates = malloc(tokens_size * sizeof(size_t));
  if (!candidates) {
    fprintf(stderr, "malloc failed\n");
    exit(EXIT_FAILURE);
  }
  size_t cnt = 0;
  for (size_t i = 0; i < tokens_size; ++i) {
    char *t = tokens[i];
    if (t[0] != '\0' && isupper((unsigned char)t[0])) {
      candidates[cnt++] = i;
    }
  }

  size_t chosen;
  if (cnt == 0) {
    /* fallback: pick any random token */
    chosen = (size_t)rand() % tokens_size;
  } else {
    chosen = candidates[(size_t)rand() % cnt];
  }
  free(candidates);
  return chosen;
}

/// Generates a random sentence using \c tokens, \c succs, and \c succs_sizes.
/// The sentence array will be filled up to \c sentence_size-1 characters using
/// random tokens until:
/// - a token is found where \c token_ends_a_sentence
/// - or more tokens cannot be concatenated to the \c sentence anymore.
/// Returns the filled sentence array.
///
/// @param sentence array what will be used for the sentence.
//
//                  Will be overwritten. Does not have to be initialized.
/// @param sentence_size
/// @return input sentence pointer
char *generate_sentence(char *sentence, size_t sentence_size) {
  size_t current_token_id = random_token_id_that_starts_a_sentence();
  char *token = tokens[current_token_id];

  sentence[0] = '\0';
  strcat(sentence, token);
  if (token_ends_a_sentence(token))
    return sentence;

  size_t sentence_len_next;
  do {
    size_t cur_tid = current_token_id;
    size_t succ_count = succs_sizes[cur_tid];
    if (succ_count == 0) break;

    size_t pick = (size_t)rand() % succ_count;
    char *next_tok = succs[cur_tid][pick];

    size_t cur_len = strlen(sentence);
    sentence_len_next = cur_len + 1 + strlen(next_tok);

    if (sentence_len_next >= sentence_size) break;

    strncat(sentence, " ", sentence_size - 1 - strlen(sentence));
    strncat(sentence, next_tok, sentence_size - 1 - strlen(sentence));

    current_token_id = token_id(next_tok);
    token = next_tok;

    if (token_ends_a_sentence(token))
      return sentence;

  } while (sentence_len_next < sentence_size - 1);
  return sentence;
}

int main() {
  read_book_file();
  replace_non_printable_chars_with_space();

  char *delimiters = " \n\r";
  tokenize_and_fill_succs(delimiters, book);

  char sentence[1000];
  srand(time(NULL)); // Be random each time we run the program

  do {
    generate_sentence(sentence, sizeof sentence);
  } while (last_char(sentence) != '?');
  puts(sentence);
  puts("");

  do {
    generate_sentence(sentence, sizeof sentence);
  } while (last_char(sentence) != '!');
  puts(sentence);
}
