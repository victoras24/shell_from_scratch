#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "line_editor.h"
#include "dispatch.h"

enum action_key_ascii
{
  ENTER = 10,
  BACKSPACE = 127,
  CNTRL_D = 4,
  TAB = 9
};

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
      const char *builtin_command_name = get_autocompleted_command_name(buff, count);
      const char *executable_command_name = get_executables(buff, count);
      suggestion sg = get_autocomplete_suggestions(buff, count);

      if (prev_key != TAB && (builtin_command_name == NULL || executable_command_name == NULL))
      {
        printf("\x07");
      }

      if (builtin_command_name != NULL)
      {
        int remainder = strlen(builtin_command_name) - *count;
        for (int i = 0; i < remainder; i++, (*count)++)
        {
          buff[*count] = builtin_command_name[*count];
          printf("%c", buff[*count]);
        }
        buff[*count] = ' ';
        (*count)++;
        printf("%c", ' ');
        prev_key = c;
        break;
      }

      if (executable_command_name != NULL && sg.count <= 1)
      {
        int remainder = strlen(executable_command_name) - *count;
        for (int i = 0; i < remainder; i++, (*count)++)
        {
          buff[*count] = executable_command_name[*count];
          printf("%c", buff[*count]);
        }
        buff[*count] = ' ';
        (*count)++;
        printf("%c", ' ');
        prev_key = c;
        break;
      }

      if (prev_key == TAB)
      {
        if (sg.buffer != NULL)
        {
          printf("%c", '\n');
          for (int i = 0; sg.buffer[i] != NULL; i++)
          {
            if (i > 0)
              printf("  %s", sg.buffer[i]);
            else
              printf("%s", sg.buffer[i]);
          }
          printf("\n%s%s", "$ ", buff);
        }
      }

      prev_key = c;
      break;
    }
    default:
      if (*count >= (size - 1))
        break;
      buff[*count] = c;
      printf("%c", c);
      (*count)++;
      prev_key = c;
      break;
    }
  }

  return -1;
}