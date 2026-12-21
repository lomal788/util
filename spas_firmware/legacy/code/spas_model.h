#ifndef SPAS_MODEL_H
#define SPAS_MODEL_H
/* Offline PC library, K3 YD SPAS 96880-A7000. No target entry point. */
#include "Boot/boot.h"
#include "CanCore/can_core.h"
#include "CanCore/network.h"
#include "Gear/spas_gear.h"
#include "StockStudy/stock_model.h"
#include "StockStudy2/spas_more.h"
#include "StockStudy2/flow.h"
#include "StockStudy2/choices.h"
#include "StockStudy3/search.h"
#include "StockStudy4/odometry.h"
#include "DiagnosticStudy/diagnostic.h"
#include "SensorMap/sensor_display.h"
enum { SPAS_P_BYTES=393216, SPAS_D_BYTES=32768, SPAS_RAM_BYTES=65536 };
extern const uint8_t spas_dflash[SPAS_D_BYTES];
#endif
