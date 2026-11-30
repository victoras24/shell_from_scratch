#ifndef DISPATCH_H
#define DISPATCH_H

typedef struct
{
  char **buffer;
  int count;
  int max_matches;
} suggestion;

int dispatch(char **arguments);
const char *get_autocompleted_command_name(char *input, int *input_len);
suggestion get_autocomplete_suggestions(char *input, int *input_len);
const char *get_executables(char *input, int *input_len);

#endif // DISPATCH_H