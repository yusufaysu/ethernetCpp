#include "inc/mcp23017/mcp23017.hpp"
#include "inc/ethernet/ethernet.hpp"
#include "inc/webserver/webserver.hpp"
#include "lib_header.hpp"

static const char* TAG = "MAIN";

// Global MCP nesneleri
MCP23017 mcp_input_1(0x20);
MCP23017 mcp_input_2(0x22);

MCP23017 mcp_output_1(0x21);
MCP23017 mcp_output_2(0x23);

// Ethernet nesnesi
Ethernet ethernet;

extern "C" void app_main(void) {
    esp_err_t err = gpio_install_isr_service(ESP_INTR_FLAG_LEVEL1);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "ISR servisi kurulamadı! Hata: %s", esp_err_to_name(err));
    }

    mcp_input_1.initInputsWithInterrupt(MCP_INT_GPIO_0X20);
    mcp_input_2.initInputsWithInterrupt(MCP_INT_GPIO_0X22);
    
    mcp_output_1.initOutputs();
    mcp_output_2.initOutputs();

    for (size_t i = 0; i < 16; i++)
    {
        mcp_output_1.digitalWrite(i, GPIO_LEVEL_HIGH);
        mcp_output_2.digitalWrite(i, GPIO_LEVEL_HIGH);
    }

    if (!ethernet.begin()) {
        ESP_LOGE(TAG, "Ethernet başlatılamadı!");
        return;
    }

    WebServer server;
    if (server.begin() != ESP_OK)
        ESP_LOGE(TAG, "Web sunucusu başlatılamadı!");

    FILE *f = fopen("/spiffs/login.html", "r");
    if (f) {
        ESP_LOGI("TEST", "login.html exists in SPIFFS!");
        fclose(f);
    } else {
        ESP_LOGE("TEST", "login.html NOT FOUND in SPIFFS!");
    }

    bool pinstates_printed = false;

    while (true) {
        // Yazılımsal debounce ile A7 pinini kontrol et
        if (mcp_input_2.digitalRead(15) == GPIO_LEVEL_LOW && !pinstates_printed) {
            vTaskDelay(pdMS_TO_TICKS(30)); // 30ms debounce gecikmesi
            if (mcp_input_2.digitalRead(15) == GPIO_LEVEL_LOW) {
                const bool* states1 = mcp_input_1.getPinStates();
                const bool* states2 = mcp_input_2.getPinStates();
                ESP_LOGI(TAG, "MCP 0x20 pin states:");
                for (int i = 0; i < 16; ++i) {
                    ESP_LOGI(TAG, "0x20 Pin %d: %s", i, states1[i] ? "HIGH" : "LOW");
                }
                ESP_LOGI(TAG, "MCP 0x22 pin states:");
                for (int i = 0; i < 16; ++i) {
                    ESP_LOGI(TAG, "0x22 Pin %d: %s", i, states2[i] ? "HIGH" : "LOW");
                }
                pinstates_printed = true;
            }
        }
        if ((mcp_input_2.digitalRead(14)) == GPIO_LEVEL_LOW)
            pinstates_printed = false;
    }
}