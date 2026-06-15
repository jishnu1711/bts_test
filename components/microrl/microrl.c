#include "microrl.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

static void print_char(microrl_t *rl, char ch)
{
    char text[2] = {ch, '\0'};
    rl->print(text);
}

static void execute_line(microrl_t *rl)
{
    const char *argv[MICRORL_ARG_COUNT];
    int argc = 0;
    char *token = strtok(rl->line, " \t\r\n");

    while (token != NULL && argc < MICRORL_ARG_COUNT) {
        argv[argc++] = token;
        token = strtok(NULL, " \t\r\n");
    }

    if (argc > 0 && rl->execute != NULL) {
        rl->execute(argc, argv);
    }
}

void microrl_init(microrl_t *rl, microrl_print_t print)
{
    memset(rl, 0, sizeof(*rl));
    rl->print = print;
    rl->prompt = "> ";
}

void microrl_set_prompt(microrl_t *rl, const char *prompt)
{
    rl->prompt = prompt;
}

void microrl_set_execute_callback(microrl_t *rl, microrl_execute_t execute)
{
    rl->execute = execute;
}

void microrl_print_prompt(microrl_t *rl)
{
    rl->print(rl->prompt);
}

void microrl_insert_char(microrl_t *rl, int ch)
{
    if (ch == '\r' || ch == '\n') {
        rl->print("\r\n");
        rl->line[rl->length] = '\0';
        execute_line(rl);
        rl->length = 0;
        rl->line[0] = '\0';
        microrl_print_prompt(rl);
        return;
    }

    if (ch == '\b' || ch == 127) {
        if (rl->length > 0) {
            rl->length--;
            rl->line[rl->length] = '\0';
            rl->print("\b \b");
        }
        return;
    }

    if (!isprint((unsigned char)ch)) {
        return;
    }

    if (rl->length < MICRORL_COMMAND_LEN - 1) {
        rl->line[rl->length++] = (char)ch;
        rl->line[rl->length] = '\0';
        print_char(rl, (char)ch);
    }
}
