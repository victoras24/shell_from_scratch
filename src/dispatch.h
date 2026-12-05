#ifndef DISPATCH_H
#define DISPATCH_H

typedef struct
{
  char **buffer;
  int count;
} suggestion;

int dispatch(char **arguments);
suggestion get_autocomplete_suggestions(char *input, int *input_len);
void free_suggestions(suggestion *sg);
int suggestions_longest_prefix_len(suggestion sg);
char *get_filename_completion(char *input, int *input_len);

#endif // DISPATCH_H