// CC1101 433.92MHz 수신 드라이버 — 골격.
// SPI 설정·리셋·레지스터 초기화는 구현, GDO0 에지 캡처는 ISR로,
// 펄스→바이트(Manchester) 변환은 TODO(핵심 작업)로 남김.
#include "cc1101.h"
#include "config.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/queue.h"
#include <string.h>

static const char *TAG = "cc1101";
static spi_device_handle_t s_spi;
static QueueHandle_t s_edge_q;     // GDO0 에지 타임스탬프(us)
static int s_gdo0;

// ---- CC1101 strobe/레지스터 ----
#define CC1101_SRES  0x30
#define CC1101_SRX   0x34
#define CC1101_SIDLE 0x36

static void cc_strobe(uint8_t cmd)
{
    spi_transaction_t t = { .length = 8, .tx_data = { cmd }, .flags = SPI_TRANS_USE_TXDATA };
    spi_device_polling_transmit(s_spi, &t);
}

static void cc_write_reg(uint8_t addr, uint8_t val)
{
    spi_transaction_t t = { .length = 16, .tx_data = { addr, val }, .flags = SPI_TRANS_USE_TXDATA };
    spi_device_polling_transmit(s_spi, &t);
}

// GDO0 상승/하강 에지 → 타임스탬프 큐 (펄스폭 측정용)
static void IRAM_ATTR gdo0_isr(void *arg)
{
    int64_t now = esp_timer_get_time();
    uint32_t us = (uint32_t)now;
    BaseType_t hp = pdFALSE;
    xQueueSendFromISR(s_edge_q, &us, &hp);
    if (hp) portYIELD_FROM_ISR();
}

int cc1101_init(const cc1101_config_t *cfg)
{
    s_gdo0 = cfg->gdo0;

    spi_bus_config_t bus = {
        .sclk_io_num = cfg->sck, .mosi_io_num = cfg->mosi, .miso_io_num = cfg->miso,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 64,
    };
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED) != ESP_OK) return -1;

    spi_device_interface_config_t dev = {
        .clock_speed_hz = 4 * 1000 * 1000, .mode = 0,
        .spics_io_num = cfg->cs, .queue_size = 4,
    };
    if (spi_bus_add_device(SPI2_HOST, &dev, &s_spi) != ESP_OK) return -2;

    cc_strobe(CC1101_SRES);
    esp_rom_delay_us(1000);

    // TODO(핵심): 433.92MHz, OOK/FSK, async serial(GDO0=비트/펄스) 레지스터 테이블.
    //   rtl_433_ESP / SmartRC-CC1101-Driver-Lib 의 433 설정을 참조해 채울 것.
    //   예: FREQ2/1/0(433.92), MDMCFG*, PKTCTRL0=0x30(async), IOCFG0=0x0D(serial) 등.
    cc_write_reg(0x08 /*PKTCTRL0*/, 0x30);  // async serial (예시, 검증 필요)
    cc_write_reg(0x02 /*IOCFG0*/,  0x0D);   // GDO0 = async serial data out (예시)

    s_edge_q = xQueueCreate(512, sizeof(uint32_t));

    gpio_config_t io = {
        .pin_bit_mask = 1ULL << cfg->gdo0, .mode = GPIO_MODE_INPUT,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    gpio_config(&io);
    static bool isr_svc = false;
    if (!isr_svc) { gpio_install_isr_service(0); isr_svc = true; }
    gpio_isr_handler_add(cfg->gdo0, gdo0_isr, NULL);

    ESP_LOGW(TAG, "레지스터 테이블/디맨체스터는 TODO — 배선·초기화 골격만 동작");
    return 0;
}

void cc1101_start_rx(void)
{
    cc_strobe(CC1101_SRX);
}

int cc1101_rx_packet(uint8_t *out, int max_len, int8_t *rssi, TickType_t timeout)
{
    // TODO(핵심): s_edge_q 의 에지 타임스탬프에서 펄스폭 시퀀스를 만들고,
    //   프리앰블 탐색 + Manchester 디코드 → payload 바이트열(out)로 변환.
    //   rtl_433 의 bitbuffer/manchester 로직을 이식하거나 간소 구현.
    //   현재는 골격: 미구현 → 0 반환.
    (void)out; (void)max_len; (void)rssi;
    uint32_t edge;
    xQueueReceive(s_edge_q, &edge, timeout);   // 에지는 들어오지만 아직 디코드 안 함
    return 0;
}
