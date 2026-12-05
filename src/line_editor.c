#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "line_editor.h"
#include "dispatch.h"

enum action_key_ascii
{
  ENTER = 10,
  BACKSPACE = 127,
  CNTRL_D = 4,
  TAB = 9
};

typedef struct
{
  char *name;
  int len;
} string_v2;

static struct termios original_settings;
static struct termios raw_settings;

void save_original_settings()
{
  if (tcgetattr(STDIN_FILENO, &original_settings) == -1)
    perror("tcgetattr");
}

void enable_raw_mode()
{
  raw_settings = original_settings;
  raw_settings.c_lflag &= ~(ICANON | ECHO);
  if (tcsetattr(STDIN_FILENO, TCSANOW, &raw_settings) == -1)
    perror("tcsetattr");
};

void disable_raw_mode()
{
  if (tcsetattr(STDIN_FILENO, TCSANOW, &original_settings) == -1)
    perror("tcsetattr restore");
}

string_v2 get_last_string(char *buff, int *count)
{
  string_v2 string = {0};
  // get last space and the next ch is the last arg
  buff[*count] = '\0';
  string.name = strrchr((const char *)buff, ' ');
  if (string.name != NULL)
  {
    string.len = (int)strlen(string.name + 1);
    string.name++;
  }
  return string;
}

int is_directory(const char *path)
{
  printf("\npath: %s", path);
  struct stat st;
  if (stat(path, &st) != 0)
  {
    if (errno == ENOENT)
    {
      fprintf(stderr, "Not found: %s\n", path);
      return -1;
    }
    return S_ISDIR(st.st_mode); // return a non zero char if it's a directory
  }
}

int line_editor(char *buff, int *count, int size)
{
  char c = '\0';
  char prev_key = '\0';

  while (read(STDIN_FILENO, &c, 1) == 1)
  {
    switch (c)
    {
    case ENTER:
      buff[*count] = '\0';
      printf("%s", "\n");
      return *count;
    case BACKSPACE:
      if (*count == 0)
        break;
      printf("%c", '\b');
      printf("%c", ' ');
      printf("%c", '\b');
      (*count)--;
      break;
    case CNTRL_D:
      if (*count == 0)
        return -1;
      break;
    case TAB:
    {
      string_v2 last_string = get_last_string(buff, count);
      if (last_string.name == NULL)
      {

        suggestion sg = get_autocomplete_suggestions(buff, count);

        switch (sg.count)
        {
        case 0:
        {
          printf("\x07");
          break;
        }
        case 1:
        {
          int remainder = strlen(sg.buffer[0]) - *count;
          for (int i = 0; i < remainder; i++, (*count)++)
          {
            buff[*count] = sg.buffer[0][*count];
            printf("%c", buff[*count]);
          }
          buff[(*count)++] = ' ';
          printf("%c", ' ');
          break;
        }
        default:
          if (prev_key == TAB)
          {
            printf("%c", '\n');
            for (int i = 0; sg.buffer[i] != NULL; i++)
            {
              if (i > 0)
                printf("  %s", sg.buffer[i]);
              else
                printf("%s", sg.buffer[i]);
            }
            buff[*count] = '\0';
            printf("\n%s%s", "$ ", buff);
          }
          else
          {
            int lon_pref = suggestions_longest_prefix_len(sg);
            if (lon_pref == *count)
              printf("\x07");
            else
            {
              int remainder = lon_pref - *count;
              for (int i = 0; i < remainder; i++, (*count)++)
              {
                buff[*count] = sg.buffer[0][*count];
                printf("%c", buff[*count]);
              }
            }
          }
          break;
        }

        free_suggestions(&sg);
        break;
      }
      else
      {
        char *filename = get_filename_completion(last_string.name, &last_string.len);
        int remainder = strlen(filename) - last_string.len;
        for (int i = 0; i < remainder; i++, (*count)++)
        {
          buff[*count] = filename[last_string.len + i];
          printf("%c", buff[*count]);
        }
        buff[(*count)++] = ' ';
        printf("%c", ' ');
        break;
      }
    }
    default:
      if (*count >= (size - 1))
        break;
      buff[(*count)++] = c;
      printf("%c", c);
      break;
    }
    prev_key = c;
  }

  return -1;
}