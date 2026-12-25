// BLE(NimBLE) GATT — 센서별 검색 알림 + 제어(등록/수정).
// 광고에 이름+서비스 UUID 를 실어 Web Bluetooth 가 찾을 수 있게 한다.
// NOTE: NimBLE 호스트 API 이름/시그니처는 IDF 버전에 따라 다를 수 있음(bleprph 예제 기준).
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
static void (*s_conn_cb)(void) = NULL;

// 커스텀 16-bit UUID: 서비스 0xA7E0 / 데이터 0xA7E1(notify) / 제어 0xA7E2(write)
static const ble_uuid16_t SVC_UUID  = BLE_UUID16_INIT(0xA7E0);
static const ble_uuid16_t DATA_UUID = BLE_UUID16_INIT(0xA7E1);
static const ble_uuid16_t CTRL_UUID = BLE_UUID16_INIT(0xA7E2);

// 제어 명령(ASCII):
//   "L1"/"L0"          : 공기압 빼기 학습 on/off
//   "A<id8hex>,<0-3>"  : ID → 바퀴 지정/수정 (0=FL,1=FR,2=RL,3=RR)
//   "C<id8hex>"        : 해당 ID 바퀴 지정 해제
static int ctrl_write_cb(uint16_t ch, uint16_t ah,
                         struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    char buf[40] = {0};
    int n = OS_MBUF_PKTLEN(ctxt->om);
    if (n >= (int)sizeof(buf)) n = sizeof(buf) - 1;
    ble_hs_mbuf_to_flat(ctxt->om, buf, n, NULL);

    if (!strncmp(buf, "L1", 2))      reg_learn_mode(true);
    else if (!strncmp(buf, "L0", 2)) reg_learn_mode(false);
    else if (buf[0] == 'A') {
        uint32_t id = strtoul(buf + 1, NULL, 16);
        char *comma = strchr(buf, ',');
        if (comma) reg_assign(id, (wheel_t)atoi(comma + 1));
    }
    else if (buf[0] == 'C') {
        reg_clear(strtoul(buf + 1, NULL, 16));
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

static void set_adv_fields(void)
{
    struct ble_hs_adv_fields f = {0};
    f.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    f.name = (uint8_t *)"TPMS-ESP32";
    f.name_len = 10;
    f.name_is_complete = 1;
    static ble_uuid16_t u16[1];
    u16[0] = SVC_UUID;
    f.uuids16 = u16;
    f.num_uuids16 = 1;
    f.uuids16_is_complete = 1;
    ble_gap_adv_set_fields(&f);
}

static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (ev->connect.status == 0) {
            s_conn = ev->connect.conn_handle;
            if (s_conn_cb) s_conn_cb();      // 현재 센서 목록 즉시 전송
        } else {
            s_conn = BLE_HS_CONN_HANDLE_NONE;
            start_adv();
        }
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

static void on_sync(void) { set_adv_fields(); start_adv(); }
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

void ble_set_connect_cb(void (*cb)(void)) { s_conn_cb = cb; }

// payload 9바이트(LE): id(4) | kPa*10 int16(2) | temp int8(1) | rssi int8(1) | wheel uint8(1)
void ble_notify_sensor(const tpms_reading_t *r, wheel_t w)
{
    if (s_conn == BLE_HS_CONN_HANDLE_NONE) return;
    uint8_t b[9];
    b[0] = r->id & 0xFF; b[1] = (r->id >> 8) & 0xFF;
    b[2] = (r->id >> 16) & 0xFF; b[3] = (r->id >> 24) & 0xFF;
    int16_t p = (int16_t)(r->pressure_kPa * 10);
    b[4] = p & 0xFF; b[5] = (p >> 8) & 0xFF;
    b[6] = (int8_t)r->temperature_C;
    b[7] = r->rssi;
    b[8] = (uint8_t)w;
    struct os_mbuf *om = ble_hs_mbuf_from_flat(b, sizeof(b));
    ble_gatts_notify_custom(s_conn, s_data_handle, om);
}
