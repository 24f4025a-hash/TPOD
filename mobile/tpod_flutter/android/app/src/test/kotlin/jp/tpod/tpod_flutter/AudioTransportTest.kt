package jp.tpod.tpod_flutter

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class AudioTransportTest {
    @Test
    fun receiverUsesStartSampleCountAndReturnsOneRecording() {
        val receiver = TpodAdpcmReceiver()
        assertNull(receiver.accept(controlPacket(type = 1, recordingId = 7, totalSamples = 6)))
        assertNull(receiver.accept(dataPacket(sampleCount = 6)))

        val decoded = receiver.accept(controlPacket(type = 3, recordingId = 7, totalSamples = 6))
        assertNotNull(decoded)
        assertEquals(6, decoded!!.size)
        assertTrue(decoded.all(Float::isFinite))

        assertNull(receiver.accept(controlPacket(type = 3, recordingId = 7, totalSamples = 6)))
    }

    @Test
    fun receiverIgnoresMismatchedEndPacket() {
        val receiver = TpodAdpcmReceiver()
        receiver.accept(controlPacket(type = 1, recordingId = 9, totalSamples = 2))
        receiver.accept(dataPacket(sampleCount = 2))
        assertNull(receiver.accept(controlPacket(type = 3, recordingId = 10, totalSamples = 2)))
        assertEquals(2, receiver.accept(controlPacket(type = 3, recordingId = 9, totalSamples = 2))!!.size)
    }

    private fun controlPacket(type: Int, recordingId: Int, totalSamples: Int): ByteArray =
        commonPacket(type = type, sequence = recordingId, sampleCount = 16_000, payloadBytes = 12).also {
            writeLe32(it, 16, totalSamples)
        }

    private fun dataPacket(sampleCount: Int): ByteArray =
        commonPacket(type = 2, sequence = 0, sampleCount = sampleCount, payloadBytes = (sampleCount + 1) / 2).also {
            it[13] = 0
            it[14] = 1 // gain Q8 = 1.0
        }

    private fun commonPacket(type: Int, sequence: Int, sampleCount: Int, payloadBytes: Int): ByteArray =
        ByteArray(16 + payloadBytes).also {
            it[0] = 'A'.code.toByte()
            it[1] = 'D'.code.toByte()
            it[2] = 'P'.code.toByte()
            it[3] = '1'.code.toByte()
            it[4] = type.toByte()
            it[5] = 1
            writeLe16(it, 6, sequence)
            writeLe16(it, 8, sampleCount)
            it[15] = payloadBytes.toByte()
        }

    private fun writeLe16(target: ByteArray, offset: Int, value: Int) {
        target[offset] = value.toByte()
        target[offset + 1] = (value ushr 8).toByte()
    }

    private fun writeLe32(target: ByteArray, offset: Int, value: Int) {
        target[offset] = value.toByte()
        target[offset + 1] = (value ushr 8).toByte()
        target[offset + 2] = (value ushr 16).toByte()
        target[offset + 3] = (value ushr 24).toByte()
    }
}
