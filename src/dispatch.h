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

#endif // DISPATCH_H