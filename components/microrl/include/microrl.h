#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define MICRORL_COMMAND_LEN 80
#define MICRORL_ARG_COUNT 8

typedef void (*microrl_print_t)(const char *text);
typedef int (*microrl_execute_t)(int argc, const char * const *argv);

typedef struct {
    char line[MICRORL_COMMAND_LEN];
    int length;
    const char *prompt;
    microrl_print_t print;
    microrl_execute_t execute;
} microrl_t;

void microrl_init(microrl_t *rl, microrl_print_t print);
void microrl_set_prompt(microrl_t *rl, const char *prompt);
void microrl_set_execute_callback(microrl_t *rl, microrl_execute_t execute);
void microrl_print_prompt(microrl_t *rl);
void microrl_insert_char(microrl_t *rl, int ch);

#ifdef __cplusplus
}
#endif
