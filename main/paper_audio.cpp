#include "paper_audio.h"
#include "audio_feedback.h"
#include "audio_power.h"
#include "task_wait.h"
#include <M5Unified.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>

namespace {
constexpr uint8_t volume = 200;
struct Event {
    AudioCue cue;
    uint16_t conn;
    uint32_t ms;
};
enum class Operation { Toggle, On, Off, Test, Demo };
struct Control {
    Operation operation;
    char request[17];
};
QueueHandle_t events, controls;
TaskHandle_t audio_task_handle = nullptr;
using SpeakerPower = AudioPower<m5::Speaker_Class>;
AudioPolicy policy;
portMUX_TYPE policy_lock = portMUX_INITIALIZER_UNLOCKED;
bool enabled = false;

bool is_enabled() { return __atomic_load_n(&enabled, __ATOMIC_RELAXED); }
uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
void wake_audio() {
    TaskHandle_t task = __atomic_load_n(&audio_task_handle, __ATOMIC_ACQUIRE);
    if (task)
        xTaskNotifyGive(task);
}

struct Clip {
    const uint8_t *data;
    size_t bytes;
};
#define DECLARE_CLIP(name)                                                                                   \
    extern const uint8_t name##_start[] asm("_binary_" #name "_wav_start");                                  \
    extern const uint8_t name##_end[] asm("_binary_" #name "_wav_end")
DECLARE_CLIP(pokemon);
DECLARE_CLIP(stop);
DECLARE_CLIP(sent);
DECLARE_CLIP(caught);
DECLARE_CLIP(items);
DECLARE_CLIP(fled);
DECLARE_CLIP(warning);
#undef DECLARE_CLIP
Clip clip_for(AudioSample sample) {
#define CLIP(kind, name)                                                                                     \
    case AudioSample::kind:                                                                                  \
        return { name##_start, static_cast<size_t>(name##_end - name##_start) }
    switch (sample) {
        CLIP(Pokemon, pokemon);
        CLIP(Stop, stop);
        CLIP(Sent, sent);
        CLIP(Caught, caught);
        CLIP(Items, items);
        CLIP(Fled, fled);
        CLIP(Warning, warning);
    default:
        return {};
    }
#undef CLIP
}
bool play(AudioCue cue, uint16_t conn, SpeakerPower &power, const Event *queued = nullptr) {
    auto stale = [&]() {
        if (!queued || now_ms() - queued->ms <= AudioPolicy::stale_ms)
            return false;
        paper_diag_record(DIAG_AUDIO_DROPPED, conn, static_cast<uint32_t>(cue), 2);
        return true;
    };
    if (stale())
        return false;
    bool was_awake = power.awake();
    bool ready = power.wake(now_ms());
    if (!was_awake)
        paper_diag_record(DIAG_AUDIO_POWER, DIAG_NO_CONNECTION, ready ? 1 : 2, 0);
    if (ready && !was_awake)
        vTaskDelay(paper_task_wait_ticks(SpeakerPower::warmup_ms));
    if (stale())
        return false;
    bool ok = ready;
    const Clip clip = clip_for(audio_sample(cue));
    if (ready && clip.data) {
        ok = M5.Speaker.playWav(clip.data, clip.bytes, 1, 0, true);
        paper_diag_record(DIAG_AUDIO_CUE, conn, static_cast<uint32_t>(cue), ok);
        if (ok) {
            // Assets use a 44-byte PCM header, mono signed 16-bit samples, and 22,050 Hz.
            const uint32_t ms = (clip.bytes - 44) * 1000 / (22050 * 2);
            vTaskDelay(pdMS_TO_TICKS(ms + 30));
        }
        power.used(now_ms());
        return ok;
    }
    if (ready) {
        const auto pattern = audio_pattern(cue);
        for (unsigned i = 0; i < pattern.count; ++i) {
            const auto &tone = pattern.tones[i];
            // Only this task submits sounds. Speaker playback uses its own background task.
            if (!M5.Speaker.tone(tone.hz, tone.ms, 0, true)) {
                ok = false;
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(tone.ms + tone.gap_ms + 15));
        }
    }
    paper_diag_record(DIAG_AUDIO_CUE, conn, static_cast<uint32_t>(cue), ok);
    power.used(now_ms());
    return ok;
}
bool enqueue_control(Operation operation, const char *request) {
    if (!controls)
        return false;
    Control control = {operation, {}};
    if (request) {
        if (strlen(request) != 16 || strspn(request, "0123456789abcdef") != 16)
            return false;
        memcpy(control.request, request, 16);
    }
    if (xQueueSend(controls, &control, 0) != pdTRUE)
        return false;
    wake_audio();
    return true;
}
void audio_task(void *) {
    __atomic_store_n(&audio_task_handle, xTaskGetCurrentTaskHandle(), __ATOMIC_RELEASE);
    nvs_handle_t settings = 0;
    bool storage = nvs_open("paper_audio", NVS_READWRITE, &settings) == ESP_OK;
    uint8_t saved_enabled = 1;
    if (storage) {
        uint8_t value;
        if (nvs_get_u8(settings, "enabled", &value) == ESP_OK && value <= 1)
            saved_enabled = value;
    }
    auto config = M5.Speaker.config();
    config.task_pinned_core = 1;
    config.task_priority = 2;
    M5.Speaker.config(config);
    M5.Speaker.setVolume(volume);
    M5.Speaker.setChannelVolume(0, 255);
    SpeakerPower power(M5.Speaker);
    bool ready = power.wake(now_ms());
    paper_diag_record(DIAG_AUDIO_POWER, DIAG_NO_CONNECTION, ready ? 1 : 2, 0);
    __atomic_store_n(&enabled, saved_enabled != 0, __ATOMIC_RELAXED);
    paper_diag_record(DIAG_AUDIO_READY, DIAG_NO_CONNECTION, volume,
                      (ready ? 1u : 0u) | (saved_enabled ? 2u : 0u) | (storage ? 4u : 0u));
    ESP_LOGI("paper", "Audio cues ready: speaker=%u sound=%u volume=%u", ready, saved_enabled, volume);
    vTaskDelay(paper_task_wait_ticks(SpeakerPower::warmup_ms));
    if (is_enabled())
        play(AudioCue::Ready, DIAG_NO_CONNECTION, power);
    for (;;) {
        Control control;
        if (xQueueReceive(controls, &control, 0) == pdTRUE) {
            bool saved = true, played = false;
            const bool test = control.operation == Operation::Test || control.operation == Operation::Demo;
            if (control.operation == Operation::Test) {
                played = play(AudioCue::Test, DIAG_NO_CONNECTION, power);
            } else if (control.operation == Operation::Demo) {
                played = true;
                for (auto cue : {AudioCue::Pokemon, AudioCue::Stop, AudioCue::Sent, AudioCue::Success,
                                 AudioCue::Items, AudioCue::Fled, AudioCue::Warning}) {
                    played = play(cue, DIAG_NO_CONNECTION, power) && played;
                    vTaskDelay(pdMS_TO_TICKS(150));
                }
            } else {
                bool next = control.operation == Operation::Toggle ? !is_enabled()
                                                                   : control.operation == Operation::On;
                xQueueReset(events);
                portENTER_CRITICAL(&policy_lock);
                policy = {};
                portEXIT_CRITICAL(&policy_lock);
                __atomic_store_n(&enabled, next, __ATOMIC_RELAXED);
                saved = storage && nvs_set_u8(settings, "enabled", next) == ESP_OK &&
                        nvs_commit(settings) == ESP_OK;
                paper_diag_record(DIAG_AUDIO_SETTING, DIAG_NO_CONNECTION, next, saved);
                if (power.awake())
                    M5.Speaker.stop(0);
                played = play(next ? AudioCue::Enabled : AudioCue::Muted, DIAG_NO_CONNECTION, power);
            }
            if (control.request[0]) {
                printf("\nPCDIAG {\"type\":\"audio\",\"request\":\"%s\",\"ok\":%s,\"enabled\":%s,"
                       "\"ready\":%s,\"volume\":%u,\"played\":%s,\"saved\":%s}\n",
                       control.request, (test ? played : saved) ? "true" : "false",
                       is_enabled() ? "true" : "false", power.ready() ? "true" : "false", volume,
                       played ? "true" : "false",
                       test    ? "null"
                       : saved ? "true"
                               : "false");
                fflush(stdout);
            }
            continue;
        }
        Event event;
        if (xQueueReceive(events, &event, 0) == pdTRUE) {
            if (!is_enabled())
                continue;
            play(event.cue, event.conn, power, &event);
            continue;
        }
        const uint32_t now = now_ms();
        if (power.sleep_if_due(now, is_enabled()))
            paper_diag_record(DIAG_AUDIO_POWER, DIAG_NO_CONNECTION, 0, 0);
        // Producers enqueue before notifying, so an event cannot be lost at the wait boundary.
        ulTaskNotifyTake(pdTRUE, paper_task_wait_ticks(power.wait_ms(now_ms(), is_enabled())));
    }
}
} // namespace

bool paper_audio_start(void) {
    events = xQueueCreate(8, sizeof(Event));
    controls = xQueueCreate(4, sizeof(Control));
    if (!events || !controls)
        return false;
    return xTaskCreatePinnedToCore(audio_task, "paper_audio", 4096, nullptr, 1, nullptr, 1) == pdPASS;
}
void paper_audio_note(uint16_t event, uint16_t conn, uint32_t a, uint32_t b, uint32_t now) {
    if (!events || !is_enabled())
        return;
    portENTER_CRITICAL(&policy_lock);
    AudioCue cue = policy.select(event, a, b, now);
    portEXIT_CRITICAL(&policy_lock);
    if (cue == AudioCue::None)
        return;
    const Event message = {cue, conn, now};
    if (xQueueSend(events, &message, 0) != pdTRUE)
        paper_diag_record(DIAG_AUDIO_DROPPED, conn, static_cast<uint32_t>(cue), 1);
    else
        wake_audio();
}
bool paper_audio_toggle(void) { return enqueue_control(Operation::Toggle, nullptr); }
bool paper_audio_command(const char *operation, const char *request) {
    if (!strcmp(operation, "on"))
        return enqueue_control(Operation::On, request);
    if (!strcmp(operation, "off"))
        return enqueue_control(Operation::Off, request);
    if (!strcmp(operation, "test"))
        return enqueue_control(Operation::Test, request);
    if (!strcmp(operation, "demo"))
        return enqueue_control(Operation::Demo, request);
    return false;
}
