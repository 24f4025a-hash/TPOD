// Separate low-power diagnostic firmware.
//
// Keep the production body firmware in ble_adpcm_mic.cpp untouched. This file
// is compiled only by the m5stack-stamps3-bat-power-diag PlatformIO environment,
// with power-saving and button-assignment flags supplied from platformio.ini.
#include "ble_adpcm_mic.cpp"
