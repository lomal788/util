// BLE(NimBLE) GATT — 데이터 알림 + 제어(등록) 특성.
// NOTE: NimBLE 호스트 부트스트랩은 esp-idf 'bleprph' 예제를 기준으로 간소화했다.
//       API 이름/시그니처는 IDF 버전에 따라 다를 수 있으니 빌드 시 맞출 것.
#include "ble_service.h"
#include "config.h"
#include "registration.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "ble";
static uint16_t s_conn = BLE_HS_CONN_HANDLE_NONE;
static uint16_t s_data_handle;

// 커스텀 16-bit UUID: 서비스 0xA7E0 / 데이터 0xA7E1(notify) / 제어 0xA7E2(write)
static const ble_uuid16_t SVC_UUID  = BLE_UUID16_INIT(0xA7E0);
static const ble_uuid16_t DATA_UUID = BLE_UUID16_INIT(0xA7E1);
static const ble_uuid16_t CTRL_UUID = BLE_UUID16_INIT(0xA7E2);

// 제어 명령: "L1"=학습 on, "L0"=off, "A<id8hex>,<wheel0-3>"=ID→바퀴 할당
static int ctrl_write_cb(uint16_t ch, uint16_t ah,
                         struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    char buf[32] = {0};
    int n = OS_MBUF_PKTLEN(ctxt->om);
    if (n >= (int)sizeof(buf)) n = sizeof(buf) - 1;
    ble_hs_mbuf_to_flat(ctxt->om, buf, n, NULL);

    if (!strncmp(buf, "L1", 2))       reg_learn_mode(true);
    else if (!strncmp(buf, "L0", 2))  reg_learn_mode(false);
    else if (buf[0] == 'A') {
        uint32_t id = strtoul(buf + 1, NULL, 16);
        char *comma = strchr(buf, ',');
        if (comma) reg_assign(id, (wheel_t)atoi(comma + 1));
    }
    return 0;
}

static const struct ble_gatt_svc_def GATT_SVCS[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &SVC_UUID.u,
        .characteristics = (struct ble_gatt_chr_def[]){
            { .uuid = &DATA_UUID.u, .flags = BLE_GATT_CHR_F_NOTIFY, .val_handle = &s_data_handle },
            { .uuid = &CTRL_UUID.u, .flags = BLE_GATT_CHR_F_WRITE,  .access_cb = ctrl_write_cb },
            { 0 },
        },
    },
    { 0 },
};

static void start_adv(void);

static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        s_conn = (ev->connect.status == 0) ? ev->connect.conn_handle : BLE_HS_CONN_HANDLE_NONE;
        if (ev->connect.status != 0) start_adv();
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        s_conn = BLE_HS_CONN_HANDLE_NONE;
        start_adv();
        break;
    default: break;
    }
    return 0;
}

static void start_adv(void)
{
    struct ble_gap_adv_params adv = {0};
    adv.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv.disc_mode = BLE_GAP_DISC_MODE_GEN;
    uint8_t addr_type;
    ble_hs_id_infer_auto(0, &addr_type);
    ble_gap_adv_start(addr_type, NULL, BLE_HS_FOREVER, &adv, gap_cb, NULL);
    ESP_LOGI(TAG, "광고 시작 (TPMS-ESP32)");
}

static void on_sync(void)  { start_adv(); }
static void host_task(void *p) { nimble_port_run(); nimble_port_freertos_deinit(); }

void ble_begin(void)
{
    nimble_port_init();
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(GATT_SVCS);
    ble_gatts_add_svcs(GATT_SVCS);
    ble_svc_gap_device_name_set("TPMS-ESP32");
    ble_hs_cfg.sync_cb = on_sync;
    nimble_port_freertos_init(host_task);
}

void ble_notify(const tpms_reading_t wheels[4])
{
    if (s_conn == BLE_HS_CONN_HANDLE_NONE) return;
    // payload: 4 x [int16 kPa*10 (LE), int8 ℃] = 12 bytes  (앱과 합의한 포맷)
    uint8_t buf[12];
    for (int i = 0; i < 4; i++) {
        int16_t p = (int16_t)(wheels[i].pressure_kPa * 10);
        buf[i*3+0] = p & 0xFF;
        buf[i*3+1] = (p >> 8) & 0xFF;
        buf[i*3+2] = (int8_t)wheels[i].temperature_C;
    }
    struct os_mbuf *om = ble_hs_mbuf_from_flat(buf, sizeof(buf));
    ble_gatts_notify_custom(s_conn, s_data_handle, om);
}
