// GODBOX: one game worker owns the world, LCD and save file for its lifetime.
#include "gb_draw.h"
#include "bsp_button.h"
#include "bsp_battery.h"
#include "bsp_display.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_rom_crc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define RECORD_V1 0x47420101u
#define TAG "GODBOX"
static gb_session_t game;
static DMA_ATTR uint16_t strip[GB_WIDTH * GB_ROWS];
static nvs_handle_t store;
static SemaphoreHandle_t transferred;
static struct {
    uint32_t version, crc;
    gb_save_t save;
} record;

static uint32_t checksum(void)
{
    return esp_rom_crc32_le(0, (const uint8_t *)&record.save, sizeof record.save);
}

static const gb_save_t *restore(bool *storage_ok)
{
    // Never erase other data on an NVS error. The game can run in RAM.
    esp_err_t err = nvs_flash_init();
    if (err == ESP_OK) err = nvs_open("godbox", NVS_READWRITE, &store);
    *storage_ok = err == ESP_OK;
    if (!*storage_ok) {
        ESP_LOGW(TAG, "Storage unavailable: %s", esp_err_to_name(err));
        return NULL;
    }
    size_t size = sizeof record;
    err = nvs_get_blob(store, "bay", &record, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return NULL;
    if (err != ESP_OK || size != sizeof record || record.version != RECORD_V1 ||
        record.crc != checksum() || record.save.automatic > 1 || !gb_world_valid(&record.save.world)) {
        ESP_LOGW(TAG, "Invalid checkpoint, starting a fresh world");
        return NULL;
    }
    return &record.save;
}

static bool checkpoint(void)
{
    record.version = RECORD_V1;
    record.save = game.state;
    record.crc = checksum();
    esp_err_t err = nvs_set_blob(store, "bay", &record, sizeof record);
    if (err == ESP_OK) err = nvs_commit(store);
    ESP_LOGI(TAG, "checkpoint year=%u %s", (unsigned)game.state.world.year, esp_err_to_name(err));
    return err == ESP_OK;
}

static void on_button(bsp_btn_t button, bsp_btn_ev_t event, void *queue)
{
    gb_key_t key;
    if (button == BSP_BTN_OK) {
        if (event == BSP_BTN_CLICK) key = GB_OK;
        else if (event == BSP_BTN_LONG) key = GB_HOLD;
        else if (event == BSP_BTN_DOUBLE) key = GB_DOUBLE;
        else return;
    } else {
        if (event != BSP_BTN_PRESS) return;
        key = button == BSP_BTN_UP ? GB_UP : GB_DOWN;
    }
    xQueueSend((QueueHandle_t)queue, &key, 0);
}

static bool IRAM_ATTR transfer_done(esp_lcd_panel_io_handle_t io,
                                  esp_lcd_panel_io_event_data_t *data, void *sem)
{
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)sem, &wake);
    return wake == pdTRUE;
}

static void paint(void)
{
    // The color transfer may outlive draw_bitmap. Wait before recycling the slab.
    for (int y = 0; y < GB_HEIGHT; y += GB_ROWS) {
        gb_draw(&game, y, strip);
        for (int i = 0; i < GB_WIDTH * GB_ROWS; i++) strip[i] = __builtin_bswap16(strip[i]);
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(bsp_display_panel(), 0, y,
                                                GB_WIDTH, y + GB_ROWS, strip));
        if (!xSemaphoreTake(transferred, pdMS_TO_TICKS(500))) ESP_ERROR_CHECK(ESP_ERR_TIMEOUT);
    }
}

static uint32_t millis(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void run_game(void *unused)
{
    bool storage_ok;
    const gb_save_t *saved = restore(&storage_ok);
    ESP_ERROR_CHECK(bsp_display_init());
    bsp_display_backlight(0);
    transferred = xSemaphoreCreateBinary();
    if (!transferred) ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    const esp_lcd_panel_io_callbacks_t cb = {.on_color_trans_done = transfer_done};
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(
        bsp_display_io(), &cb, transferred));
    bool battery_ok = bsp_battery_init() == ESP_OK;
    QueueHandle_t keys = xQueueCreate(16, sizeof(gb_key_t));
    if (!keys) ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(bsp_button_init(on_button, keys));
    gb_begin(&game, saved, millis());
    game.save_failed = !storage_ok;
    uint32_t next_battery = game.now;
    uint32_t start = game.now;
    unsigned frames = 0;
    for (;;) {
        uint32_t now = millis();
        gb_tick(&game, now);
        gb_key_t key;
        bool repaint = game.page == GB_LAND || game.page == GB_CONFIRM;
        while (xQueueReceive(keys, &key, 0)) {
            repaint = true;
            gb_key(&game, key);
            ESP_LOGI(TAG, "key=%d page=%d year=%u", (int)key, (int)game.page,
                     (unsigned)game.state.world.year);
        }
        if (gb_save_due(&game)) gb_saved(&game, storage_ok && checkpoint());
        if (battery_ok && (int32_t)(now - next_battery) >= 0) {
            game.battery = bsp_battery_soc();
            next_battery = now + 30000;
        }
        // Static pages remain in the LCD's memory until the next button.
        if (!repaint) {
            vTaskDelay(pdMS_TO_TICKS(40));
            continue;
        }
        paint();
        frames++;
        if (frames == 1) {
            bsp_display_backlight(75);
            ESP_LOGI(TAG, "3.0 ready: LCD=240x320 keys=3 battery=%d NVS=%s world=%s year=%u pop=%u",
                     game.battery, storage_ok ? "ok" : "error", saved ? "restored" : "new",
                     (unsigned)game.state.world.year, game.state.world.pop);
        } else if (frames == 40) {
            ESP_LOGI(TAG, "40 frames in %u ms, heap=%u largest=%u stack=%u",
                     (unsigned)(millis() - start), (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
                     (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                     (unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
        uint32_t elapsed = millis() - now;
        vTaskDelay(pdMS_TO_TICKS(elapsed < 100 ? 100 - elapsed : 1));
    }
}

void app_main(void)
{
    if (xTaskCreate(run_game, "godbox", 9216, NULL, 4, NULL) != pdPASS) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }
}
