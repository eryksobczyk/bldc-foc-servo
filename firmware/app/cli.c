#include "cli.h"
#include "FreeRTOS.h"
#include "cli_args.h"
#include "cli_line.h"
#include "fw_version.h"
#include "task.h"
#include "uart_log.h"
#include "uart_rx.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define CLI_TASK_STACK_WORDS 512U
#define CLI_TASK_PRIORITY (tskIDLE_PRIORITY + 1U)

static const char cli_banner[] = "\r\n"
                                 "══════════════════════════════════════════════\r\n"
                                 "█▀▀▀ █▄ ▄█ ▄▀▀▄ █▀▀▄ ▀█▀   █ ▄▀ █▄ █ ▄▀▀▄ █▀▀▄\r\n"
                                 "▀▀▀█ █ ▀ █ █▀▀█ █▀█   █    █▀▄  █ ▀█ █  █ █▀▀▄\r\n"
                                 "▀▀▀▀ ▀   ▀ ▀  ▀ ▀  ▀  ▀    ▀  ▀ ▀  ▀  ▀▀  ▀▀▀ \r\n"
                                 "▓▓▓▓▓▓▓▓▒▒▒▒▒▒▒░░░░░  BLDC FOC SERVO · STM32G4\r\n"
                                 "\r\n";

static StackType_t cli_task_stack[CLI_TASK_STACK_WORDS];
static StaticTask_t cli_task_tcb;
static UART_HandleTypeDef *cli_huart;

static cli_line_t line;

static bool cmd_help(size_t argc, char *argv[]);
static bool cmd_version(size_t argc, char *argv[]);

static const cli_cmd_t commands[] = {{"help", "list commands", cmd_help},
                                     {"version", "show version", cmd_version}};
static const size_t commands_count = sizeof(commands) / sizeof(commands[0]);

static void cli_task(void *params);

void cli_init(UART_HandleTypeDef *huart)
{
    cli_huart = huart;
    TaskHandle_t cli_task_handle =
        xTaskCreateStatic(cli_task, "cli", CLI_TASK_STACK_WORDS, NULL, CLI_TASK_PRIORITY,
                          cli_task_stack, &cli_task_tcb);
    configASSERT(cli_task_handle != NULL);
}

static const cli_cmd_t *cli_command_find(const char *name)
{
    for (size_t i = 0; i < commands_count; i++) {
        if (strcmp(name, commands[i].name) == 0) {
            return &commands[i];
        }
    }
    return NULL;
}

static void cli_execute(char *text)
{
    char *argv[CLI_ARGS_MAX];
    size_t argc = cli_args_split(text, argv, CLI_ARGS_MAX);

    if (argc == 0) {
        return;
    } else if (argc > CLI_ARGS_MAX) {
        log_printf("too many arguments\r\n");
        return;
    }
    const cli_cmd_t *cmd = cli_command_find(argv[0]);
    if (cmd == NULL) {
        log_printf("unknown command: %s, type help\r\n", argv[0]);
        return;
    }
    if (!cmd->handler(argc, argv)) {
        log_printf("invalid arguments\r\n");
    }
    return;
}

static bool cmd_help(size_t argc, char *argv[])
{
    if (argc == 1) {
        for (size_t i = 0; i < commands_count; i++) {
            log_printf("%-8s %s\r\n", commands[i].name, commands[i].help);
        }
        return true;
    } else if (argc == 2) {
        const cli_cmd_t *cmd = cli_command_find(argv[1]);
        if (cmd == NULL) {
            return false;
        }
        log_printf("%-8s %s\r\n", cmd->name, cmd->help);
        return true;
    } else {
        return false;
    }
}

static bool cmd_version(size_t argc, char *argv[])
{
    (void)argv;
    if (argc == 1) {
        log_printf("firmware %s (%s) %s, gcc %s\r\n", FW_VERSION, FW_GIT_DESC, FW_BUILD_TYPE,
                   __VERSION__);
        return true;
    }
    return false;
}

static void cli_task(void *params)
{
    (void)params;
    uart_rx_start(cli_huart);
    uint8_t byte = 0;
    cli_line_reset(&line);
    log_write(cli_banner, sizeof cli_banner - 1);
    log_printf("> ");
    for (;;) {
        if (uart_rx_get(&byte, portMAX_DELAY)) {
            switch (cli_line_feed(&line, byte)) {
            case CLI_LINE_ADDED:
                log_write((const char *)&byte, sizeof byte);
                break;
            case CLI_LINE_ERASED:
                log_write("\b \b", 3);
                break;
            case CLI_LINE_READY:
                log_printf("\r\n");
                cli_execute(line.buf);
                log_printf("> ");
                break;
            case CLI_LINE_TOO_LONG:
                log_printf("\r\nline too long\r\n> ");
                break;
            case CLI_LINE_IGNORED:
                break;
            }
        }
    }
}