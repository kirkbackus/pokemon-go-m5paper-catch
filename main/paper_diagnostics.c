#include "paper_diagnostics.h"
#include "paper_diag.h"
#include "paper_leds.h"
#include "paper_audio.h"
#include "diag_store.h"
#include "task_wait.h"
#include "driver/usb_serial_jtag.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DIAG_SYNC UINT16_MAX
#define DIAG_QUEUE_LENGTH 128
#define DIAG_FLUSH_MS 10000
#define DIAG_WRITE_MIN_MS 1000
static QueueHandle_t events;
static SemaphoreHandle_t store_mutex, sync_mutex, sync_done;
static diag_store_t store;
static uint32_t dropped, storage_errors, sync_next, sync_completed;
static bool sync_ok;

static uint64_t now_ms(void) { return (uint64_t)esp_timer_get_time() / 1000; }
static uint32_t counter(uint32_t *value) { return __atomic_load_n(value, __ATOMIC_RELAXED); }
static void increment(uint32_t *value) { __atomic_add_fetch(value, 1, __ATOMIC_RELAXED); }

void paper_diag_record(uint16_t event, uint16_t conn_id, uint32_t a, uint32_t b) {
    diag_record_t record = {
        .ms = now_ms(), .boot = store.boot, .event = event, .conn = conn_id, .a = a, .b = b};
    paper_led_note(event, conn_id, a, b, (uint32_t)record.ms);
    paper_audio_note(event, conn_id, a, b, (uint32_t)record.ms);
    if (!events || xQueueSend(events, &record, 0) != pdTRUE)
        increment(&dropped);
}
bool paper_diag_flush(uint32_t timeout_ms) {
    if (!events || !sync_mutex)
        return false;
    TickType_t timeout = pdMS_TO_TICKS(timeout_ms), start = xTaskGetTickCount();
    if (xSemaphoreTake(sync_mutex, timeout) != pdTRUE)
        return false;
    while (xSemaphoreTake(sync_done, 0) == pdTRUE) {
    }
    const uint32_t id = ++sync_next;
    diag_record_t request = {.event = DIAG_SYNC, .a = id};
    bool ok = false;
    if (xQueueSend(events, &request, 0) == pdTRUE) {
        for (;;) {
            TickType_t elapsed = xTaskGetTickCount() - start;
            if (elapsed >= timeout)
                break;
            TickType_t remaining = timeout - elapsed;
            if (xSemaphoreTake(sync_done, remaining) != pdTRUE)
                break;
            if (__atomic_load_n(&sync_completed, __ATOMIC_ACQUIRE) == id) {
                ok = __atomic_load_n(&sync_ok, __ATOMIC_RELAXED);
                break;
            }
        }
    }
    xSemaphoreGive(sync_mutex);
    return ok;
}
static bool flush_store(void) {
    bool ok = diag_store_flush(&store);
    if (!ok)
        increment(&storage_errors);
    return ok;
}
static void writer_task(void *arg) {
    (void)arg;
    uint64_t flushed_at = now_ms(), health_at = flushed_at;
    for (;;) {
        uint64_t now = now_ms();
        uint32_t flush_left = now - flushed_at >= DIAG_FLUSH_MS ? 0 : DIAG_FLUSH_MS - (now - flushed_at);
        uint32_t health_left = now - health_at >= 60000 ? 0 : 60000 - (now - health_at);
        diag_record_t record;
        if (xQueueReceive(events, &record,
                          paper_task_wait_ticks(flush_left < health_left ? flush_left : health_left)) ==
            pdTRUE) {
            xSemaphoreTake(store_mutex, portMAX_DELAY);
            if (record.event == DIAG_SYNC) {
                __atomic_store_n(&sync_ok, flush_store(), __ATOMIC_RELAXED);
                flushed_at = now_ms();
                __atomic_store_n(&sync_completed, record.a, __ATOMIC_RELEASE);
                xSemaphoreGive(sync_done);
            } else {
                if (store.current.count == DIAG_RECORDS_PER_BLOCK &&
                    store.saved_count != store.current.count) {
                    uint64_t age = now_ms() - flushed_at;
                    if (age < DIAG_WRITE_MIN_MS) {
                        xSemaphoreGive(store_mutex);
                        vTaskDelay(pdMS_TO_TICKS(DIAG_WRITE_MIN_MS - age) + 1);
                        xSemaphoreTake(store_mutex, portMAX_DELAY);
                    }
                    flush_store();
                    flushed_at = now_ms();
                }
                if (!diag_store_append(&store, &record))
                    increment(&dropped);
            }
            xSemaphoreGive(store_mutex);
        }
        if (now_ms() - flushed_at >= DIAG_FLUSH_MS) {
            xSemaphoreTake(store_mutex, portMAX_DELAY);
            flush_store();
            xSemaphoreGive(store_mutex);
            flushed_at = now_ms();
        }
        if (now_ms() - health_at >= 60000) {
            paper_diag_record(DIAG_HEALTH, DIAG_NO_CONNECTION, counter(&dropped), counter(&storage_errors));
            health_at = now_ms();
        }
    }
}
static const char *event_name(uint16_t event) {
    static const char *names[] = {"unknown",          "boot",
                                  "identity",         "game_event",
                                  "game_packet",      "prompt",
                                  "response_request", "response_queued",
                                  "response_skipped", "response_canceled",
                                  "response_sent",    "cooldown_start",
                                  "cooldown_end",     "button",
                                  "setting_changed",  "settings_loaded",
                                  "control_setting",  "display",
                                  "health",           "settings_saved",
                                  "response_timeout", "led_ready",
                                  "audio_ready",      "audio_cue",
                                  "audio_setting",    "audio_dropped",
                                  "audio_power"};
    return event < sizeof(names) / sizeof(names[0]) ? names[event] : names[0];
}
static void export_log(const char *request) {
    bool flushed = paper_diag_flush(2000);
    diag_block_t *blocks = malloc(sizeof(*blocks) * DIAG_BLOCK_COUNT);
    if (!blocks) {
        printf("\nPCDIAG {\"type\":\"error\",\"request\":\"%s\",\"error\":\"no_memory\"}\n", request);
        return;
    }
    if (xSemaphoreTake(store_mutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
        free(blocks);
        printf("\nPCDIAG {\"type\":\"error\",\"request\":\"%s\",\"error\":\"busy\"}\n", request);
        return;
    }
    size_t count = diag_store_snapshot(&store, blocks);
    char firmware[16];
    memcpy(firmware, store.current.firmware, sizeof(firmware));
    bool ready = store.ready;
    uint32_t read_errors = store.read_errors, pending = store.current.count - store.saved_count;
    xSemaphoreGive(store_mutex);
    printf("\nPCDIAG {\"type\":\"begin\",\"request\":\"%s\",\"schema\":1,\"firmware\":\"%s\","
           "\"boot\":%" PRIu32 ",\"uptime_ms\":%" PRIu64 ",\"capacity\":%u,\"storage_ready\":%s,"
           "\"flushed\":%s,\"pending\":%" PRIu32 ",\"queue_dropped\":%" PRIu32 ",\"storage_errors\":%" PRIu32
           "}\n",
           request, firmware, store.boot, now_ms(), DIAG_CAPACITY, ready ? "true" : "false",
           flushed ? "true" : "false", pending, counter(&dropped), counter(&storage_errors));
    unsigned total = 0;
    for (size_t i = 0; i < count; ++i) {
        for (uint32_t j = 0; j < blocks[i].count; ++j) {
            const diag_record_t *r = &blocks[i].records[j];
            printf("PCDIAG {\"type\":\"event\",\"request\":\"%s\",\"seq\":%" PRIu64 ",\"boot\":%" PRIu32
                   ",\"ms\":%" PRIu64 ",\"firmware\":\"%s\",\"event\":\"%s\",\"conn\":%u,"
                   "\"a\":%" PRIu32 ",\"b\":%" PRIu32 "}\n",
                   request, (blocks[i].sequence - 1) * DIAG_RECORDS_PER_BLOCK + j, r->boot, r->ms,
                   blocks[i].firmware, event_name(r->event), r->conn, r->a, r->b);
            ++total;
            if (!(total % 16))
                vTaskDelay(1);
        }
    }
    printf("PCDIAG {\"type\":\"end\",\"request\":\"%s\",\"count\":%u,\"read_errors\":%" PRIu32 "}\n", request,
           total, read_errors);
    fflush(stdout);
    free(blocks);
}
static void usb_task(void *arg) {
    (void)arg;
    char line[64];
    size_t used = 0;
    bool overflow = false;
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    bool interrupt_rx =
        usb_serial_jtag_is_driver_installed() || usb_serial_jtag_driver_install(&config) == ESP_OK;
    if (!interrupt_rx)
        ESP_LOGW("diagnostics", "USB interrupt input unavailable; using polling fallback");
    // Only RX changes. Keep the console's existing bounded TX behavior for game callbacks.
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags >= 0)
        fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    for (;;) {
        char input[32];
        ssize_t length = interrupt_rx ? usb_serial_jtag_read_bytes(input, sizeof(input), portMAX_DELAY)
                                      : read(STDIN_FILENO, input, sizeof(input));
        for (ssize_t i = 0; i < length; ++i) {
            if (input[i] == '\n' || input[i] == '\r') {
                line[used] = '\0';
                if (!overflow && used == 28 && strncmp(line, "PCDIAG DUMP ", 12) == 0 &&
                    strspn(line + 12, "0123456789abcdef") == 16)
                    export_log(line + 12);
                if (!overflow && strncmp(line, "PCDIAG AUDIO ", 13) == 0) {
                    char *separator = strchr(line + 13, ' ');
                    if (separator && strlen(separator + 1) == 16 &&
                        strspn(separator + 1, "0123456789abcdef") == 16) {
                        *separator = '\0';
                        if (!paper_audio_command(line + 13, separator + 1))
                            printf("\nPCDIAG {\"type\":\"audio\",\"request\":\"%s\",\"ok\":false,"
                                   "\"error\":\"busy_or_invalid\"}\n",
                                   separator + 1);
                    }
                }
                used = 0;
                overflow = false;
            } else if (used + 1 < sizeof(line)) {
                line[used++] = input[i];
            } else {
                overflow = true;
            }
        }
        if (!interrupt_rx || length <= 0)
            vTaskDelay(pdMS_TO_TICKS(20));
    }
}
void paper_diagnostics_start(void) {
    store_mutex = xSemaphoreCreateMutex();
    sync_mutex = xSemaphoreCreateMutex();
    sync_done = xSemaphoreCreateBinary();
    events = xQueueCreate(DIAG_QUEUE_LENGTH, sizeof(diag_record_t));
    if (!store_mutex || !sync_mutex || !sync_done || !events) {
        events = NULL;
        ESP_LOGE("diagnostics", "Recorder allocation failed");
        return;
    }
    if (!diag_store_open(&store, esp_app_get_description()->version)) {
        increment(&storage_errors);
        ESP_LOGW("diagnostics", "Persistent recorder unavailable; continuing with RAM records");
    }
    if (xTaskCreate(writer_task, "diag_writer", 4096, NULL, 1, NULL) != pdPASS) {
        events = NULL;
        ESP_LOGE("diagnostics", "Recorder task failed");
        return;
    }
    paper_diag_record(DIAG_BOOT, DIAG_NO_CONNECTION, esp_reset_reason(), 0);
    if (xTaskCreate(usb_task, "diag_usb", 6144, NULL, 1, NULL) != pdPASS)
        ESP_LOGE("diagnostics", "USB export task failed");
}
