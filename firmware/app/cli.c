#include "cli.h"
#include "FreeRTOS.h"
#include "cli_args.h"
#include "cli_line.h"
#include "fw_version.h"
#include "motion.h"
#include "mt6701.h"
#include "mt6701_frame.h"
#include "pwm.h"
#include "task.h"
#include "uart_log.h"
#include "uart_rx.h"
#include <inttypes.h>
#include <math.h>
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
static bool cmd_stats(size_t argc, char *argv[]);
static bool cmd_pwm(size_t argc, char *argv[]);
static bool cmd_ol(size_t argc, char *argv[]);
static bool cmd_enc(size_t argc, char *argv[]);

static const cli_cmd_t commands[] = {
    {"help", "list commands", cmd_help},
    {"version", "show version", cmd_version},
    {"stats", "list task stats and errors", cmd_stats},
    {"pwm", "set value of phases or enable pwm or see pwm status", cmd_pwm},
    {"ol", "open loop: ol [off | [fwd|rev freq_el_dhz amplitude(0-30%)]]", cmd_ol},
    {"enc", "encoder read, enc <1-100> for multiple readings", cmd_enc}};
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

static bool cmd_stats(size_t argc, char *argv[])
{
    (void)argv;
    static TaskStatus_t task_status[8];
    UBaseType_t number_of_tasks = 0;
    if (argc != 1) {
        return false;
    }
    log_printf("task      prio      free stack(HWM)\r\n");
    number_of_tasks =
        uxTaskGetSystemState(task_status, sizeof task_status / sizeof task_status[0], NULL);
    if (number_of_tasks == 0) {
        log_printf("Too many tasks, increase size in cmd_stats\r\n");
        return true;
    }
    for (UBaseType_t i = 0; i < number_of_tasks; i++) {
        log_printf("%-10s%-10lu%-6luwords   (%lu B)\r\n", task_status[i].pcTaskName,
                   (unsigned long)task_status[i].uxCurrentPriority,
                   (unsigned long)task_status[i].usStackHighWaterMark,
                   (unsigned long)task_status[i].usStackHighWaterMark * sizeof(StackType_t));
    }
    log_printf("log dropped %" PRIu32 ", rx dropped %" PRIu32 ", rx errors %" PRIu32 "\r\n",
               log_dropped_count(), uart_rx_dropped_count(), uart_rx_error_count());
    return true;
}

static bool cmd_pwm(size_t argc, char *argv[])
{
    motion_ol_cmd_t motion = {0};
    if (argc == 1) {
        pwm_state_t state = {0};
        pwm_get_state(&state);
        uint32_t duty_u_pct = (state.ccr_u * 100U + state.arr / 2U) / state.arr;
        uint32_t duty_v_pct = (state.ccr_v * 100U + state.arr / 2U) / state.arr;
        uint32_t duty_w_pct = (state.ccr_w * 100U + state.arr / 2U) / state.arr;
        log_printf("pwm status   [%%] u     v     w     ccr u     v     w     arr\r\n");
        log_printf("%-17s%-6" PRIu32 "%-6" PRIu32 "%-10" PRIu32 "%-6" PRIu32 "%-6" PRIu32
                   "%-6" PRIu32 "%-6" PRIu32 "\r\n",
                   state.enabled ? "on" : "off", duty_u_pct, duty_v_pct, duty_w_pct, state.ccr_u,
                   state.ccr_v, state.ccr_w, state.arr);
        return true;
    }
    if (argc == 2) {
        if (strcmp(argv[1], "on") == 0) {
            motion_ol_get(&motion);
            if (motion.active) {
                log_printf("stop ol first\r\n");
                return true;
            }
            pwm_enable(true);
            return true;
        } else if (strcmp(argv[1], "off") == 0) {
            motion_ol_get(&motion);
            if (motion.active) {
                log_printf("stop ol first\r\n");
                return true;
            }
            pwm_enable(false);
            return true;
        }
        return false;
    } else if (argc == 4) {
        uint32_t duty_u = 0;
        uint32_t duty_v = 0;
        uint32_t duty_w = 0;
        if (cli_args_to_u32(argv[1], 0, 100, &duty_u) &&
            cli_args_to_u32(argv[2], 0, 100, &duty_v) &&
            cli_args_to_u32(argv[3], 0, 100, &duty_w)) {
            motion_ol_get(&motion);
            if (motion.active) {
                log_printf("stop ol first\r\n");
                return true;
            }
            pwm_set_duty((float)duty_u / 100.0f, (float)duty_v / 100.0f, (float)duty_w / 100.0f);
            return true;
        }
    }
    return false;
}

static bool cmd_ol(size_t argc, char *argv[])
{
    if (argc == 1) {
        motion_ol_cmd_t motion = {0};
        motion_ol_get(&motion);
        float abs_hz = fabsf(motion.freq_el_hz);
        uint32_t freq_uint = (uint32_t)((abs_hz * 10.0f) + 0.5f);
        uint32_t ampl_pct = (uint32_t)(motion.amplitude * 100.0f + 0.5f);
        log_printf("status       direction freq_el [dhz]      amplitude[%%]\r\n");
        log_printf("%-12s%-10s%-16" PRIu32 "%" PRIu32 "\r\n", motion.active ? "on" : "off",
                   motion.freq_el_hz > 0.0f ? "fwd" : "rev", freq_uint, ampl_pct);
        return true;
    } else if (argc == 2) {
        if (strcmp("off", argv[1]) == 0) {
            motion_ol_cmd_t motion = {.active = false, .amplitude = 0, .freq_el_hz = 0};
            motion_ol_set(&motion);
            return true;
        }
        return false;
    } else if (argc == 4) {
        if (strcmp(argv[1], "fwd") != 0 && strcmp(argv[1], "rev") != 0) {
            return false;
        }
        motion_ol_cmd_t motion = {0};
        uint32_t freq = 0;
        uint32_t amplitude = 0;
        if (!cli_args_to_u32(argv[2], 1, 200, &freq)) {
            return false;
        }
        if (!cli_args_to_u32(argv[3], 0, 30, &amplitude)) {
            return false;
        }

        float freq_hz = (float)freq;
        float amplitudef = (float)amplitude / 100.0f;
        if (amplitudef > MOTION_OL_AMPLITUDE_MAX) {
            amplitudef = MOTION_OL_AMPLITUDE_MAX;
        }
        if (strcmp(argv[1], "rev") == 0) {
            freq_hz *= -1.0f;
        }
        freq_hz /= 10.0f;
        motion.active = true;
        motion.freq_el_hz = freq_hz;
        motion.amplitude = amplitudef;
        motion_ol_set(&motion);
        return true;
    }
    return false;
}

static bool cmd_enc(size_t argc, char *argv[])
{
    uint16_t cmd_words[2] = {0};
    mt6701_frame_t cmd_frame = {0};
    if (argc == 1) {
        if (!mt6701_read_raw(cmd_words)) {
            log_printf("encoder read failed\r\n");
            return true;
        }
        mt6701_frame_decode(cmd_words[0], cmd_words[1], &cmd_frame);
        uint16_t angle = cmd_frame.angle_raw * 36000 / 16384;
        log_printf("raw          raw angle       angle       status      crc\r\n");
        log_printf("%04X %04X   %-16" PRIu16 "%3u.%02u      %-12u%s\r\n", cmd_words[0],
                   cmd_words[1], cmd_frame.angle_raw, angle / 100, angle % 100, cmd_frame.status,
                   cmd_frame.crc_ok ? "ok" : "no");
        return true;
    } else if (argc == 2) {
        uint32_t enc_cnt = 0;
        if (!cli_args_to_u32(argv[1], 1, 100, &enc_cnt)) {
            return false;
        }
        log_printf("raw          raw angle       angle       status      crc\r\n");
        for (uint16_t i = 0; i < enc_cnt; i++) {
            if (!mt6701_read_raw(cmd_words)) {
                log_printf("encoder read failed\r\n");
                return true;
            }
            mt6701_frame_decode(cmd_words[0], cmd_words[1], &cmd_frame);
            uint16_t angle = cmd_frame.angle_raw * 36000 / 16384;
            log_printf("%04X %04X    %-16" PRIu16 "%3u.%02u      %-12u%s\r\n", cmd_words[0],
                       cmd_words[1], cmd_frame.angle_raw, angle / 100, angle % 100,
                       cmd_frame.status, cmd_frame.crc_ok ? "ok" : "no");
            vTaskDelay(pdMS_TO_TICKS(100));
        }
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