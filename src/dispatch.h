#ifndef DISPATCH_H
#define DISPATCH_H

typedef struct
{
  char **buffer;
  int count;
} suggestion;

typedef struct
{
  char *name;
  int type;
} file_st;

int dispatch(char **arguments);
suggestion get_autocomplete_suggestions(char *input, int *input_len);
void free_suggestions(suggestion *sg);
int suggestions_longest_prefix_len(suggestion sg);
file_st get_file_completion(char *input);

#endif // DISPATCH_H