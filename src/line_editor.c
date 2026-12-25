#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "line_editor.h"
#include "dispatch.h"
#include <dirent.h>

#define BELL "\x07"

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

int line_editor(char *buff, int *count, int input_size)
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

      if (last_string.name != NULL)
      {
        char *cp_path = get_completer_path(buff);
        if (cp_path != NULL)
        {
          char *output = get_completer_output(cp_path, buff, last_string.name);
          if (output != NULL)
          {
            for (size_t i = 0; i < strlen(output); i++, (*count)++)
            {
              buff[*count] = output[i];
              printf("%c", buff[*count]);
            }
            buff[(*count)++] = ' ';
            printf("%c", ' ');
            break;
          }
          else
          {
            printf(BELL);
            break;
          }
        }
        else
        {
          printf(BELL);
        }
      }

      if (last_string.name == NULL)
      {

        suggestions sg = get_autocomplete_suggestions(buff, count);

        switch (sg.count)
        {
        case 0:
        {
          printf(BELL);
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
              printf(BELL);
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
        file_st file_structure = get_file_completion(last_string.name);

        switch (file_structure.count)
        {
        case 0:
        {
          printf(BELL);
          break;
        }
        case 1:
        {
          if (file_structure.name == NULL)
          {
            printf(BELL);
            break;
          };
          int remainder = strlen(file_structure.name) - last_string.len;
          for (int i = 0; i < remainder; i++, (*count)++)
          {
            buff[*count] = file_structure.name[last_string.len + i];
            printf("%c", buff[*count]);
          }
          if (file_structure.type != DT_DIR)
          {
            buff[(*count)++] = ' ';
            printf("%c", ' ');
          }
          break;
        }
        default:
          if (prev_key == TAB)
          {
            printf("%c", '\n');
            for (int i = 0; file_structure.buffer[i] != NULL; i++)
            {
              if (i > 0)
                printf("  %s", file_structure.buffer[i]);
              else
                printf("%s", file_structure.buffer[i]);
            }
            buff[*count] = '\0';
            printf("\n%s%s", "$ ", buff);
            break;
          }
          else
          {
            int lon_pref = suggestions_longest_prefix_len_test(file_structure);
            if (lon_pref == last_string.len)
              printf(BELL);
            else
            {
              int remainder = lon_pref - last_string.len;
              for (int i = 0; i < remainder; i++, (last_string.len)++)
              {
                buff[*count] = file_structure.buffer[0][last_string.len];
                printf("%c", buff[*count]);
                (*count)++;
              }
            }
          }
        }
        break;
      }
    }
    default:
      if (*count >= (input_size - 1))
        break;
      buff[(*count)++] = c;
      printf("%c", c);
      break;
    }
    prev_key = c;
  }

  return -1;
}