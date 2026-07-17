// Separate charge-current test firmware.
//
// Keep the production body firmware in ble_adpcm_mic.cpp untouched. This file
// is compiled only by the m5stack-stamps3-bat-charge-test PlatformIO environment,
// with charging-test flags supplied from platformio.ini.
#include "ble_adpcm_mic.cpp"
