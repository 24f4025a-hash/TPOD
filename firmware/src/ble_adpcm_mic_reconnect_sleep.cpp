// Separate aggressive reconnect-sleep firmware.
//
// Production firmware in ble_adpcm_mic.cpp stays untouched. This entrypoint
// compiles the isolated aggressive-power core with intentional BLE disconnects
// for lower idle power.
#define TPOD_RECONNECT_SLEEP_ENTRY 1
#include "ble_adpcm_mic_aggressive_core.cpp"
