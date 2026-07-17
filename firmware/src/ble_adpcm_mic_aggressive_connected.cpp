// Separate aggressive connected-sleep firmware.
//
// Production firmware in ble_adpcm_mic.cpp stays untouched. This entrypoint
// compiles the isolated aggressive-power core with connected BLE sleep enabled.
#define TPOD_AGGRESSIVE_CONNECTED_ENTRY 1
#include "ble_adpcm_mic_aggressive_core.cpp"
