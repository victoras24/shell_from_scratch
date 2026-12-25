#ifndef DISPATCH_H
#define DISPATCH_H

typedef struct
{
  char **buffer;
  int count;
} suggestions;

typedef struct
{
  char **buffer;
  int count;
  char *name;
  int type;
} file_st;

int dispatch(char **arguments);
suggestions get_autocomplete_suggestions(char *input, int *input_len);
void free_suggestions(suggestions *sg);
int suggestions_longest_prefix_len(suggestions sg);
int suggestions_longest_prefix_len_test(file_st sg);
file_st get_file_completion(char *input);
void free_cp_buffer();
char *get_completer_path(char *cmd);
char *get_completer_output(char *path, char *buff, char *last_string);

#endif // DISPATCH_H