package jp.tpod.tpod_flutter

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class BatteryLogicTest {
    @Test
    fun explicitBatteryModeWinsOverResidualVin() {
        assertFalse(
            batteryExternalPowerState(
                mode = "battery",
                source = "unknown",
                vinMv = 0,
                fiveVoltMv = 4380,
            ),
        )
    }

    @Test
    fun explicitChargingModeWinsWhenVoltageFieldIsMissing() {
        assertTrue(
            batteryExternalPowerState(
                mode = "charging",
                source = "unknown",
                vinMv = 0,
                fiveVoltMv = 0,
            ),
        )
    }

    @Test
    fun batteryProfileMatchesTheInstalledCell() {
        assertEquals(3.7, tpodBatteryNominalVoltage, 0.001)
        assertEquals(800.0, tpodBatteryCapacityMah, 0.001)
        assertEquals(2.96, tpodBatteryEnergyWh, 0.001)
        assertEquals(60.9375, tpodChargeBulkPercentPerHour, 0.001)
        assertEquals(15.234375, tpodChargeTaperPercentPerHour, 0.001)
    }

    @Test
    fun chargingEstimateUses800MahBulkThenTaperRate() {
        assertEquals(75.9375, estimatedChargingPercent(15.0, 60L * 60L * 1000L), 0.001)
        assertEquals(100.0, estimatedChargingPercent(0.0, 158L * 60L * 1000L), 0.001)
    }

    @Test
    fun chargingSyncFollowsPlausibleDeviceValueButRejectsRailSpike() {
        assertEquals(74.0, reconcileChargingPercentWithDevice(73.5, 74), 0.001)
        assertEquals(75.5, reconcileChargingPercentWithDevice(75.5, 74), 0.001)
        assertEquals(41.0, reconcileChargingPercentWithDevice(41.0, 96), 0.001)
    }

    @Test
    fun runtimePercentUsesLearnedFullRuntime() {
        assertEquals(1344, runtimeMinutesForPercent(100.0))
        assertEquals(860, runtimeMinutesForPercent(86.0, 6.0))
        assertEquals(1200, runtimeMinutesForPercent(100.0, 5.0))
        assertEquals(1800, runtimeMinutesForPercent(100.0, 0.1))
        assertEquals(480, runtimeMinutesForPercent(100.0, 50.0))
    }

    @Test
    fun chargingWithoutUnpluggedHistoryStaysUnknown() {
        assertEquals(null, chargingStartPercent(null, false, null, null))
        assertEquals(22.0, chargingStartPercent(null, false, 22.0, null)!!, 0.001)
        assertEquals(37.0, chargingStartPercent(37.0, true, 22.0, 18.0)!!, 0.001)
    }

    @Test
    fun phoneAndFirmwareUseTheSamePublishedVoltageCurve() {
        assertEquals(100.0, tpodBatteryPercentForVoltage(4200), 0.001)
        assertEquals(88.0, tpodBatteryPercentForVoltage(4000), 0.001)
        assertEquals(55.0, tpodBatteryPercentForVoltage(3850), 0.001)
        assertEquals(35.0, tpodBatteryPercentForVoltage(3800), 0.001)
        assertEquals(0.0, tpodBatteryPercentForVoltage(3300), 0.001)
        assertEquals(3850, tpodBatteryVoltageForPercent(55.0))
    }

    @Test
    fun dischargeSlewLimiterPreventsAnInstantUnplugDrop() {
        assertEquals(79.0, minimumPlausibleDischargePercent(80.0, 0L), 0.001)
        assertEquals(66.0, minimumPlausibleDischargePercent(80.0, 60L * 60L * 1000L), 0.001)
    }

    @Test
    fun chargingTelemetryUsesTheDevicePercentInsteadOfTheOldPhoneEstimate() {
        val battery = parseBatteryTelemetry(
            "BAT|vbat=4148|vin=0|5v=5080|src=unknown|mode=charging|" +
                "pct=81|body_pct=81|tpod_pct=81|raw_pct=81|phone_pct=16",
        )

        assertEquals(81, battery?.firmwarePercent)
    }

    @Test
    fun onlyBatteryModeUsesTheDeviceVoltagePercentAsTheCanonicalEstimate() {
        val onBattery = BatteryTelemetry(3814, 0, 0, "bat", "battery", firmwarePercent = 41)
        val charging = BatteryTelemetry(4158, 0, 5058, "unknown", "charging", firmwarePercent = 96)

        assertTrue(shouldUseDeviceBatteryPercent(onBattery))
        assertFalse(shouldUseDeviceBatteryPercent(charging))
    }
}
