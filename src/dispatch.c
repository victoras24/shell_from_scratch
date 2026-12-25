#include "dispatch.h"
#include "file_descriptor.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <dirent.h>

static void builtin_type(char **arguments);
static void builtin_echo(char **arguments);
static void builtin_exit(char **arguments);
static void builtin_pwd(char **arguments);
static void builtin_cd(char **arguments);
static void builtin_complete(char **arguments);

#define BUILTIN_COMMAND_COUNT 6
#define SEPERATOR ":"

typedef struct
{
  char *cp;
  char *cp_cmd;
} cp_entry;

static cp_entry *cp_buffer = {0};
static int cp_count = 0;

struct builtin_command
{
  const char *name;
  void (*function)(char **arguments);
  int is_exit;
};

static struct builtin_command builtin_commands[BUILTIN_COMMAND_COUNT] = {
    {"type", builtin_type, 0},
    {"echo", builtin_echo, 0},
    {"exit", builtin_exit, 1},
    {"pwd", builtin_pwd, 0},
    {"cd", builtin_cd, 0},
    {"complete", builtin_complete, 0},
};

static int compare_alphabetical(const void *a, const void *b)
{
  const char *x = *(const char **)a;
  const char *y = *(const char **)b;

  return strcmp(x, y);
};

static void dedup_suggestions(suggestions *sg)
{
  int keep = 1;
  for (int i = 1; i < sg->count; i++)
  {
    if (strcmp(sg->buffer[i], sg->buffer[keep - 1]) == 0)
    {
      free(sg->buffer[i]);
    }
    else
    {
      sg->buffer[keep++] = sg->buffer[i];
    }
  }
  sg->count = keep;
  sg->buffer[keep] = NULL;
};

int suggestions_longest_prefix_len(suggestions sg)
{
  int char_i = 0;
  if (sg.count == 0)
    return 0;
  // because of qsort just compare first and last match, all the between have the same prefix
  while (sg.buffer[0][char_i] != '\0' && sg.buffer[sg.count - 1][char_i] != '\0')
  {
    if (sg.buffer[0][char_i] == sg.buffer[sg.count - 1][char_i])
      char_i++;
    else
      return char_i;
  }
  return char_i;
}

int suggestions_longest_prefix_len_test(file_st sg)
{
  int char_i = 0;
  if (sg.count == 0)
    return 0;
  // because of qsort just compare first and last match, all the between have the same prefix
  while (sg.buffer[0][char_i] != '\0' && sg.buffer[sg.count - 1][char_i] != '\0')
  {
    if (sg.buffer[0][char_i] == sg.buffer[sg.count - 1][char_i])
      char_i++;
    else
      return char_i;
  }
  return char_i;
}

file_st get_file_completion(char *input)
{
  file_st file_structure = {0};
  int max_matches = 69;
  file_structure.buffer = malloc(max_matches * sizeof(char *));
  file_structure.count = 0;
  char *pLastSlash = strrchr(input, '/');
  char *input_filename = pLastSlash ? pLastSlash + 1 : input;
  if (pLastSlash)
  {
    *pLastSlash = '\0'; // now the input is just the path without the filename
  }

  DIR *directory = opendir(pLastSlash ? input : ".");

  if (!directory)
  {
    perror("opendir");
    return file_structure;
  }

  struct dirent *entry = {0};

  while ((entry = readdir(directory)) != NULL)
  {
    int entry_len = strlen(entry->d_name);
    if (strcmp(".", entry->d_name) == 0 || strcmp("..", entry->d_name) == 0)
    {
      continue;
    }

    if (strncmp(input_filename, entry->d_name, strlen(input_filename)) == 0)
    {
      if (entry->d_type == DT_DIR)
      {
        entry->d_name[entry_len] = '/';
        entry->d_name[entry_len + 1] = '\0';
      }
      if (pLastSlash)
      {
        int i = 0;
        file_structure.name = input;
        file_structure.type = entry->d_type;
        *pLastSlash = '/'; // back to slash
        for (; i < (int)strlen(entry->d_name); i++)
        {
          pLastSlash[i + 1] = entry->d_name[i];
        }
        pLastSlash[i + 1] = '\0';
      }
      else
      {
        file_structure.name = strdup(entry->d_name);
        file_structure.type = entry->d_type;
      }
      file_structure.buffer[file_structure.count++] = strdup(entry->d_name);
    }
  }
  qsort(file_structure.buffer, file_structure.count, sizeof(char *), compare_alphabetical);
  return file_structure;
}

char *get_completer_path(char *cmd)
{
  if (cp_buffer != NULL && cp_count != 0)
  {

    char *space_found = strchr(cmd, ' ');
    int cp_len = space_found - cmd;
    for (int i = 0; i < cp_count; i++)
    {
      if (strncmp(cp_buffer[i].cp_cmd, cmd, cp_len) == 0)
        return cp_buffer[i].cp;
    }
  }
  return NULL;
}

int replace_spaces_with_null_terminators(char **string)
{
  int count = 0;
  for (size_t i = 0; i < strlen(*string); i++)
  {
    if ((*string)[i] == ' ')
    {
      (*string)[i] = '\0';
      count++;
    }
  }
  return count;
};

char *get_completer_output(char *path, char *buff, char *last_string)
{
  char *store_buff = malloc(1024);
  int status = 0;
  pid_t wait_pid = 0;
  int space_count = replace_spaces_with_null_terminators(&buff);
  char *argv2;

  char *argv1 = buff;
  if (space_count > 1)
    argv2 = buff + sizeof(buff);
  char *argv3 = last_string;

  FILE *tmp = tmpfile();
  if (!tmp)
  {
    perror("tmpfile");
    return NULL;
  }

  fflush(stdout);
  pid_t pid = fork();
  if (pid == -1)
  {
    perror("fork");
    fclose(tmp);
    return NULL;
  }

  switch (pid)
  {
  case -1:
    perror("fork failed");
    break;
  case 0:
    dup2(fileno(tmp), STDOUT_FILENO);
    execl(path, argv1, argv3, argv2, NULL);
  default:
    wait_pid = waitpid(pid, &status, 0);
    if (wait_pid == -1)
    {
      perror("waitpid failed");
      return NULL;
    }

    if (fseek(tmp, 0L, SEEK_SET) != 0) // set file indicator at the beginning
    {
      perror("fseek");
      break;
    }

    size_t bytes_read = fread(store_buff, 1, sizeof(store_buff) - 1, tmp);
    if (bytes_read == 0)
      return NULL;

    if (strcmp(last_string, "") == 0)
    {
      if (store_buff[bytes_read - 1] == '\n')
        store_buff[bytes_read - 1] = '\0';
      fclose(tmp);
      return store_buff;
    }
    else
    {
      if (strncmp(last_string, store_buff, strlen(last_string)) == 0)
      {
        for (size_t i = 0; i < strlen(last_string); i++)
        {
          store_buff[i] = '\0';
        }
        return store_buff;
      }
    }
  }
  return NULL;
};

suggestions get_autocomplete_suggestions(char *input, int *input_len)
{
  suggestions sg = {0};
  int max_matches = 69;
  sg.buffer = malloc(max_matches * sizeof(char *));
  sg.count = 0;
  const char *path = getenv("PATH");
  char *path_cp = strdup(path);
  char *save_ptr = NULL;
  char *next_directory = strtok_r(path_cp, SEPERATOR, &save_ptr); // i hate strtok, do it from scratch

  while (next_directory)
  {
    DIR *directory = opendir(next_directory);
    if (directory == NULL)
    {
      next_directory = strtok_r(NULL, SEPERATOR, &save_ptr);
      continue;
    }

    struct dirent *entry = {0};

    while ((entry = readdir(directory)) != NULL)
    {
      if (sg.count == max_matches - 1)
      {
        sg.buffer[sg.count] = NULL;
      }
      else if (strncmp(input, entry->d_name, *input_len) == 0)
      {
        sg.buffer[sg.count++] = strdup(entry->d_name);
      }
    }

    next_directory = strtok_r(NULL, SEPERATOR, &save_ptr);
    closedir(directory);
  };

  for (int i = 0; i < BUILTIN_COMMAND_COUNT; i++)
  {
    if (strncmp(input, builtin_commands[i].name, *input_len) == 0 && sg.count < max_matches - 1)
    {
      sg.buffer[sg.count++] = strdup(builtin_commands[i].name);
    }
  }

  free(path_cp);
  qsort(sg.buffer, sg.count, sizeof(char *), compare_alphabetical);

  if (sg.count > 0)
    dedup_suggestions(&sg);

  return sg;
};

static const struct builtin_command *get_builtin_command(char *command)
{
  for (int i = 0; i < BUILTIN_COMMAND_COUNT;
       i++)
  {
    if (strcmp(command, builtin_commands[i].name) == 0)
      return &builtin_commands[i];
  }
  return NULL;
}

void free_suggestions(suggestions *sg)
{
  for (int i = 0; i < sg->count; i++)
  {
    free(sg->buffer[i]);
  }
  free(sg->buffer);
};

static char *get_executable_path(char *command)
{
  const char *path = getenv("PATH");
  char *path_cp = strdup(path);
  char *save_ptr = NULL;
  char *next_directory = strtok_r(path_cp, SEPERATOR, &save_ptr);
  char executable_directory[PATH_MAX];

  while (next_directory)
  {
    snprintf(executable_directory, sizeof(executable_directory), "%s/%s",
             next_directory, command);
    if (access(executable_directory, X_OK) == 0)
    {
      free(path_cp);
      return strdup(executable_directory);
    }
    next_directory = strtok_r(NULL, SEPERATOR, &save_ptr);
  };

  free(path_cp);
  return NULL;
};

static void builtin_type(char **arguments)
{
  for (int i = 1; arguments[i] != NULL; i++)
  {
    char *command = arguments[i];
    if (get_builtin_command(command))
    {
      printf("%s is a shell builtin\n", command);
    }
    else
    {
      char *executable_path = get_executable_path(command);
      if (executable_path != NULL)
        printf("%s is %s\n", command, executable_path);
      else
      {
        printf("%s: not found\n", command);
        break;
      }
      free(executable_path);
    }
  };
}

static void builtin_echo(char **arguments)
{
  for (int i = 1; arguments[i] != NULL; i++)
  {
    if (arguments[i + 1] != NULL)
      printf("%s ", arguments[i]);
    else
      printf("%s", arguments[i]);
  }
  printf("%s", "\n");
}

static void builtin_exit(char **arguments) { (void)arguments; }

static void builtin_pwd(char **arguments)
{
  (void)arguments;
  char cwd[PATH_MAX];
  if (getcwd(cwd, sizeof(cwd)) != NULL)
    printf("%s\n", cwd);
  else
    perror("getcwd() error");
}

static void builtin_cd(char **arguments)
{
  const char *home_dir = getenv("HOME");
  const char *last_dir = getenv("OLDPWD");
  const char *path = arguments[1];

  if (path == NULL || (strcmp(path, "~") == 0))
    chdir(home_dir);
  else
  {
    if (strcmp(path, "-") == 0)
      chdir(last_dir);
    else
    {
      if (chdir(path) == -1)
        printf("cd: %s: No such file or directory\n", path);
    }
  }
}

static void builtin_complete(char **arguments)
{
  if (strcmp(arguments[1], "-p") == 0 && cp_buffer != NULL)
  {
    int found = 0;
    for (int i = 0; i < cp_count; i++)
    {
      if (strcmp(arguments[2], cp_buffer[i].cp_cmd) == 0)
      {
        printf("complete -C '%s' %s\n", cp_buffer[i].cp, cp_buffer[i].cp_cmd);
        found = 1;
        break;
      }
    }

    if (found == 0)
      printf("complete: %s: no completion specification\n", arguments[2]);
  }

  if (strcmp(arguments[1], "-p") == 0 && cp_buffer == NULL)
  {
    printf("complete: %s: no completion specification\n", arguments[2]);
    return;
  }

  if (strcmp(arguments[1], "-C") == 0)
  {
    if (cp_buffer == NULL)
    {
      cp_buffer = malloc(1024);
    }

    cp_buffer[cp_count].cp = strdup(arguments[2]);
    cp_buffer[cp_count].cp_cmd = strdup(arguments[3]);
    (cp_count)++;
  }
}

static void execute_path(char **arguments)
{
  pid_t pid = 0;
  int wait_pid_log_number;
  char *executable_path;
  char *command = arguments[0];

  executable_path = get_executable_path(command);

  if (executable_path != NULL)
  {
    pid = fork();

    switch (pid)
    {
    case -1:
    {
      perror("fork");
      break;
    }
    case 0:
    {
      if (execv(executable_path, arguments) == -1)
      {
        perror(command);
        exit(EXIT_FAILURE);
      }
      break;
    }
    default:
    {
      pid_t waited_pid = waitpid(pid, &wait_pid_log_number, 0);
      if (waited_pid == -1)
        perror("waitpid failed");
      break;
    }
    }
  }
  else
  {
    printf("%s: command not found\n", command);
  }
  free(executable_path);
}

void free_cp_buffer()
{
  if (cp_buffer == NULL)
    return;

  for (int i = 0; i < cp_count; i++)
  {
    free(cp_buffer[i].cp);
    free(cp_buffer[i].cp_cmd);
  }

  free(cp_buffer);
  cp_buffer = NULL;
}

int dispatch(char **arguments)
{
  char *command = arguments[0];
  FileDescriptor fd_struct = redirect_file_descriptor(arguments);
  const struct builtin_command *builtin_command = get_builtin_command(command);
  if (builtin_command != NULL)
  {
    builtin_command->function(arguments);
    fflush(stdout);
    dup2(fd_struct.stdout_backup_fd, STDOUT_FILENO);
    close(fd_struct.stdout_backup_fd);
    return builtin_command->is_exit;
  }
  else
  {
    execute_path(arguments);
    fflush(stdout);
    dup2(fd_struct.stdout_backup_fd, STDOUT_FILENO);
    close(fd_struct.stdout_backup_fd);
    return 0;
  }
};
