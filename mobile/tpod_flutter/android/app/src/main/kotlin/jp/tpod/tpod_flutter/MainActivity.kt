package jp.tpod.tpod_flutter

import android.Manifest
import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.SearchManager
import android.app.Service
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothGattService
import android.bluetooth.BluetoothManager
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.ActivityNotFoundException
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.ServiceConnection
import android.content.pm.PackageManager
import android.media.AudioFormat
import android.media.AudioRecord
import android.media.MediaRecorder
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Message
import android.os.Messenger
import android.os.ParcelUuid
import android.os.IBinder
import android.os.SystemClock
import android.util.Log
import com.k2fsa.sherpa.onnx.FeatureConfig
import com.k2fsa.sherpa.onnx.OfflineModelConfig
import com.k2fsa.sherpa.onnx.OfflineRecognizer
import com.k2fsa.sherpa.onnx.OfflineRecognizerConfig
import com.k2fsa.sherpa.onnx.OfflineSenseVoiceModelConfig
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.EventChannel
import io.flutter.plugin.common.MethodChannel
import java.io.File
import java.nio.charset.Charset
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Date
import java.util.Locale
import java.util.TimeZone
import java.util.UUID
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicLong
import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt
import kotlin.math.sqrt

internal fun normalizeTpodLanguage(raw: String?, fallback: String = "en"): String {
    val normalizedFallback = if (fallback.lowercase(Locale.US).startsWith("ja")) "ja" else "en"
    return when {
        raw?.lowercase(Locale.US)?.startsWith("ja") == true -> "ja"
        raw?.lowercase(Locale.US)?.startsWith("en") == true -> "en"
        else -> normalizedFallback
    }
}

internal fun tpodScreenState(state: String, language: String): String =
    "${cleanField(state, 12).lowercase(Locale.US)}:${normalizeTpodLanguage(language)}"

internal fun tpodLanguageCommand(language: String): String =
    "TPODLANG|${normalizeTpodLanguage(language)}"

internal fun shouldSupersedeQueuedTpodPayload(queued: String, incoming: String): Boolean {
    val replaceablePrefix = when {
        incoming.startsWith("TPODSHARD|") -> "TPODSHARD|"
        incoming.startsWith("TPODLANG|") -> "TPODLANG|"
        else -> return false
    }
    return queued.startsWith(replaceablePrefix)
}

private object TpodRuntime {
    private val lock = Any()
    private var engine: TpodNativeEngine? = null
    private var eventListener: ((Map<String, Any?>) -> Unit)? = null

    fun engine(context: Context): TpodNativeEngine = synchronized(lock) {
        engine ?: TpodNativeEngine(context.applicationContext) { event ->
            synchronized(lock) { eventListener }?.invoke(event)
        }.also { engine = it }
    }

    fun setEventListener(listener: ((Map<String, Any?>) -> Unit)?) {
        synchronized(lock) { eventListener = listener }
    }
}

class TpodForegroundService : Service() {
    override fun onCreate() {
        super.onCreate()
        val channel = NotificationChannel(
            notificationChannelId,
            "TPOD Connection",
            NotificationManager.IMPORTANCE_LOW,
        )
        getSystemService(NotificationManager::class.java).createNotificationChannel(channel)
        val notification = Notification.Builder(this, notificationChannelId)
            .setSmallIcon(android.R.drawable.stat_sys_data_bluetooth)
            .setContentTitle("TPOD active")
            .setContentText("Listening for TPOD tasks")
            .setOngoing(true)
            .build()
        startForeground(notificationId, notification)
        TpodRuntime.engine(applicationContext).initialize()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        TpodRuntime.engine(applicationContext).initialize()
        return START_STICKY
    }

    override fun onBind(intent: Intent?): IBinder? = null

    companion object {
        private const val notificationChannelId = "tpod_connection"
        private const val notificationId = 2201
    }
}

class MainActivity : FlutterActivity() {
    private val mainHandler = Handler(Looper.getMainLooper())
    private val nativeChannelName = "tpod/native"
    private val eventChannelName = "tpod/events"
    private var eventSink: EventChannel.EventSink? = null
    private var engine: TpodNativeEngine? = null
    private var permissionResult: MethodChannel.Result? = null
    private var foregroundServiceStarted = false

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)
        engine = TpodRuntime.engine(applicationContext)
        TpodRuntime.setEventListener { event ->
            mainHandler.post { eventSink?.success(event) }
        }

        MethodChannel(flutterEngine.dartExecutor.binaryMessenger, nativeChannelName)
            .setMethodCallHandler { call, result ->
                val activeEngine = engine ?: run {
                    result.error("engine_unavailable", "TPOD engine is not ready", null)
                    return@setMethodCallHandler
                }
                when (call.method) {
                    "initialize" -> {
                        activeEngine.initialize()
                        result.success(activeEngine.snapshot())
                    }
                    "requestPermissions" -> requestNeededPermissions(result)
                    "startVoice" -> result.success(activeEngine.startVoice())
                    "stopVoice" -> result.success(activeEngine.stopVoice())
                    "cancelConfirm" -> result.success(activeEngine.cancelPendingConfirm())
                    "submitText" -> {
                        val text = call.argument<String>("text").orEmpty()
                        activeEngine.analyzeText(text, source = "text")
                        result.success(mapOf("accepted" to true))
                    }
                    "addCalendarTask" -> {
                        val task = call.argument<String>("task").orEmpty()
                        val scheduledAt = call.argument<Number>("scheduledAt")?.toLong() ?: 0L
                        result.success(activeEngine.addCalendarTask(task, scheduledAt))
                    }
                    "deleteTask" -> {
                        activeEngine.deleteTask(call.argument<String>("id").orEmpty())
                        result.success(mapOf("accepted" to true))
                    }
                    "updateTask" -> {
                        result.success(
                            activeEngine.updateTask(
                                call.argument<String>("id").orEmpty(),
                                call.argument<String>("task").orEmpty(),
                            ),
                        )
                    }
                    "reconnect" -> {
                        activeEngine.reconnect()
                        result.success(mapOf("accepted" to true))
                    }
                    "resetLcd" -> {
                        result.success(activeEngine.resetLcd())
                    }
                    "batteryLog" -> {
                        result.success(activeEngine.batteryLog())
                    }
                    "clearBatteryLog" -> {
                        result.success(activeEngine.clearBatteryLog())
                    }
                    "setLanguage" -> {
                        result.success(activeEngine.setLanguage(call.argument<String>("language")))
                    }
                    "pairFromQr" -> {
                        result.success(activeEngine.pairFromQr(call.argument<String>("payload").orEmpty()))
                    }
                    "snapshot" -> result.success(activeEngine.snapshot())
                    else -> result.notImplemented()
                }
            }

        EventChannel(flutterEngine.dartExecutor.binaryMessenger, eventChannelName)
            .setStreamHandler(object : EventChannel.StreamHandler {
                override fun onListen(arguments: Any?, events: EventChannel.EventSink?) {
                    eventSink = events
                    TpodRuntime.setEventListener { event ->
                        mainHandler.post { eventSink?.success(event) }
                    }
                    events?.success(engine?.snapshot())
                }

                override fun onCancel(arguments: Any?) {
                    eventSink = null
                    TpodRuntime.setEventListener(null)
                }
            })
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestNeededPermissions(null)
    }

    override fun onDestroy() {
        TpodRuntime.setEventListener(null)
        super.onDestroy()
    }

    private fun neededPermissions(): Array<String> {
        val permissions = mutableListOf(Manifest.permission.RECORD_AUDIO)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            permissions += Manifest.permission.BLUETOOTH_SCAN
            permissions += Manifest.permission.BLUETOOTH_CONNECT
        } else {
            permissions += Manifest.permission.ACCESS_FINE_LOCATION
        }
        return permissions.filter {
            checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED
        }.toTypedArray()
    }

    private fun requestNeededPermissions(result: MethodChannel.Result?) {
        val missing = neededPermissions()
        if (missing.isEmpty()) {
            startTpodForegroundServiceIfPermitted()
            result?.success(mapOf("granted" to true))
            return
        }
        permissionResult = result
        requestPermissions(missing, 1907)
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray,
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == 1907) {
            val granted = grantResults.all { it == PackageManager.PERMISSION_GRANTED }
            if (granted) {
                startTpodForegroundServiceIfPermitted()
            }
            permissionResult?.success(mapOf("granted" to granted))
            permissionResult = null
        }
    }

    private fun startTpodForegroundServiceIfPermitted() {
        if (foregroundServiceStarted) return
        if (neededPermissions().isNotEmpty()) {
            return
        }
        foregroundServiceStarted = true
        startForegroundService(Intent(this, TpodForegroundService::class.java))
    }
}

private data class TpodTask(
    val id: String,
    val task: String,
    val deadline: String,
    val scheduledAtMillis: Long? = null,
    val scheduledHasTime: Boolean = false,
) {
    val label: String
        get() {
            val schedule = scheduledAtMillis?.let { millis ->
                val pattern = if (scheduledHasTime) "MM/dd/HH:mm" else "MM/dd"
                SimpleDateFormat(pattern, Locale.JAPAN).format(Date(millis))
            } ?: deadline
            return if (schedule.isBlank()) task else "$task  $schedule"
        }

    fun deviceLabel(maxCells: Int, maxBytes: Int): String {
        val schedule = compactDeviceSchedule(scheduledAtMillis, scheduledHasTime, deadline)
        val body = compactDeviceTaskText(task)
        if (schedule.isBlank()) return fitDisplayMiddle(body, maxCells, maxBytes)
        val scheduleSuffix = " $schedule"
        val scheduleCells = displayCellWidth(scheduleSuffix)
        val bodyBudget = maxBytes - scheduleSuffix.toByteArray(Charset.forName("UTF-8")).size
        val bodyCells = maxCells - scheduleCells
        if (bodyBudget <= 4 || bodyCells <= 4) {
            return fitDisplayMiddle("$body$scheduleSuffix", maxCells, maxBytes)
        }
        val fittedBody = fitDisplayMiddle(body, bodyCells, bodyBudget)
        return if (fittedBody.isBlank()) {
            fitDisplayMiddle(schedule, maxCells, maxBytes)
        } else {
            "$fittedBody$scheduleSuffix".trim()
        }
    }

    fun toMap() = mapOf(
        "id" to id,
        "task" to task,
        "deadline" to deadline,
        "scheduledAt" to scheduledAtMillis,
        "scheduledHasTime" to scheduledHasTime,
        "label" to label,
    )
}

private fun compactDeviceSchedule(
    scheduledAtMillis: Long?,
    scheduledHasTime: Boolean,
    deadline: String,
): String {
    scheduledAtMillis?.let { millis ->
        if (!scheduledHasTime) return SimpleDateFormat("M/d", Locale.JAPAN).format(Date(millis))
        val now = Calendar.getInstance(Locale.JAPAN)
        val target = Calendar.getInstance(Locale.JAPAN).apply { timeInMillis = millis }
        val sameDay = now.get(Calendar.YEAR) == target.get(Calendar.YEAR) &&
            now.get(Calendar.DAY_OF_YEAR) == target.get(Calendar.DAY_OF_YEAR)
        val pattern = if (sameDay) "HH:mm" else "M/d HH:mm"
        return SimpleDateFormat(pattern, Locale.JAPAN).format(Date(millis))
    }
    return deadline
        .replace(" ", "")
        .replace("今日", "")
        .replace("本日", "")
        .trim()
}

private fun compactDeviceTaskText(value: String): String {
    val stripped = stripTaskSchedulePhrases(value)
    var out = cleanField(stripped.ifBlank { value }, 80)
    out = Regex("(してください|して下さい|お願いします|しておいて|しておく|すること)$").replace(out, "")
    out = Regex("\\s+").replace(out, " ").trim(' ', '　', '。')
    return out.ifBlank { cleanField(value, 80) }
}

private const val TPOD_SCREEN_WIDTH_PX = 240
private const val TPOD_TASK_TOP_PX = 76
private const val TPOD_TASK_BOTTOM_PX = 232
private const val TPOD_TASK_ROW_HEIGHT_PX = 17
private const val TPOD_TASK_DRAW_LINE_HEIGHT_PX = 14
private const val TPOD_SELECTED_MARKER_WIDTH_PX = 11
private const val TPOD_HALF_CELL_WIDTH_PX = 6
private const val TPOD_ROUND_DISPLAY_RADIUS_PX = 112.0

private fun deviceTaskVisibleRowCount(): Int =
    ((TPOD_TASK_BOTTOM_PX - TPOD_TASK_TOP_PX) / TPOD_TASK_ROW_HEIGHT_PX).coerceAtLeast(1)

private fun deviceTaskLineCellBudget(rowIndex: Int): Int {
    val y = TPOD_TASK_TOP_PX + rowIndex * TPOD_TASK_ROW_HEIGHT_PX
    val lineWidth = (roundDisplayBandWidthPx(y, TPOD_TASK_DRAW_LINE_HEIGHT_PX) - TPOD_SELECTED_MARKER_WIDTH_PX)
        .coerceAtLeast(48)
    return (lineWidth / TPOD_HALF_CELL_WIDTH_PX).coerceAtLeast(8)
}

private fun roundDisplayBandWidthPx(y: Int, lineHeight: Int): Int {
    val center = (TPOD_SCREEN_WIDTH_PX - 1) * 0.5
    val yy = (y + lineHeight * 0.5) - center
    val inside = TPOD_ROUND_DISPLAY_RADIUS_PX * TPOD_ROUND_DISPLAY_RADIUS_PX - yy * yy
    val half = if (inside > 0.0) sqrt(inside) else 0.0
    val x = max(4, (center - half).toInt() + 4)
    val right = min(TPOD_SCREEN_WIDTH_PX - 4, (center + half).toInt() - 4)
    return max(8, right - x)
}

private fun fitDisplayMiddle(value: String, maxCells: Int, maxBytes: Int): String {
    val clean = Regex("\\s+").replace(value.trim(), " ")
    if (maxCells <= 0 || maxBytes <= 0) return ""
    if (fitsDisplayBudget(clean, maxCells, maxBytes)) return clean

    val dense = clean
        .replace(Regex("[\\s　]+"), "")
        .replace(Regex("(してください|して下さい|お願いします|しておいて|しておく|すること)$"), "")
    if (fitsDisplayBudget(dense, maxCells, maxBytes)) return dense

    val suffix = "..."
    val suffixCells = displayCellWidth(suffix)
    val suffixBytes = suffix.toByteArray(Charset.forName("UTF-8")).size
    if (maxCells <= suffixCells || maxBytes <= suffixBytes) {
        return truncateDisplayUtf8(dense, maxCells, maxBytes)
    }

    val chars = dense.toList()
    val head = StringBuilder()
    val tail = StringBuilder()
    var start = 0
    var end = chars.lastIndex
    var usedCells = suffixCells
    var usedBytes = suffixBytes
    var takeHead = true
    while (start <= end) {
        val char = if (takeHead) chars[start] else chars[end]
        val charCells = displayCellWidth(char)
        val charBytes = char.toString().toByteArray(Charset.forName("UTF-8")).size
        if (usedCells + charCells > maxCells || usedBytes + charBytes > maxBytes) break
        if (takeHead) {
            head.append(char)
            start += 1
        } else {
            tail.insert(0, char)
            end -= 1
        }
        usedCells += charCells
        usedBytes += charBytes
        takeHead = !takeHead
    }
    val fitted = "${head}$suffix$tail"
    return fitted.takeIf { it != suffix } ?: truncateDisplayUtf8(dense, maxCells, maxBytes)
}

private fun fitsDisplayBudget(value: String, maxCells: Int, maxBytes: Int): Boolean =
    displayCellWidth(value) <= maxCells && value.toByteArray(Charset.forName("UTF-8")).size <= maxBytes

private fun truncateDisplayUtf8(text: String, maxCells: Int, maxBytes: Int): String {
    val builder = StringBuilder()
    var usedCells = 0
    var usedBytes = 0
    for (char in text) {
        val charCells = displayCellWidth(char)
        val charBytes = char.toString().toByteArray(Charset.forName("UTF-8")).size
        if (usedCells + charCells > maxCells || usedBytes + charBytes > maxBytes) break
        builder.append(char)
        usedCells += charCells
        usedBytes += charBytes
    }
    return builder.toString()
}

private fun displayCellWidth(value: String): Int = value.sumOf { displayCellWidth(it) }

private fun displayCellWidth(char: Char): Int = when {
    char <= '\u007f' -> 1
    char in '\uff61'..'\uff9f' -> 1
    char.isWhitespace() -> 1
    else -> 2
}

private fun fitUtf8Middle(value: String, maxBytes: Int): String {
    val clean = Regex("\\s+").replace(value.trim(), " ")
    if (maxBytes <= 0) return ""
    if (clean.toByteArray(Charset.forName("UTF-8")).size <= maxBytes) return clean
    val dense = clean
        .replace(Regex("[\\s　]+"), "")
        .replace(Regex("(してください|して下さい|お願いします|しておいて|しておく|すること)$"), "")
    if (dense.toByteArray(Charset.forName("UTF-8")).size <= maxBytes) return dense
    val suffix = "..."
    val suffixBytes = suffix.toByteArray(Charset.forName("UTF-8")).size
    if (maxBytes <= suffixBytes) return truncateUtf8(dense, maxBytes)

    val chars = dense.toList()
    val head = StringBuilder()
    val tail = StringBuilder()
    var start = 0
    var end = chars.lastIndex
    var used = suffixBytes
    var takeHead = true
    while (start <= end) {
        val char = if (takeHead) chars[start] else chars[end]
        val bytes = char.toString().toByteArray(Charset.forName("UTF-8")).size
        if (used + bytes > maxBytes) break
        if (takeHead) {
            head.append(char)
            start += 1
        } else {
            tail.insert(0, char)
            end -= 1
        }
        used += bytes
        takeHead = !takeHead
    }
    val fitted = "${head}$suffix${tail}"
    return fitted.takeIf { it != suffix } ?: truncateUtf8(dense, maxBytes)
}

internal class TpodAdpcmReceiver {
    private val indexTable = intArrayOf(-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8)
    private val stepTable = intArrayOf(
        7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
        50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253,
        279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166,
        1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
        4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289,
        16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
    )
    private val maxRecordingSamples = 16_000 * 12
    private var samples = FloatArray(0)
    private var writtenSamples = 0
    private var activeRecordingId: Int? = null
    private var deEmphasisPrev = 0f
    private var lpfPrev = 0f

    fun accept(packet: ByteArray): FloatArray? {
        if (!isPacket(packet)) return null
        when (packet[4].toInt() and 0xff) {
            1 -> {
                activeRecordingId = readLe16(packet, 6)
                val expectedSamples = if (packet.size >= 20) readLe32(packet, 16) else 0
                samples = if (expectedSamples in 1..maxRecordingSamples) {
                    FloatArray(expectedSamples)
                } else {
                    FloatArray(0)
                }
                writtenSamples = 0
                deEmphasisPrev = 0f
                lpfPrev = 0f
            }
            2 -> decodeData(packet)
            3 -> {
                val recordingId = readLe16(packet, 6)
                if (activeRecordingId != recordingId) return null
                val output = if (writtenSamples == samples.size) samples else samples.copyOf(writtenSamples)
                activeRecordingId = null
                samples = FloatArray(0)
                writtenSamples = 0
                deEmphasisPrev = 0f
                lpfPrev = 0f
                return output
            }
        }
        return null
    }

    private fun decodeData(packet: ByteArray) {
        if (activeRecordingId == null || packet.size < 16) return
        val sampleCount = readLe16(packet, 8)
        val payloadBytes = (sampleCount + 1) / 2
        if (sampleCount <= 0 || packet.size < 16 + payloadBytes) return
        if (!ensureSampleCapacity(writtenSamples + sampleCount)) return

        var predictor = readLe16(packet, 10).toShort().toInt()
        var index = (packet[12].toInt() and 0xff).coerceIn(0, 88)
        val gain = max(1f / 256f, readLe16(packet, 13) / 256f)
        for (sampleIndex in 0 until sampleCount) {
            val packed = packet[16 + sampleIndex / 2].toInt() and 0xff
            val code = if (sampleIndex % 2 == 0) packed ushr 4 else packed and 0x0f
            val step = stepTable[index]
            var delta = step ushr 3
            if (code and 4 != 0) delta += step
            if (code and 2 != 0) delta += step ushr 1
            if (code and 1 != 0) delta += step ushr 2
            predictor = if (code and 8 != 0) predictor - delta else predictor + delta
            predictor = predictor.coerceIn(-32768, 32767)
            index = (index + indexTable[code]).coerceIn(0, 88)
            val decoded = (predictor / 32768f) / gain
            val deEmphasized = decoded + 0.95f * deEmphasisPrev
            deEmphasisPrev = deEmphasized
            var smoothed = 0.75f * deEmphasized + 0.25f * lpfPrev
            lpfPrev = deEmphasized
            if (abs(smoothed) < 0.0008f) smoothed = 0f
            samples[writtenSamples + sampleIndex] = (smoothed * 8f).coerceIn(-1f, 1f)
        }
        writtenSamples += sampleCount
    }

    private fun ensureSampleCapacity(required: Int): Boolean {
        if (required < 0 || required > maxRecordingSamples) return false
        if (samples.size >= required) return true
        val grown = max(required, max(1024, samples.size * 2)).coerceAtMost(maxRecordingSamples)
        samples = samples.copyOf(grown)
        return samples.size >= required
    }

    companion object {
        fun isPacket(value: ByteArray): Boolean =
            value.size >= 16 && value[0] == 'A'.code.toByte() && value[1] == 'D'.code.toByte() &&
                value[2] == 'P'.code.toByte() && value[3] == '1'.code.toByte() && value[5] == 1.toByte()

        private fun readLe16(bytes: ByteArray, offset: Int): Int =
            (bytes[offset].toInt() and 0xff) or ((bytes[offset + 1].toInt() and 0xff) shl 8)

        private fun readLe32(bytes: ByteArray, offset: Int): Int =
            (bytes[offset].toInt() and 0xff) or
                ((bytes[offset + 1].toInt() and 0xff) shl 8) or
                ((bytes[offset + 2].toInt() and 0xff) shl 16) or
                ((bytes[offset + 3].toInt() and 0xff) shl 24)
    }
}

internal data class BatteryTelemetry(
    val vbatMv: Int,
    val vinMv: Int,
    val fiveVoltMv: Int,
    val source: String,
    val mode: String,
    val firmwarePercent: Int? = null,
    val runtimePercent: Int? = null,
    val remainingMinutes: Int? = null,
) {
    fun toMap(): Map<String, Any?> = mapOf(
        "vbatMv" to vbatMv,
        "vinMv" to vinMv,
        "fiveVoltMv" to fiveVoltMv,
        "source" to source,
        "mode" to mode,
        "pct" to (runtimePercent ?: firmwarePercent),
        "firmwarePercent" to firmwarePercent,
        "runtimePercent" to runtimePercent,
        "remainingMinutes" to remainingMinutes,
    )

    fun toEvent(): Map<String, Any?> = toMap() + mapOf("type" to "battery")
}

internal fun batteryExternalPowerState(
    mode: String,
    source: String,
    vinMv: Int,
    fiveVoltMv: Int,
): Boolean {
    return when (mode.lowercase(Locale.US)) {
        "charging", "charge", "charge_off", "usb", "full", "plugged" -> true
        "battery", "bat", "discharging" -> false
        else -> when (source.lowercase(Locale.US)) {
            "usb", "5vin", "5vinout", "external" -> true
            "bat", "battery" -> false
            else -> vinMv >= 4300 || fiveVoltMv >= 4300
        }
    }
}

internal fun shouldUseDeviceBatteryPercent(raw: BatteryTelemetry): Boolean =
    raw.firmwarePercent != null &&
        !batteryExternalPowerState(raw.mode, raw.source, raw.vinMv, raw.fiveVoltMv)

internal const val tpodBatteryNominalVoltage = 3.7
internal const val tpodBatteryCapacityMah = 800.0
internal const val tpodBatteryEnergyWh = 2.96
internal const val tpodFastChargeCurrentMa = 650.0
internal const val tpodChargeBulkEfficiency = 0.75
internal const val tpodChargeTaperRateRatio = 0.25
internal const val tpodDefaultRuntimeHours = 22.4
internal const val tpodReferenceAverageLoadMa = tpodBatteryCapacityMah / tpodDefaultRuntimeHours
internal const val tpodChargeBulkPercentPerHour =
    tpodFastChargeCurrentMa * tpodChargeBulkEfficiency / tpodBatteryCapacityMah * 100.0
internal const val tpodChargeTaperPercentPerHour =
    tpodChargeBulkPercentPerHour * tpodChargeTaperRateRatio

internal fun estimatedChargingPercent(
    startPercent: Double,
    elapsedMs: Long,
    bulkPercentPerHour: Double = tpodChargeBulkPercentPerHour,
    taperPercentPerHour: Double = tpodChargeTaperPercentPerHour,
    taperStartPercent: Double = 80.0,
): Double {
    val start = startPercent.coerceIn(0.0, 100.0)
    val hours = max(0L, elapsedMs) / 3_600_000.0
    val taperStart = taperStartPercent.coerceIn(start, 100.0)
    val bulkRate = bulkPercentPerHour.coerceAtLeast(0.1)
    val taperRate = taperPercentPerHour.coerceAtLeast(0.1)
    val hoursToTaper = ((taperStart - start) / bulkRate).coerceAtLeast(0.0)
    return if (hours <= hoursToTaper) {
        start + hours * bulkRate
    } else {
        taperStart + (hours - hoursToTaper) * taperRate
    }.coerceIn(start, 100.0)
}

internal fun reconcileChargingPercentWithDevice(
    estimatedPercent: Double,
    devicePercent: Int?,
    tolerancePercent: Double = 10.0,
): Double {
    val estimated = estimatedPercent.coerceIn(0.0, 100.0)
    val device = devicePercent?.coerceIn(0, 100)?.toDouble() ?: return estimated
    // A plausible device value can raise the phone to TPOD's current gauge,
    // but must not pull a progressing charge estimate back to the same value
    // on every telemetry update.
    return if (abs(device - estimated) <= tolerancePercent) max(device, estimated) else estimated
}

internal fun runtimeMinutesForPercent(percent: Double): Int =
    runtimeMinutesForPercent(percent, 100.0 / tpodDefaultRuntimeHours)

internal fun runtimeMinutesForPercent(percent: Double, dischargePercentPerHour: Double): Int {
    val safeRate = dischargePercentPerHour.coerceIn(100.0 / 30.0, 100.0 / 8.0)
    return (percent.coerceIn(0.0, 100.0) / safeRate * 60.0).roundToInt()
}

internal fun chargingStartPercent(
    previousPercent: Double?,
    previousIsRecent: Boolean,
    stableDischargePercent: Double?,
    loggedDischargePercent: Double?,
): Double? = previousPercent
    ?.takeIf { previousIsRecent }
    ?: stableDischargePercent
    ?: loggedDischargePercent

internal data class BatteryCurvePoint(
    val mv: Int,
    val percent: Double,
)

// This is deliberately the same curve as the device firmware. Keeping the
// interpolation points in lockstep prevents the phone and TPOD disagreeing
// after a reconnect.
internal val tpodBatteryCurve = listOf(
    BatteryCurvePoint(4200, 100.0),
    BatteryCurvePoint(4100, 96.0),
    BatteryCurvePoint(4050, 93.0),
    BatteryCurvePoint(4000, 88.0),
    BatteryCurvePoint(3950, 80.0),
    BatteryCurvePoint(3900, 68.0),
    BatteryCurvePoint(3850, 55.0),
    BatteryCurvePoint(3800, 35.0),
    BatteryCurvePoint(3750, 22.0),
    BatteryCurvePoint(3700, 12.0),
    BatteryCurvePoint(3650, 6.0),
    BatteryCurvePoint(3600, 3.0),
    BatteryCurvePoint(3500, 1.0),
    BatteryCurvePoint(3300, 0.0),
)

internal fun tpodBatteryPercentForVoltage(mv: Int): Double {
    if (mv >= tpodBatteryCurve.first().mv) return tpodBatteryCurve.first().percent
    if (mv <= tpodBatteryCurve.last().mv) return tpodBatteryCurve.last().percent
    tpodBatteryCurve.zipWithNext().forEach { (high, low) ->
        if (mv <= high.mv && mv >= low.mv) {
            val ratio = (mv - low.mv).toDouble() / (high.mv - low.mv).toDouble()
            return low.percent + (high.percent - low.percent) * ratio
        }
    }
    return 0.0
}

internal fun tpodBatteryVoltageForPercent(percent: Double): Int {
    val pct = percent.coerceIn(0.0, 100.0)
    if (pct >= tpodBatteryCurve.first().percent) return tpodBatteryCurve.first().mv
    if (pct <= tpodBatteryCurve.last().percent) return tpodBatteryCurve.last().mv
    tpodBatteryCurve.zipWithNext().forEach { (high, low) ->
        if (pct <= high.percent && pct >= low.percent) {
            val ratio = (pct - low.percent) / (high.percent - low.percent)
            return (low.mv + (high.mv - low.mv) * ratio).roundToInt()
        }
    }
    return tpodBatteryCurve.last().mv
}

// A LiPo voltage rebounds as soon as the charge rail or a transient load is
// removed. The gauge is a remaining-runtime estimate, so cap a downward step
// to a physically plausible maximum discharge rate instead of trusting one
// freshly sampled voltage.
internal fun minimumPlausibleDischargePercent(previousPercent: Double, elapsedMs: Long): Double {
    val elapsedHours = elapsedMs.coerceAtLeast(0L) / 3_600_000.0
    val maxDrop = max(1.0, elapsedHours * 14.0)
    return (previousPercent - maxDrop).coerceIn(0.0, 100.0)
}

private data class BatteryLogEntry(
    val timestampMs: Long,
    val timestamp: String,
    val percent: Int?,
    val firmwarePercent: Int?,
    val vbatMv: Int,
    val vinMv: Int,
    val fiveVoltMv: Int,
    val mode: String,
    val source: String,
    val remainingMinutes: Int?,
) {
    fun toMap(): Map<String, Any?> = mapOf(
        "timestampMs" to timestampMs,
        "timestamp" to timestamp,
        "pct" to percent,
        "firmwarePercent" to firmwarePercent,
        "vbatMv" to vbatMv,
        "vinMv" to vinMv,
        "fiveVoltMv" to fiveVoltMv,
        "mode" to mode,
        "source" to source,
        "remainingMinutes" to remainingMinutes,
    )

    fun toJson(): JSONObject = JSONObject().apply {
        put("timestampMs", timestampMs)
        put("timestamp", timestamp)
        put("pct", percent)
        put("firmwarePercent", firmwarePercent)
        put("vbatMv", vbatMv)
        put("vinMv", vinMv)
        put("fiveVoltMv", fiveVoltMv)
        put("mode", mode)
        put("source", source)
        put("remainingMinutes", remainingMinutes)
    }

    fun toCsvRow(): String = listOf(
        timestamp,
        timestampMs.toString(),
        percent?.toString().orEmpty(),
        firmwarePercent?.toString().orEmpty(),
        vbatMv.toString(),
        vinMv.toString(),
        fiveVoltMv.toString(),
        mode,
        source,
        remainingMinutes?.toString().orEmpty(),
    ).joinToString(",") { it.replace(",", " ") }

    companion object {
        fun fromJson(raw: JSONObject): BatteryLogEntry? {
            val timestampMs = raw.optLong("timestampMs", 0L)
            val timestamp = raw.optString("timestamp", "")
            val vbatMv = raw.optInt("vbatMv", 0)
            if (timestampMs <= 0L || timestamp.isBlank() || vbatMv <= 0) return null
            fun nullableInt(key: String): Int? =
                if (raw.isNull(key)) null else raw.optInt(key)
            return BatteryLogEntry(
                timestampMs = timestampMs,
                timestamp = timestamp,
                percent = nullableInt("pct"),
                firmwarePercent = nullableInt("firmwarePercent"),
                vbatMv = vbatMv,
                vinMv = raw.optInt("vinMv", 0),
                fiveVoltMv = raw.optInt("fiveVoltMv", 0),
                mode = raw.optString("mode", "unknown"),
                source = raw.optString("source", "unknown"),
                remainingMinutes = nullableInt("remainingMinutes"),
            )
        }
    }
}

private class BatterySampleLogger(context: Context) {
    private val preferences = context.getSharedPreferences("tpod_battery_log", Context.MODE_PRIVATE)
    private val maxEntries = 512
    private val minSampleGapMs = 60_000L
    private val csvFile = File(context.filesDir, "tpod_battery_log.csv")
    private var cachedEntries: MutableList<BatteryLogEntry>? = null
    private val timestampFormat = SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.JAPAN)

    @Synchronized
    fun record(battery: BatteryTelemetry): BatteryLogEntry? {
        val now = System.currentTimeMillis()
        val percent = battery.runtimePercent ?: battery.firmwarePercent
        val lastLoggedAt = preferences.getLong("last_logged_at", 0L)
        val lastVbat = preferences.getInt("last_vbat_mv", 0)
        val lastPercent = preferences.getInt("last_percent", Int.MIN_VALUE)
        if (now - lastLoggedAt < minSampleGapMs &&
            lastVbat == battery.vbatMv &&
            lastPercent == (percent ?: Int.MIN_VALUE)) {
            return null
        }

        val entry = BatteryLogEntry(
            timestampMs = now,
            timestamp = timestampFormat.format(Date(now)),
            percent = percent,
            firmwarePercent = battery.firmwarePercent,
            vbatMv = battery.vbatMv,
            vinMv = battery.vinMv,
            fiveVoltMv = battery.fiveVoltMv,
            mode = battery.mode,
            source = battery.source,
            remainingMinutes = battery.remainingMinutes,
        )
        val entries = loadEntries()
        entries += entry
        while (entries.size > maxEntries) {
            entries.removeAt(0)
        }
        persistEntries(entries)
        preferences.edit()
            .putLong("last_logged_at", now)
            .putInt("last_vbat_mv", battery.vbatMv)
            .putInt("last_percent", percent ?: Int.MIN_VALUE)
            .apply()
        return entry
    }

    @Synchronized
    fun snapshot(includeEntries: Boolean = false): Map<String, Any?> {
        val entries = loadEntries()
        return mapOf(
            "count" to entries.size,
            "maxEntries" to maxEntries,
            "path" to csvFile.absolutePath,
            "latest" to entries.lastOrNull()?.toMap(),
            "entries" to if (includeEntries) entries.map { it.toMap() } else null,
        )
    }

    @Synchronized
    fun clear(): Map<String, Any?> {
        cachedEntries = mutableListOf()
        preferences.edit().clear().apply()
        if (csvFile.exists()) {
            csvFile.delete()
        }
        return snapshot(includeEntries = true)
    }

    private fun loadEntries(): MutableList<BatteryLogEntry> {
        cachedEntries?.let { return it }
        val entries = mutableListOf<BatteryLogEntry>()
        val text = preferences.getString("entries", null)
        if (!text.isNullOrBlank()) {
            try {
                val array = JSONArray(text)
                for (index in 0 until array.length()) {
                    val entry = BatteryLogEntry.fromJson(array.optJSONObject(index) ?: continue)
                    if (entry != null) entries += entry
                }
            } catch (_: Exception) {
            }
        }
        cachedEntries = entries
        return entries
    }

    private fun persistEntries(entries: List<BatteryLogEntry>) {
        val array = JSONArray()
        entries.forEach { array.put(it.toJson()) }
        preferences.edit().putString("entries", array.toString()).apply()
        try {
            csvFile.writeText(
                buildString {
                    append("timestamp,timestamp_ms,pct,firmware_pct,vbat_mv,vin_mv,five_volt_mv,mode,source,remaining_minutes\n")
                    entries.forEach {
                        append(it.toCsvRow())
                        append('\n')
                    }
                },
            )
        } catch (exc: Exception) {
            Log.w("TPOD_BATTERY", "battery CSV write failed: ${exc.message}")
        }
    }
}

private class BatteryRuntimeEstimator(context: Context) {
    private val preferences = context.getSharedPreferences("tpod_battery_estimator", Context.MODE_PRIVATE)
    private val logPreferences = context.getSharedPreferences("tpod_battery_log", Context.MODE_PRIVATE)
    private data class ChargeSessionHint(
        val startedAt: Long,
        val startPercent: Double,
    )

    private val curveVersion = 21
    private val savedCurveVersion = preferences.getInt("curve_version", 0)
    private val compatibleSavedCurve = savedCurveVersion == curveVersion
    private val defaultDischargePercentPerHour = 100.0 / tpodDefaultRuntimeHours
    // The PM1 charging rail pins VBAT near 4.15 V over a wide SOC range, so a
    // charging voltage and PM1 "full" are not usable capacity signals.
    // The fast-charge firmware selects the PM1 650 mA profile for the
    // 3.7 V / 800 mAh / 2.96 Wh cell. Estimate net bulk charge at 75% of that
    // current, then use a quarter-rate CV-like finish above 80%. Charge-rail
    // voltage remains excluded because it is not a usable capacity signal.
    private val chargeBulkPercentPerHour = tpodChargeBulkPercentPerHour
    private val chargeTaperPercentPerHour = tpodChargeTaperPercentPerHour
    private val trustedStateAgeMs = 6L * 60L * 60L * 1000L
    private var filteredMv = preferences.getFloat("filtered_mv", 0f).toDouble().takeIf { it > 2500.0 && compatibleSavedCurve }
    private var displayedPercent = preferences.getFloat("displayed_percent", -1f)
        .toDouble()
        .takeIf { it >= 0.0 && compatibleSavedCurve }
    private var chargeSessionStartAt =
        if (compatibleSavedCurve) preferences.getLong("charge_session_start_at", 0L) else 0L
    private var chargeSessionStartPercent = preferences.getFloat("charge_session_start_percent", -1f)
        .toDouble()
        .takeIf { it >= 0.0 && compatibleSavedCurve }
    private var wasExternalPower =
        compatibleSavedCurve && preferences.getBoolean("was_external_power", false)
    private var dischargePercentPerHour =
        if (compatibleSavedCurve) {
            preferences.getFloat("discharge_percent_per_hour", defaultDischargePercentPerHour.toFloat()).toDouble()
        } else {
            defaultDischargePercentPerHour
        }
    private var lastSampleAt =
        if (compatibleSavedCurve) preferences.getLong("last_sample_at", 0L) else 0L
    private var lastDischargePercent = preferences.getFloat("last_discharge_percent", -1f)
        .toDouble()
        .takeIf { it >= 0.0 && compatibleSavedCurve }
    private var lastDischargeAt =
        if (compatibleSavedCurve) preferences.getLong("last_discharge_at", 0L) else 0L
    private var lastStableDischargePercent = preferences.getFloat("last_stable_discharge_percent", -1f)
        .toDouble()
        .takeIf { it >= 0.0 && compatibleSavedCurve }
    private var lastStableDischargeAt =
        if (compatibleSavedCurve) preferences.getLong("last_stable_discharge_at", 0L) else 0L

    init {
        // v18 could save a charging-rail voltage as SOC. Recover the last
        // value before an impossible jump instead of carrying that spike
        // into the new, charge-rail-safe estimator.
        if (savedCurveVersion in 18..19 && preferences.getBoolean("was_external_power", false)) {
            legacyChargingPercentBeforeVoltageSpike()?.let { hint ->
                displayedPercent = hint.startPercent
                chargeSessionStartAt = hint.startedAt
                chargeSessionStartPercent = hint.startPercent
                wasExternalPower = true
                lastSampleAt = hint.startedAt
            }
        }
    }
    fun update(raw: BatteryTelemetry): BatteryTelemetry {
        raw.firmwarePercent
            ?.takeIf { shouldUseDeviceBatteryPercent(raw) }
            ?.let { return updateFromDevicePercent(raw, it) }

        val now = System.currentTimeMillis()
        val externalPower = raw.isExternalPower()
        val sampleGapMs = if (lastSampleAt > 0L) now - lastSampleAt else Long.MAX_VALUE
        val recentSample = sampleGapMs < trustedStateAgeMs
        var bodyPercent: Double

        if (externalPower) {
            if (!wasExternalPower) {
                // Never blend a pre-charge load voltage with the charge-rail
                // voltage. The latter is intentionally ignored for SOC.
                filteredMv = null
            }
            val previous = displayedPercent
            val continuingCharge =
                wasExternalPower &&
                    chargeSessionStartAt > 0L &&
                    chargeSessionStartPercent != null &&
                    recentSample
            if (!continuingCharge) {
                val currentStart = chargingStartPercent(
                    previousPercent = previous,
                    previousIsRecent = recentSample,
                    stableDischargePercent = recentStableDischargePercent(now),
                    loggedDischargePercent = latestLoggedDischargePercent(now),
                )
                if (currentStart != null) {
                    chargeSessionStartAt = now
                    chargeSessionStartPercent = currentStart
                } else {
                    val chargeHint = recentChargeSessionHint(now)
                    if (chargeHint != null) {
                        chargeSessionStartAt = chargeHint.startedAt
                        chargeSessionStartPercent = chargeHint.startPercent
                    }
                }
                if (chargeSessionStartPercent == null) {
                    // Charging voltage settles near 4.1 V across a wide SOC
                    // range. With no prior unplugged sample, a percentage is
                    // unknowable; showing -- is safer than inventing 85-97%.
                    displayedPercent = null
                    filteredMv = null
                    lastSampleAt = now
                    wasExternalPower = true
                    lastDischargePercent = null
                    lastDischargeAt = 0L
                    persistState(null)
                    return raw.copy(runtimePercent = null, remainingMinutes = null)
                }
            }

            val basePercent = chargeSessionStartPercent ?: 0.0
            bodyPercent = estimatedChargingPercent(
                startPercent = basePercent,
                elapsedMs = now - chargeSessionStartAt,
                bulkPercentPerHour = chargeBulkPercentPerHour,
                taperPercentPerHour = chargeTaperPercentPerHour,
            )
            previous?.let {
                if (recentSample) {
                    bodyPercent = max(bodyPercent, it)
                }
            }
            // The TPOD display is canonical when it agrees with the elapsed-
            // charge estimate. Large outliers remain rejected because PM1
            // VBAT can briefly report charge-rail values such as 96%.
            bodyPercent = reconcileChargingPercentWithDevice(
                estimatedPercent = bodyPercent,
                devicePercent = raw.firmwarePercent,
            )
        } else {
            val sampleMv = raw.vbatMv
            val previousMv = filteredMv
            filteredMv = if (previousMv == null || abs(sampleMv - previousMv) > 250.0) {
                sampleMv.toDouble()
            } else {
                val sampleWeight = when {
                    sampleMv < 3720 -> 0.55
                    sampleMv < 3820 -> 0.45
                    else -> 0.35
                }
                previousMv * (1.0 - sampleWeight) + sampleMv.toDouble() * sampleWeight
            }
            bodyPercent = tpodBatteryPercentForVoltage(filteredMv!!.roundToInt())
                .coerceIn(0.0, 100.0)
            chargeSessionStartAt = 0L
            chargeSessionStartPercent = null
            displayedPercent?.let { previous ->
                if (!recentSample) return@let
                // Battery voltage can recover when a recording or the charge
                // cable stops. Do not let that create battery percentage.
                bodyPercent = min(bodyPercent, previous)
                bodyPercent = max(
                    bodyPercent,
                    minimumPlausibleDischargePercent(previous, sampleGapMs),
                )
            }
            lastStableDischargePercent = bodyPercent
            lastStableDischargeAt = now
        }

        displayedPercent = bodyPercent
        lastSampleAt = now
        wasExternalPower = externalPower

        val remainingMinutes = runtimeMinutesForPercent(bodyPercent, dischargePercentPerHour)
        if (!externalPower) {
            val previousSamplePercent = lastDischargePercent
            val previousSampleAt = lastDischargeAt
            if (previousSamplePercent != null && previousSampleAt > 0L) {
                val elapsedHours = (now - previousSampleAt) / 3_600_000.0
                val droppedPercent = previousSamplePercent - bodyPercent
                if (elapsedHours >= 5.0 / 60.0 && droppedPercent >= 0.4) {
                    val observedRate = (droppedPercent / elapsedHours).coerceIn(0.4, 35.0)
                    dischargePercentPerHour = dischargePercentPerHour * 0.75 + observedRate * 0.25
                }
            }
            lastDischargePercent = bodyPercent
            lastDischargeAt = now
        } else {
            lastDischargePercent = null
            lastDischargeAt = 0L
        }

        persistState(bodyPercent)

        return raw.copy(
            runtimePercent = bodyPercent.roundToInt(),
            remainingMinutes = remainingMinutes,
        )
    }

    private fun updateFromDevicePercent(raw: BatteryTelemetry, percent: Int): BatteryTelemetry {
        val now = System.currentTimeMillis()
        val externalPower = raw.isExternalPower()
        val bodyPercent = percent.coerceIn(0, 100).toDouble()
        val previousPercent = lastDischargePercent
        val previousAt = lastDischargeAt

        filteredMv = raw.vbatMv.toDouble()
        displayedPercent = bodyPercent
        chargeSessionStartAt = 0L
        chargeSessionStartPercent = null
        wasExternalPower = externalPower
        lastSampleAt = now

        if (externalPower) {
            lastDischargePercent = null
            lastDischargeAt = 0L
        } else {
            if (previousPercent != null && previousAt > 0L) {
                val elapsedHours = (now - previousAt) / 3_600_000.0
                val droppedPercent = previousPercent - bodyPercent
                if (elapsedHours >= 5.0 / 60.0 && droppedPercent >= 0.4) {
                    val observedRate = (droppedPercent / elapsedHours).coerceIn(0.4, 35.0)
                    dischargePercentPerHour = dischargePercentPerHour * 0.75 + observedRate * 0.25
                }
            }
            lastDischargePercent = bodyPercent
            lastDischargeAt = now
            lastStableDischargePercent = bodyPercent
            lastStableDischargeAt = now
        }

        persistState(bodyPercent)
        return raw.copy(
            runtimePercent = percent.coerceIn(0, 100),
            remainingMinutes = runtimeMinutesForPercent(bodyPercent, dischargePercentPerHour),
        )
    }

    private fun persistState(bodyPercent: Double?) {
        preferences.edit()
            .putFloat("filtered_mv", filteredMv?.toFloat() ?: 0f)
            .putFloat("displayed_percent", bodyPercent?.toFloat() ?: -1f)
            .putLong("charge_session_start_at", chargeSessionStartAt)
            .putFloat("charge_session_start_percent", chargeSessionStartPercent?.toFloat() ?: -1f)
            .putBoolean("was_external_power", wasExternalPower)
            .putFloat("discharge_percent_per_hour", dischargePercentPerHour.toFloat())
            .putLong("last_sample_at", lastSampleAt)
            .putFloat("last_discharge_percent", lastDischargePercent?.toFloat() ?: -1f)
            .putLong("last_discharge_at", lastDischargeAt)
            .putFloat("last_stable_discharge_percent", lastStableDischargePercent?.toFloat() ?: -1f)
            .putLong("last_stable_discharge_at", lastStableDischargeAt)
            .putInt("curve_version", curveVersion)
            .apply()
    }

    private fun recentStableDischargePercent(now: Long): Double? {
        val percent = lastStableDischargePercent ?: return null
        if (lastStableDischargeAt <= 0L || now - lastStableDischargeAt > trustedStateAgeMs) return null
        return percent.coerceIn(0.0, 100.0)
    }

    private fun recentChargeSessionHint(now: Long): ChargeSessionHint? {
        val rawEntries = logPreferences.getString("entries", null) ?: return null
        return try {
            val entries = JSONArray(rawEntries)
            var seenExternal = false
            var anchoredByDischarge = false
            var sessionStartAt = 0L
            var sessionStartPercent: Double? = null
            for (index in entries.length() - 1 downTo 0) {
                val entry = entries.optJSONObject(index) ?: continue
                val timestampMs = entry.optLong("timestampMs", 0L)
                if (timestampMs <= 0L) continue
                if (now - timestampMs > trustedStateAgeMs) break
                val mode = entry.optString("mode", "unknown")
                val source = entry.optString("source", "unknown")
                val vinMv = entry.optInt("vinMv", 0)
                val fiveVoltMv = entry.optInt("fiveVoltMv", 0)
                val external = looksExternal(mode, source, vinMv, fiveVoltMv)
                val percent = if (!entry.isNull("pct")) {
                    entry.optInt("pct", -1).takeIf { it in 0..100 }?.toDouble()
                } else {
                    null
                }
                if (!seenExternal) {
                    if (!external) return null
                    seenExternal = true
                    sessionStartAt = timestampMs
                    sessionStartPercent = percent
                    continue
                }
                if (external) {
                    sessionStartAt = timestampMs
                    if (percent != null) {
                        sessionStartPercent = percent
                    }
                } else {
                    if (percent != null) {
                        sessionStartPercent = percent
                        anchoredByDischarge = true
                    }
                    break
                }
            }
            val startPercent = sessionStartPercent ?: return null
            if (!seenExternal || !anchoredByDischarge || sessionStartAt <= 0L) return null
            ChargeSessionHint(sessionStartAt, startPercent.coerceIn(0.0, 100.0))
        } catch (_: Exception) {
            null
        }
    }

    private fun legacyChargingPercentBeforeVoltageSpike(): ChargeSessionHint? {
        val rawEntries = logPreferences.getString("entries", null) ?: return null
        return try {
            val entries = JSONArray(rawEntries)
            var previousPercent: Double? = null
            var previousAt = 0L
            var candidate: ChargeSessionHint? = null
            for (index in 0 until entries.length()) {
                val entry = entries.optJSONObject(index) ?: continue
                val timestampMs = entry.optLong("timestampMs", 0L)
                if (timestampMs <= 0L || entry.isNull("pct")) continue
                val mode = entry.optString("mode", "unknown")
                val source = entry.optString("source", "unknown")
                val external = looksExternal(
                    mode,
                    source,
                    entry.optInt("vinMv", 0),
                    entry.optInt("fiveVoltMv", 0),
                )
                if (!external) {
                    previousPercent = null
                    previousAt = 0L
                    continue
                }
                val percent = entry.optInt("pct", -1).takeIf { it in 0..100 }?.toDouble() ?: continue
                val previous = previousPercent
                val elapsedMs = timestampMs - previousAt
                if (previous != null && elapsedMs in 1 until 15L * 60L * 1000L && percent - previous >= 20.0) {
                    candidate = ChargeSessionHint(previousAt, previous)
                }
                previousPercent = percent
                previousAt = timestampMs
            }
            candidate
        } catch (_: Exception) {
            null
        }
    }

    private fun latestLoggedExternalPercent(now: Long): Double? =
        latestLoggedPercent(now, wantExternal = true)

    private fun latestLoggedDischargePercent(now: Long): Double? {
        return latestLoggedPercent(now, wantExternal = false)
    }

    private fun latestLoggedPercent(now: Long, wantExternal: Boolean): Double? {
        val rawEntries = logPreferences.getString("entries", null) ?: return null
        return try {
            val entries = JSONArray(rawEntries)
            for (index in entries.length() - 1 downTo 0) {
                val entry = entries.optJSONObject(index) ?: continue
                val timestampMs = entry.optLong("timestampMs", 0L)
                if (timestampMs <= 0L || now - timestampMs > trustedStateAgeMs) continue
                val mode = entry.optString("mode", "unknown")
                val source = entry.optString("source", "unknown")
                val vinMv = entry.optInt("vinMv", 0)
                val fiveVoltMv = entry.optInt("fiveVoltMv", 0)
                if (looksExternal(mode, source, vinMv, fiveVoltMv) != wantExternal) continue
                if (entry.isNull("pct")) continue
                val percent = entry.optInt("pct", -1)
                if (percent in 0..100) return percent.toDouble()
            }
            null
        } catch (_: Exception) {
            null
        }
    }

    private fun looksExternal(mode: String, source: String, vinMv: Int, fiveVoltMv: Int): Boolean {
        return batteryExternalPowerState(mode, source, vinMv, fiveVoltMv)
    }

    private fun BatteryTelemetry.isExternalPower(): Boolean {
        return batteryExternalPowerState(mode, source, vinMv, fiveVoltMv)
    }
}

private class TpodNativeEngine(
    private val context: Context,
    private val emit: (Map<String, Any?>) -> Unit,
) {
    private val mainHandler = Handler(Looper.getMainLooper())
    private val worker = Executors.newSingleThreadExecutor()
    private val batteryLogWorker = Executors.newSingleThreadExecutor()
    private val tasks = mutableListOf<TpodTask>()
    private val taskPreferences = context.getSharedPreferences("tpod_tasks", Context.MODE_PRIVATE)
    private val settingsPreferences = context.getSharedPreferences("tpod_settings", Context.MODE_PRIVATE)
    private var appLanguage = normalizeTpodLanguage(
        settingsPreferences.getString("language", null),
        Locale.getDefault().language,
    )
    private val maxStoredTasks = 16
    private val maxDeviceTaskRows = deviceTaskVisibleRowCount()
    private val deviceTaskBodyBudgetBytes = 360
    private val deviceTaskLineMaxBytes = 96
    private val batteryEstimator = BatteryRuntimeEstimator(context)
    private val batteryLogger = BatterySampleLogger(context)
    private val transcriber = LocalSpeechTranscriber(context, appLanguage)
    private val interpreter = LocalTaskInterpreter(LocalLlmEngine(context))
    private val recorder = PcmRecorder(context)
    private val adpcmReceiver = TpodAdpcmReceiver()
    private val ble = TpodBleClient(context, ::handleBlePacket, ::handleBleConnection, ::handleBleSync)
    private val syncPreferences = context.getSharedPreferences("tpod_sync", Context.MODE_PRIVATE)
    private val screen = mutableMapOf(
        "state" to "idle",
        "deadline" to "",
        "status" to ">READY",
        "task" to "",
    )
    private var taskSeq = 0
    private var initialized = false
    private var processing = false
    private var confirmUntil = 0L
    private var pendingConfirm: Runnable? = null
    private var latestTranscript = ""
    private var latestStatus = ">READY"
    private var connected = false
    private var latestBattery: BatteryTelemetry? = null
    private var latestBatteryAt = 0L
    private var lastBatterySyncPercent: Int? = null
    private var lastBatterySyncWasUnknown = false
    private var lastBatterySyncAt = 0L
    private val batterySyncFreshMs = 10L * 60L * 1000L
    private var lastClockSyncAt = 0L
    private var lastBleSyncAt = syncPreferences.getLong("last_sync_at", 0L)

    fun initialize() {
        if (!initialized) {
            initialized = true
            restoreTasks()
            emitStatus(">READY")
            emitTasks()
            emit(mapOf("type" to "ai", "stt" to "SenseVoice int8", "llm" to interpreter.status()))
            worker.execute {
                val startedAt = SystemClock.elapsedRealtime()
                runCatching { transcriber.warmUp() }
                    .onSuccess {
                        Log.d(
                            "TPOD_AUDIO",
                            "speech recognizer warmed in ${SystemClock.elapsedRealtime() - startedAt}ms",
                        )
                    }
                    .onFailure { Log.w("TPOD_AUDIO", "speech warm-up failed: ${it.message}") }
            }
        }
        ble.start()
        sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY"))
    }

    fun snapshot(): Map<String, Any?> = mapOf(
        "type" to "snapshot",
        "connected" to connected,
        "status" to latestStatus,
        "recording" to recorder.isRecording,
        "processing" to processing,
        "confirming" to isConfirming(),
        "confirmRemainingMs" to max(0L, confirmUntil - System.currentTimeMillis()),
        "transcript" to latestTranscript,
        "tasks" to tasks.map { it.toMap() },
        "llm" to interpreter.status(),
        "battery" to latestBattery?.toMap(),
        "batteryLog" to batteryLogger.snapshot(),
        "lastSyncAt" to lastBleSyncAt.takeIf { it > 0L },
        "language" to appLanguage,
    )

    fun setLanguage(language: String?): Map<String, Any?> {
        val normalized = normalizeTpodLanguage(language, appLanguage)
        if (normalized != appLanguage) {
            appLanguage = normalized
            settingsPreferences.edit().putString("language", normalized).apply()
            transcriber.setLanguage(normalized)
        }
        ble.send(tpodLanguageCommand(appLanguage).toByteArray(Charset.forName("UTF-8")))
        sendScreen(
            force = true,
            updates = mapOf(
                "state" to "idle",
                "status" to ">READY",
                "task" to taskBodyOrWaiting(),
            ),
        )
        return mapOf("language" to appLanguage)
    }

    fun reconnect() {
        ble.reconnect()
    }

    fun resetLcd(): Map<String, Any?> {
        ble.send("LCDRESET".toByteArray(Charset.forName("UTF-8")))
        return mapOf("accepted" to true)
    }

    fun pairFromQr(payload: String): Map<String, Any?> = ble.pairFromQr(payload)

    fun batteryLog(): Map<String, Any?> = batteryLogger.snapshot(includeEntries = true)

    fun clearBatteryLog(): Map<String, Any?> = batteryLogger.clear()

    fun startVoice(): Map<String, Any?> {
        if (processing || isConfirming()) {
            return mapOf("started" to false, "reason" to "busy")
        }
        return try {
            recorder.start()
            emitStatus(">LISTENING")
            sendScreen(updates = mapOf("state" to "rec", "status" to ">LISTENING"))
            emit(mapOf("type" to "recording", "recording" to true))
            mapOf("started" to true)
        } catch (exc: Exception) {
            emitError(if (appLanguage == "ja") "録音開始エラー: ${exc.message}" else "Could not start recording: ${exc.message}")
            mapOf("started" to false, "reason" to (exc.message ?: "recording failed"))
        }
    }

    fun stopVoice(): Map<String, Any?> {
        val samples = try {
            recorder.stop()
        } catch (exc: Exception) {
            emitError(if (appLanguage == "ja") "録音停止エラー: ${exc.message}" else "Could not stop recording: ${exc.message}")
            return mapOf("stopped" to false)
        }
        emit(mapOf("type" to "recording", "recording" to false))
        processVoiceSamples(samples, source = "voice")
        return mapOf("stopped" to true)
    }

    fun cancelPendingConfirm(): Map<String, Any?> {
        val hadPending = pendingConfirm != null || isConfirming()
        pendingConfirm?.let { mainHandler.removeCallbacks(it) }
        pendingConfirm = null
        confirmUntil = 0L
        emit(mapOf("type" to "confirm", "active" to false, "remainingMs" to 0))
        if (hadPending) {
            sendPopup("", 0)
            emitStatus(">CANCELLED")
            sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY"))
            emitStatus(">READY")
        }
        return mapOf("cancelled" to hadPending)
    }

    fun analyzeText(text: String, source: String) {
        val cleaned = cleanField(text, 240)
        if (cleaned.isBlank() || processing || isConfirming()) return
        latestTranscript = cleaned
        emit(mapOf("type" to "transcript", "text" to cleaned, "source" to source))
        analyzeParsedText(cleaned, source)
    }

    fun addCalendarTask(task: String, scheduledAtMillis: Long): Map<String, Any?> {
        val cleaned = cleanField(task, 80)
        if (cleaned.isBlank() || scheduledAtMillis <= 0L || processing || isConfirming()) {
            return mapOf("added" to false)
        }
        val deadline = SimpleDateFormat("MM/dd HH:mm", Locale.JAPAN).format(Date(scheduledAtMillis))
        addTask(cleaned, deadline, scheduledAtMillis, scheduledHasTime = true)
        return mapOf("added" to true)
    }

    private fun analyzeParsedText(text: String, source: String) {
        if (text.isBlank() || processing) return
        processing = true
        emitStatus(">ANALYZING")
        sendScreen(updates = mapOf("state" to "search", "status" to ">ANALYZING"))
        worker.execute {
            val useLlmPolish = source != "text"
            val payload = interpreter.parse(
                text,
                allowLlm = useLlmPolish,
                refineFastPath = false,
                language = appLanguage,
            )
            mainHandler.post {
                processing = false
                applyPayload(payload, text, source)
            }
        }
    }

    fun deleteTask(id: String) {
        if (id.isBlank() || isConfirming() || processing) return
        val removed = tasks.removeAll { it.id == id }
        if (!removed) return
        persistTasks()
        emitTasks()
        emitStatus(">READY")
        sendScreen(
            force = true,
            updates = mapOf("state" to "idle", "status" to ">READY", "task" to taskBodyOrWaiting()),
        )
    }

    fun updateTask(id: String, task: String): Map<String, Any?> {
        if (id.isBlank() || isConfirming() || processing) {
            return mapOf("updated" to false)
        }
        val cleaned = cleanField(task, 80)
        if (cleaned.isBlank()) {
            return mapOf("updated" to false)
        }
        val index = tasks.indexOfFirst { it.id == id }
        if (index < 0) {
            return mapOf("updated" to false)
        }
        tasks[index] = tasks[index].copy(task = cleaned)
        persistTasks()
        emitTasks()
        emitStatus(">UPDATED TASK")
        sendScreen(
            force = true,
            updates = mapOf("state" to "idle", "status" to ">READY", "task" to taskBodyOrWaiting()),
        )
        emitStatus(">READY")
        return mapOf("updated" to true)
    }

    fun close() {
        ble.close()
        transcriber.close()
        worker.shutdownNow()
        batteryLogWorker.shutdownNow()
    }

    private fun processVoiceSamples(samples: FloatArray, source: String) {
        if (samples.isEmpty() || processing) return
        Log.d("TPOD_AUDIO", "processing $source voice, samples=${samples.size}")
        processing = true
        emitStatus(">DETECTED TASK")
        sendScreen(updates = mapOf("state" to "transcribe", "status" to ">DETECTED TASK"))
        worker.execute {
            val pipelineStartedAt = SystemClock.elapsedRealtime()
            val text = try {
                transcriber.transcribe(samples)
            } catch (exc: Exception) {
                mainHandler.post {
                    emitError(if (appLanguage == "ja") "文字起こしエラー: ${exc.message}" else "Transcription failed: ${exc.message}")
                }
                ""
            }
            if (text.isBlank()) {
                mainHandler.post {
                    processing = false
                    Log.w("TPOD_AUDIO", "transcription returned blank for $source voice")
                    emitStatus(">READY")
                    sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY"))
                }
                return@execute
            }

            val normalizedText = if (appLanguage == "ja") {
                VoiceCommandNormalizer.normalize(text).ifBlank { text }
            } else {
                cleanField(text, 240)
            }
            val transcriptionMs = SystemClock.elapsedRealtime() - pipelineStartedAt
            mainHandler.post {
                Log.d("TPOD_AUDIO", "transcription complete: raw=$text normalized=$normalizedText")
                latestTranscript = normalizedText
                emit(
                    mapOf(
                        "type" to "transcript",
                        "text" to normalizedText,
                        "rawText" to text.takeIf { it != normalizedText },
                        "source" to source,
                    ),
                )
                emitStatus(">ANALYZING")
                sendScreen(updates = mapOf("state" to "search", "status" to ">ANALYZING"))
            }

            val payload = try {
                interpreter.parse(
                    normalizedText,
                    allowLlm = true,
                    refineFastPath = false,
                    language = appLanguage,
                )
            } catch (exc: Exception) {
                Log.w("TPOD_AUDIO", "voice analysis failed, using rules: ${exc.message}")
                interpreter.parse(
                    normalizedText,
                    allowLlm = false,
                    refineFastPath = false,
                    language = appLanguage,
                )
            }
            val totalMs = SystemClock.elapsedRealtime() - pipelineStartedAt
            mainHandler.post {
                processing = false
                Log.d(
                    "TPOD_AUDIO",
                    "voice pipeline complete: stt=${transcriptionMs}ms total=${totalMs}ms source=$source",
                )
                applyPayload(payload, normalizedText, source)
            }
        }
    }

    private fun startFiveSecondConfirm(text: String, source: String) {
        pendingConfirm?.let { mainHandler.removeCallbacks(it) }
        confirmUntil = System.currentTimeMillis() + 5000L
        sendPopup(text, 5000)
        emit(mapOf("type" to "confirm", "active" to true, "text" to text, "remainingMs" to 5000))
        val runnable = Runnable {
            pendingConfirm = null
            confirmUntil = 0L
            emit(mapOf("type" to "confirm", "active" to false, "remainingMs" to 0))
            analyzeParsedText(text, source)
        }
        pendingConfirm = runnable
        mainHandler.postDelayed(runnable, 5000L)
    }

    private fun applyPayload(payload: TaskPayload, inputText: String, source: String) {
        emit(mapOf("type" to "analysis", "input" to inputText, "source" to source, "payload" to payload.toMap()))
        if (payload.intent == "memo" && payload.memoText.isNotBlank()) {
            addTask(payload.memoText, nowTime())
            return
        }
        if (payload.tasks.isNotEmpty()) {
            payload.tasks.forEach {
                addTask(it.task, it.deadline, it.scheduledAtMillis, it.scheduledHasTime)
            }
            return
        }
        payload.searchQuery?.takeIf { it.isNotBlank() }?.let { query ->
            val launched = launchWebSearch(query)
            val status = if (launched) ">SEARCH SENT" else ">SEARCH UNAVAILABLE"
            emitStatus(status)
            sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY", "task" to taskBodyOrWaiting()))
            sendPopup(status.removePrefix(">"), 1600)
            emitStatus(">READY")
            return
        }
        val status = when {
            payload.reply.isNotBlank() -> ">${payload.reply}"
            else -> ">READY"
        }
        emitStatus(status)
        sendScreen(force = true, updates = mapOf("state" to "talk", "status" to status, "task" to taskBodyOrWaiting()))
    }

    private fun launchWebSearch(query: String): Boolean {
        val cleaned = cleanField(query, 120)
        if (cleaned.isBlank()) return false
        val searchIntent = Intent(Intent.ACTION_WEB_SEARCH)
            .putExtra(SearchManager.QUERY, cleaned)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        return try {
            context.startActivity(searchIntent)
            true
        } catch (_: ActivityNotFoundException) {
            val browserIntent = Intent(
                Intent.ACTION_VIEW,
                Uri.parse("https://www.google.com/search?q=${Uri.encode(cleaned)}"),
            ).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            try {
                context.startActivity(browserIntent)
                true
            } catch (_: ActivityNotFoundException) {
                false
            }
        }
    }

    private fun addTask(
        task: String,
        deadline: String,
        scheduledAtMillis: Long? = null,
        scheduledHasTime: Boolean = false,
    ) {
        val rawCleaned = cleanField(task, 80)
        val cleaned = stripTaskSchedulePhrases(rawCleaned).ifBlank { rawCleaned }
        if (cleaned.isBlank()) return
        taskSeq += 1
        tasks.add(
            0,
            TpodTask(
                "T%04d".format(taskSeq),
                cleaned,
                cleanField(deadline, 24),
                scheduledAtMillis,
                scheduledHasTime,
            ),
        )
        while (tasks.size > maxStoredTasks) tasks.removeAt(tasks.lastIndex)
        persistTasks()
        emitTasks()
        emitStatus(">ADDED TASK")
        sendScreen(
            force = true,
            updates = mapOf(
                "state" to "idle",
                "deadline" to "",
                "status" to ">ADDED TASK",
                "task" to taskBodyOrWaiting(),
            ),
        )
        mainHandler.postDelayed({
            if (!processing && !isConfirming()) {
                sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY", "task" to taskBodyOrWaiting()))
                emitStatus(">READY")
            }
        }, 1200)
    }

    private fun handleBlePacket(value: ByteArray) {
        if (TpodAdpcmReceiver.isPacket(value)) {
            Log.d("TPOD_AUDIO", "received ADPCM packet type=${value[4].toInt() and 0xff}, bytes=${value.size}")
            val decoded = adpcmReceiver.accept(value)
            if (decoded != null) {
                markBleSynced("audio")
                Log.d("TPOD_AUDIO", "ADPCM recording complete, samples=${decoded.size}")
                mainHandler.post { processVoiceSamples(decoded, source = "tpod") }
            }
            return
        }

        val text = value.toString(Charset.forName("UTF-8")).trim()
        if (text.isNotBlank()) {
            mainHandler.post { handleBleText(text) }
        }
    }

    private fun handleBleText(text: String) {
        parseBatteryTelemetry(text)?.let {
            markBleSynced("battery")
            latestBattery = batteryEstimator.update(it)
            latestBatteryAt = System.currentTimeMillis()
            val battery = latestBattery!!
            emit(battery.toEvent())
            syncBatteryDisplayToDevice(battery)
            // JSON/CSV history serialization can touch hundreds of samples.
            // Keep it off the main/BLE callback path so telemetry never stalls UI or sync.
            batteryLogWorker.execute {
                val logEntry = batteryLogger.record(battery) ?: return@execute
                val snapshot = batteryLogger.snapshot()
                mainHandler.post {
                    emit(
                        mapOf(
                            "type" to "batteryLog",
                            "batteryLog" to snapshot,
                            "entry" to logEntry.toMap(),
                        ),
                    )
                }
            }
            return
        }
        if (text.startsWith("CLEAR|")) {
            markBleSynced("clear")
            Log.d("TPOD_BLE", "received $text")
            if (isConfirming() || processing) {
                sendScreen(force = true, updates = mapOf("status" to latestStatus, "task" to taskBodyOrWaiting()))
                return
            }
            deleteTask(text.substringAfter("CLEAR|"))
        }
    }

    private fun handleBleConnection(isConnected: Boolean) {
        connected = isConnected
        emit(mapOf("type" to "connection", "connected" to isConnected))
        if (isConnected) {
            ble.send(tpodLanguageCommand(appLanguage).toByteArray(Charset.forName("UTF-8")))
            syncClockToDevice(force = true)
            sendScreen(force = true, updates = mapOf("state" to "idle", "status" to ">READY", "task" to taskBodyOrWaiting()))
            val now = System.currentTimeMillis()
            latestBattery
                ?.takeIf { now - latestBatteryAt <= batterySyncFreshMs }
                ?.let { syncBatteryDisplayToDevice(it, force = true) }
        }
    }

    private fun handleBleSync(reason: String) {
        if (reason == "ping") return
        markBleSynced(reason)
    }

    private fun markBleSynced(reason: String) {
        val now = System.currentTimeMillis()
        if (now - lastBleSyncAt < 500L) return
        lastBleSyncAt = now
        syncPreferences.edit().putLong("last_sync_at", now).apply()
        emit(mapOf("type" to "sync", "lastSyncAt" to now, "reason" to reason))
    }

    private fun syncBatteryDisplayToDevice(battery: BatteryTelemetry, force: Boolean = false) {
        val now = System.currentTimeMillis()
        val percent = battery.runtimePercent
        if (percent == null) {
            if (!force && lastBatterySyncWasUnknown && now - lastBatterySyncAt < 10L * 60L * 1000L) {
                return
            }
            lastBatterySyncPercent = null
            lastBatterySyncWasUnknown = true
            lastBatterySyncAt = now
            val payload = "BATSYNC|pct=unknown|vbat=${battery.vbatMv}|mode=${battery.mode}|src=app_runtime_v20|curve=20|runtime=1"
            ble.send(payload.toByteArray(Charset.forName("UTF-8")))
            return
        }
        if (!force && lastBatterySyncPercent == percent && now - lastBatterySyncAt < 10L * 60L * 1000L) {
            return
        }
        lastBatterySyncPercent = percent
        lastBatterySyncWasUnknown = false
        lastBatterySyncAt = now
        val payload = "BATSYNC|pct=$percent|vbat=${battery.vbatMv}|mode=${battery.mode}|src=app_runtime_v20|curve=20|runtime=1"
        ble.send(payload.toByteArray(Charset.forName("UTF-8")))
    }

    private fun syncClockToDevice(force: Boolean = false) {
        val now = System.currentTimeMillis()
        if (!force && now - lastClockSyncAt < 60_000L) return
        lastClockSyncAt = now
        val offsetMinutes = TimeZone.getDefault().getOffset(now) / 60_000
        val payload = "TIME|epoch_ms=$now|tz_offset_min=$offsetMinutes"
        ble.send(payload.toByteArray(Charset.forName("UTF-8")))
    }

    private fun emitTasks() {
        emit(mapOf("type" to "tasks", "tasks" to tasks.map { it.toMap() }))
    }

    private fun restoreTasks() {
        if (tasks.isNotEmpty()) return
        val raw = taskPreferences.getString("items", null) ?: return
        try {
            val stored = JSONArray(raw)
            for (index in 0 until stored.length()) {
                val item = stored.optJSONObject(index) ?: continue
                val id = item.optString("id").trim()
                val scheduledAt = if (item.has("scheduledAt") && !item.isNull("scheduledAt")) {
                    item.optLong("scheduledAt").takeIf { it > 0L }
                } else {
                    null
                }
                val rawTask = cleanField(item.optString("task"), 80)
                val task = stripTaskSchedulePhrases(rawTask).ifBlank { rawTask }
                if (id.isBlank() || task.isBlank()) continue
                tasks += TpodTask(
                    id = id,
                    task = task,
                    deadline = cleanField(item.optString("deadline"), 24),
                    scheduledAtMillis = scheduledAt,
                    scheduledHasTime = item.optBoolean("scheduledHasTime", false),
                )
                taskSeq = max(taskSeq, id.removePrefix("T").toIntOrNull() ?: 0)
                if (tasks.size >= maxStoredTasks) break
            }
        } catch (_: Exception) {
            taskPreferences.edit().remove("items").apply()
        }
    }

    private fun persistTasks() {
        val stored = JSONArray()
        tasks.forEach { task ->
            stored.put(
                JSONObject()
                    .put("id", task.id)
                    .put("task", task.task)
                    .put("deadline", task.deadline)
                    .put("scheduledAt", task.scheduledAtMillis)
                    .put("scheduledHasTime", task.scheduledHasTime),
            )
        }
        taskPreferences.edit().putString("items", stored.toString()).apply()
        TpodTaskWidgetProvider.updateAll(context)
    }

    private fun emitStatus(status: String) {
        latestStatus = status
        emit(mapOf("type" to "status", "status" to status))
    }

    private fun emitError(message: String) {
        latestStatus = ">ERROR"
        emit(mapOf("type" to "error", "message" to message, "status" to latestStatus))
        sendScreen(force = true, updates = mapOf("state" to "error", "status" to ">ERROR"))
    }

    private fun sendPopup(text: String, durationMs: Int) {
        val payload = "TPODPOP|${durationMs.coerceIn(0, 30000)}|${cleanField(text, 72)}"
        ble.send(payload.toByteArray(Charset.forName("UTF-8")))
    }

    private fun sendScreen(force: Boolean = false, updates: Map<String, String> = emptyMap()) {
        if (!updates.containsKey("task")) {
            screen["task"] = taskBodyOrWaiting()
        }
        if (tasks.isEmpty()) {
            if (!updates.containsKey("deadline")) screen["deadline"] = ""
        }
        screen.putAll(updates)
        if (force || !isConfirming()) {
            ble.send(buildPayload(screen))
        }
    }

    private fun buildPayload(screen: Map<String, String>): ByteArray {
        val maxPayloadBytes = 420
        val state = tpodScreenState(screen["state"] ?: "idle", appLanguage)
        val deadline = cleanField(screen["deadline"].orEmpty(), 24)
        val status = consoleText(deviceStatus(screen["status"].orEmpty()))
        val task = cleanTaskBody(screen["task"].orEmpty(), maxPayloadBytes)
        val head = "TPODSHARD|$state||$deadline|"
        val reservedTaskBytes = min(task.toByteArray().size, deviceTaskBodyBudgetBytes)
        val statusBudget = max(24, maxPayloadBytes - head.toByteArray().size - 1 - reservedTaskBytes)
        val fixed = "$head${truncateUtf8(status, statusBudget)}|"
        return (fixed + truncateUtf8(task, maxPayloadBytes - fixed.toByteArray().size)).toByteArray(Charset.forName("UTF-8"))
    }

    private fun taskBodyOrWaiting(): String {
        if (tasks.isEmpty()) return if (appLanguage == "ja") "タスク待機中" else "Waiting for tasks"
        val lines = mutableListOf<String>()
        var usedBytes = 0
        for (task in tasks.take(maxStoredTasks)) {
            if (lines.size >= maxDeviceTaskRows) break
            val prefix = "${task.id}\u001f"
            val separatorBytes = if (lines.isEmpty()) 0 else 1
            val remainingBytes = deviceTaskBodyBudgetBytes - usedBytes - separatorBytes - prefix.toByteArray(Charset.forName("UTF-8")).size
            if (remainingBytes <= 0) break
            val label = task.deviceLabel(
                maxCells = deviceTaskLineCellBudget(lines.size),
                maxBytes = min(deviceTaskLineMaxBytes, remainingBytes),
            )
            if (label.isBlank()) continue
            val line = "$prefix$label"
            val lineBytes = line.toByteArray(Charset.forName("UTF-8")).size
            val nextBytes = usedBytes + lineBytes + separatorBytes
            if (nextBytes > deviceTaskBodyBudgetBytes) break
            lines += line
            usedBytes = nextBytes
        }
        return lines.takeIf { it.isNotEmpty() }?.joinToString("\n")
            ?: if (appLanguage == "ja") "タスク待機中" else "Waiting for tasks"
    }

    private fun deviceStatus(status: String): String {
        if (appLanguage != "ja") return status
        return when (status) {
            ">READY" -> ">待機中"
            ">LISTENING" -> ">録音中"
            ">DETECTED TASK" -> ">音声を検出"
            ">ANALYZING" -> ">解析中"
            ">ADDED TASK" -> ">タスクを追加"
            ">UPDATED TASK" -> ">タスクを更新"
            ">CANCELLED" -> ">キャンセル"
            else -> status
        }
    }

    private fun isConfirming(): Boolean = System.currentTimeMillis() < confirmUntil

    private fun nowTime(): String = SimpleDateFormat("HH:mm", Locale.JAPAN).format(Date())
}

private class LocalSpeechTranscriber(
    private val context: Context,
    language: String,
) {
    private val lock = Any()
    private var recognizer: OfflineRecognizer? = null
    private var language = normalizeTpodLanguage(language)

    fun setLanguage(language: String) {
        synchronized(lock) {
            val normalized = normalizeTpodLanguage(language, this.language)
            if (normalized == this.language) return
            this.language = normalized
            recognizer?.release()
            recognizer = null
        }
    }

    fun warmUp() {
        synchronized(lock) {
            if (recognizer == null) {
                recognizer = createRecognizer()
            }
        }
    }

    fun transcribe(samples: FloatArray): String {
        val trimmed = trimSilence(samples)
        if (trimmed.size < 8000) return ""
        val activeSamples = trimmed.count { abs(it) > 0.0005f }
        if (activeSamples < 1200) return ""

        val localRecognizer = synchronized(lock) { recognizer ?: createRecognizer().also { recognizer = it } }
        val stream = localRecognizer.createStream()
        return try {
            stream.acceptWaveform(trimmed, 16000)
            localRecognizer.decode(stream)
            cleanVoiceText(localRecognizer.getResult(stream).text)
        } finally {
            stream.release()
        }
    }

    fun close() {
        synchronized(lock) {
            recognizer?.release()
            recognizer = null
        }
    }

    private fun createRecognizer(): OfflineRecognizer {
        val modelDir = "models/sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17"
        val config = OfflineRecognizerConfig(
            featConfig = FeatureConfig(sampleRate = 16000, featureDim = 80),
            modelConfig = OfflineModelConfig(
                senseVoice = OfflineSenseVoiceModelConfig(
                    model = "$modelDir/model.int8.onnx",
                    language = language,
                    useInverseTextNormalization = true,
                ),
                tokens = "$modelDir/tokens.txt",
                numThreads = max(2, Runtime.getRuntime().availableProcessors() / 2),
            ),
        )
        return OfflineRecognizer(assetManager = context.assets, config = config)
    }

    private fun trimSilence(samples: FloatArray): FloatArray {
        var start = 0
        var end = samples.size
        while (start < end && abs(samples[start]) < 0.0015f) start++
        while (end > start && abs(samples[end - 1]) < 0.0015f) end--
        if (start >= end) return FloatArray(0)
        return samples.copyOfRange(start, end)
    }

    private fun cleanVoiceText(text: String): String {
        var fixed = text.trim()
        fixed = Regex("[、。！!？?]+").replace(fixed, "")
        fixed = Regex("[ \\t　]+").replace(fixed, " ")
        fixed = Regex("(?<=[ぁ-んァ-ヶ一-龥々〆ヵー0-9０-９])\\s+(?=[ぁ-んァ-ヶ一-龥々〆ヵー0-9０-９])")
            .replace(fixed, "")
        fixed = Regex("(\\d{1,2})\\s*時\\s*[2二ニ](?=[^\\d]|$)").replace(fixed, "$1時に")
        fixed = Regex("((?:洗濯物|布団|シーツ|タオル|衣類|服)を?)押す").replace(fixed, "$1干す")
        return fixed.trim()
    }
}

private class PcmRecorder(private val context: Context) {
    @Volatile var isRecording = false
        private set
    private var recorder: AudioRecord? = null
    private var thread: Thread? = null
    private val chunks = mutableListOf<ShortArray>()

    @SuppressLint("MissingPermission")
    fun start() {
        if (isRecording) return
        if (!hasAudioPermission()) throw IllegalStateException("RECORD_AUDIO permission is missing")
        val minBytes = AudioRecord.getMinBufferSize(
            16000,
            AudioFormat.CHANNEL_IN_MONO,
            AudioFormat.ENCODING_PCM_16BIT,
        )
        val bufferBytes = max(minBytes, 4096)
        val audioFormat = AudioFormat.Builder()
            .setSampleRate(16000)
            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
            .setChannelMask(AudioFormat.CHANNEL_IN_MONO)
            .build()
        val audioRecord = AudioRecord.Builder()
            .setAudioSource(MediaRecorder.AudioSource.VOICE_RECOGNITION)
            .setAudioFormat(audioFormat)
            .setBufferSizeInBytes(bufferBytes)
            .build()
        chunks.clear()
        isRecording = true
        recorder = audioRecord
        audioRecord.startRecording()
        thread = Thread {
            val buffer = ShortArray(bufferBytes / 2)
            while (isRecording) {
                val read = audioRecord.read(buffer, 0, buffer.size)
                if (read > 0) {
                    synchronized(chunks) { chunks.add(buffer.copyOf(read)) }
                }
            }
        }.also { it.name = "tpod-pcm-recorder"; it.start() }
    }

    fun stop(): FloatArray {
        if (!isRecording) return FloatArray(0)
        isRecording = false
        recorder?.run {
            try {
                stop()
            } catch (_: Exception) {
            }
        }
        thread?.join(250)
        thread = null
        recorder?.run {
            release()
        }
        recorder = null
        val snapshot = synchronized(chunks) { chunks.toList().also { chunks.clear() } }
        val total = snapshot.sumOf { it.size }
        val out = FloatArray(total)
        var index = 0
        for (chunk in snapshot) {
            for (sample in chunk) {
                out[index++] = sample / 32768.0f
            }
        }
        return out
    }

    private fun hasAudioPermission(): Boolean {
        return context.checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED
    }
}

private class LocalLlmEngine(private val context: Context) : TaskLlmParser, LocalLlmStatus {
    private var unavailableReason: String = "model_missing"
    private val structuredParsingEnabled = true
    private val disabledUntilMs = AtomicLong(0L)
    private val timeoutMs = 8_000L
    private val crashCooldownMs = 60L * 60L * 1000L

    override fun status(): String {
        val path = findLocalLlmModelPath(context)
        val now = System.currentTimeMillis()
        return when {
            path == null -> "rules (LLM model missing)"
            !structuredParsingEnabled -> "rules (LLM installed, parser disabled)"
            disabledUntilMs.get() > now -> "rules (LLM cooldown)"
            unavailableReason != "model_missing" -> "rules (LLM unavailable: $unavailableReason)"
            else -> "llama.cpp local LLM ready: ${path.name}"
        }
    }

    override fun parse(text: String): TaskPayload? {
        return parse(text, "ja")
    }

    override fun parse(text: String, language: String): TaskPayload? {
        if (!structuredParsingEnabled) return null
        val input = text.replace(Regex("\\s+"), " ").trim()
        val maxInputLength = if (language == "en") 96 else 72
        if (input.isBlank() || input.length > maxInputLength) return null
        if (disabledUntilMs.get() > System.currentTimeMillis()) return null
        if (findLocalLlmModelPath(context) == null) {
            unavailableReason = "model_missing"
            return null
        }
        val raw = requestIsolatedParse(input, language) ?: return null
        return TaskPayloadParser.fromLlmText(text, raw, model = "llama.cpp-local")
    }

    private fun requestIsolatedParse(input: String, language: String): String? {
        if (Looper.myLooper() == Looper.getMainLooper()) return null
        val latch = CountDownLatch(1)
        var raw: String? = null
        var disconnected = false
        var bound = false
        val reply = Messenger(
            object : Handler(Looper.getMainLooper()) {
                override fun handleMessage(msg: Message) {
                    if (msg.what == LocalLlmParseService.MSG_RESULT) {
                        msg.data.getString(LocalLlmParseService.KEY_RAW)?.let {
                            raw = it
                            unavailableReason = "model_missing"
                        }
                        msg.data.getString(LocalLlmParseService.KEY_ERROR)?.let {
                            unavailableReason = it
                        }
                        latch.countDown()
                    } else {
                        super.handleMessage(msg)
                    }
                }
            },
        )
        val connection = object : ServiceConnection {
            override fun onServiceConnected(name: ComponentName?, service: IBinder?) {
                try {
                    if (service == null) {
                        unavailableReason = "llm_null_binder"
                        latch.countDown()
                        return
                    }
                    val msg = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
                    msg.replyTo = reply
                    msg.data = Bundle().apply {
                        putString(LocalLlmParseService.KEY_TEXT, input)
                        putString(LocalLlmParseService.KEY_LANGUAGE, language)
                    }
                    Messenger(service).send(msg)
                } catch (exc: Exception) {
                    unavailableReason = exc.message ?: "llm_send_failed"
                    latch.countDown()
                }
            }

            override fun onServiceDisconnected(name: ComponentName?) {
                disconnected = true
                unavailableReason = "llm_process_disconnected"
                latch.countDown()
            }

            override fun onBindingDied(name: ComponentName?) {
                disconnected = true
                unavailableReason = "llm_process_died"
                latch.countDown()
            }

            override fun onNullBinding(name: ComponentName?) {
                disconnected = true
                unavailableReason = "llm_null_binding"
                latch.countDown()
            }
        }
        return try {
            bound = context.bindService(
                Intent(context, LocalLlmParseService::class.java),
                connection,
                Context.BIND_AUTO_CREATE,
            )
            if (!bound) {
                unavailableReason = "llm_bind_failed"
                return null
            }
            val replied = latch.await(timeoutMs, TimeUnit.MILLISECONDS)
            if (!replied || disconnected) {
                unavailableReason = if (!replied) "llm_timeout" else unavailableReason
                disabledUntilMs.set(System.currentTimeMillis() + crashCooldownMs)
                null
            } else {
                raw
            }
        } catch (exc: Exception) {
            unavailableReason = exc.message ?: "llm_request_failed"
            disabledUntilMs.set(System.currentTimeMillis() + crashCooldownMs)
            null
        } finally {
            if (bound) runCatching { context.unbindService(connection) }
        }
    }
}

private class TpodBleClient(
    private val context: Context,
    private val onPacket: (ByteArray) -> Unit,
    private val onConnection: (Boolean) -> Unit,
    private val onSync: (String) -> Unit,
) {
    private val mainHandler = Handler(Looper.getMainLooper())
    private val serviceUuid = UUID.fromString("6e400001-b5a3-f393-e0a9-e50e24dcca9e")
    private val rxUuid = UUID.fromString("6e400002-b5a3-f393-e0a9-e50e24dcca9e")
    private val txUuid = UUID.fromString("6e400003-b5a3-f393-e0a9-e50e24dcca9e")
    private val cccdUuid = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    private val heartbeatIntervalMs = 15_000L
    private val writeTimeoutMs = 6_000L
    private val sleepSyncIntervalMs = 15L * 60L * 1000L
    private val preferences = context.getSharedPreferences("tpod_ble", Context.MODE_PRIVATE)
    private val outbox = ArrayDeque<ByteArray>()
    private var adapter: BluetoothAdapter? = null
    private var gatt: BluetoothGatt? = null
    private var rxCharacteristic: BluetoothGattCharacteristic? = null
    private var scanning = false
    private var connecting = false
    private var connected = false
    private var transportReady = false
    private var serviceDiscoveryStarted = false
    private var scanGeneration = 0
    private var activeScanMode: Int? = null
    private var sleepWatchScan = false
    private var preferredAddress: String? = preferences.getString("last_address", null)
    private var pairingAttemptInProgress = false
    private var writeInFlight = false
    private var writeGeneration = 0
    private var inFlightPayload: ByteArray? = null
    private var sleepReconnectAt = 0L
    private val heartbeatRunnable = object : Runnable {
        override fun run() {
            if (!transportReady) return
            send("PING".toByteArray(Charset.forName("UTF-8")))
            mainHandler.postDelayed(this, heartbeatIntervalMs)
        }
    }

    private val scanCallback = object : ScanCallback() {
        @SuppressLint("MissingPermission")
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            val name = try {
                result.device.name ?: result.scanRecord?.deviceName.orEmpty()
            } catch (_: SecurityException) {
                result.scanRecord?.deviceName.orEmpty()
            }
            val serviceMatch = result.scanRecord?.serviceUuids?.contains(ParcelUuid(serviceUuid)) == true
            if (name in setOf("M5STAMPS3BAT-ADPCM", "M5STAMPS3BAT-LCD") || serviceMatch) {
                if (connected || connecting) return
                Log.d("TPOD_BLE", "scan match: ${result.device.address} $name")
                stopScan()
                rememberDevice(result.device)
                connect(result.device)
            }
        }
    }

    private val gattCallback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(gatt: BluetoothGatt, status: Int, newState: Int) {
            if (this@TpodBleClient.gatt !== gatt) {
                try {
                    gatt.close()
                } catch (_: SecurityException) {
                }
                return
            }
            if (status == BluetoothGatt.GATT_SUCCESS && newState == BluetoothGatt.STATE_CONNECTED) {
                pairingAttemptInProgress = false
                connecting = false
                Log.d("TPOD_BLE", "GATT connected: ${gatt.device.address}")
                connected = true
                transportReady = false
                serviceDiscoveryStarted = false
                rxCharacteristic = null
                try {
                    if (!gatt.requestMtu(517)) {
                        beginServiceDiscovery(gatt)
                    }
                } catch (_: SecurityException) {
                    beginServiceDiscovery(gatt)
                }
            } else {
                val retryImmediately = pairingAttemptInProgress
                pairingAttemptInProgress = false
                connecting = false
                val sleepDelayMs = sleepReconnectDelayMs()
                Log.w("TPOD_BLE", "GATT disconnected status=$status state=$newState immediate=$retryImmediately")
                resetTransport()
                try {
                    gatt.close()
                } catch (_: SecurityException) {
                }
                if (sleepDelayMs != null && !retryImmediately) {
                    mainHandler.postDelayed({ startSleepWatchScan() }, 3000L)
                    mainHandler.postDelayed({ reconnect(immediate = false) }, sleepDelayMs)
                } else {
                    mainHandler.postDelayed({ reconnect(immediate = retryImmediately) }, 1200L)
                }
            }
        }

        override fun onMtuChanged(gatt: BluetoothGatt, mtu: Int, status: Int) {
            beginServiceDiscovery(gatt)
        }

        override fun onServicesDiscovered(gatt: BluetoothGatt, status: Int) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                disconnectForRetry(gatt)
                return
            }
            val service: BluetoothGattService = gatt.getService(serviceUuid) ?: run {
                disconnectForRetry(gatt)
                return
            }
            rxCharacteristic = service.getCharacteristic(rxUuid)
            if (rxCharacteristic == null) {
                disconnectForRetry(gatt)
                return
            }
            val tx = service.getCharacteristic(txUuid)
            if (tx == null) {
                markTransportReady()
                return
            }
            try {
                gatt.setCharacteristicNotification(tx, true)
                val descriptor = tx.getDescriptor(cccdUuid)
                if (descriptor == null) {
                    markTransportReady()
                    return
                }
                val enableValue =
                    if ((tx.properties and BluetoothGattCharacteristic.PROPERTY_NOTIFY) != 0) {
                        BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                    } else {
                        BluetoothGattDescriptor.ENABLE_INDICATION_VALUE
                    }
                descriptor.value = enableValue
                if (!gatt.writeDescriptor(descriptor)) {
                    disconnectForRetry(gatt)
                }
            } catch (_: SecurityException) {
                disconnectForRetry(gatt)
            }
        }

        override fun onDescriptorWrite(
            gatt: BluetoothGatt,
            descriptor: BluetoothGattDescriptor,
            status: Int,
        ) {
            if (descriptor.uuid != cccdUuid) return
            if (status == BluetoothGatt.GATT_SUCCESS) {
                markTransportReady()
            } else {
                disconnectForRetry(gatt)
            }
        }

        override fun onCharacteristicWrite(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            status: Int,
        ) {
            val completedPayload = inFlightPayload
            val failedPayload = if (status == BluetoothGatt.GATT_SUCCESS) null else completedPayload
            synchronized(outbox) {
                if (failedPayload != null) {
                    outbox.addFirst(failedPayload)
                }
            }
            inFlightPayload = null
            writeInFlight = false
            writeGeneration += 1
            if (status == BluetoothGatt.GATT_SUCCESS) {
                Log.d("TPOD_BLE", "write complete")
                completedPayload?.let { payload ->
                    onSync(payloadLabel(payload))
                }
                flush()
            } else {
                Log.w("TPOD_BLE", "write failed: $status")
                disconnectForRetry(gatt, 800)
            }
        }

        override fun onCharacteristicChanged(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic) {
            handleNotification(characteristic.value)
        }

        override fun onCharacteristicChanged(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray,
        ) {
            handleNotification(value)
        }
    }

    private fun startHeartbeat() {
        mainHandler.removeCallbacks(heartbeatRunnable)
        mainHandler.postDelayed(heartbeatRunnable, heartbeatIntervalMs)
    }

    private fun stopHeartbeat() {
        mainHandler.removeCallbacks(heartbeatRunnable)
    }

    private fun beginServiceDiscovery(activeGatt: BluetoothGatt) {
        if (!connected || serviceDiscoveryStarted) return
        serviceDiscoveryStarted = true
        try {
            if (!activeGatt.discoverServices()) {
                disconnectForRetry(activeGatt)
            }
        } catch (_: SecurityException) {
            disconnectForRetry(activeGatt)
        }
    }

    private fun markTransportReady() {
        if (!connected || transportReady || rxCharacteristic == null) return
        transportReady = true
        clearSleepReconnect()
        Log.d("TPOD_BLE", "transport ready")
        onConnection(true)
        send("BATREQ".toByteArray(Charset.forName("UTF-8")))
        flush()
        startHeartbeat()
    }

    private fun resetTransport() {
        stopHeartbeat()
        val wasReady = transportReady
        connecting = false
        connected = false
        transportReady = false
        serviceDiscoveryStarted = false
        writeInFlight = false
        writeGeneration += 1
        inFlightPayload = null
        rxCharacteristic = null
        if (wasReady) onConnection(false)
    }

    @SuppressLint("MissingPermission")
    private fun disconnectForRetry(activeGatt: BluetoothGatt, delayMs: Long = 1200) {
        resetTransport()
        try {
            activeGatt.disconnect()
        } catch (_: SecurityException) {
        }
        mainHandler.postDelayed({ reconnect(immediate = true) }, delayMs)
    }

    fun start() {
        val manager = context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager ?: return
        adapter = manager.adapter
        reconnect(immediate = false)
    }

    fun reconnect(immediate: Boolean = true) {
        if (!hasBlePermission()) return
        if (immediate) {
            clearSleepReconnect()
        }
        if (connected || connecting) return
        if (scanning) {
            if (immediate && activeScanMode != ScanSettings.SCAN_MODE_LOW_LATENCY) {
                stopScan()
            } else {
                return
            }
        }
        writeInFlight = false
        writeGeneration += 1
        inFlightPayload = null
        startScan(immediate)
    }

    @SuppressLint("MissingPermission")
    fun pairFromQr(payload: String): Map<String, Any?> {
        val encodedAddress = Regex("^TPODPAIR\\|([0-9A-F]{2}(?::[0-9A-F]{2}){5})$", RegexOption.IGNORE_CASE)
            .find(payload.trim())
            ?.groupValues
            ?.getOrNull(1)
        if (encodedAddress == null) {
            return mapOf("paired" to false, "reason" to "invalid_qr")
        }
        if (!hasBlePermission()) return mapOf("paired" to false, "reason" to "permission")
        val localAdapter = adapter ?: run {
            val manager = context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager
            manager?.adapter?.also { adapter = it }
        } ?: return mapOf("paired" to false, "reason" to "bluetooth_unavailable")
        if (!localAdapter.isEnabled) {
            return mapOf("paired" to false, "reason" to "bluetooth_disabled")
        }
        if (transportReady) {
            return mapOf("paired" to true, "alreadyConnected" to true)
        }

        // ESP32-S3 exposes its BLE address one increment above the base MAC on
        // some boards. Try that address first, then fall back to service scan.
        stopScan()
        pairingAttemptInProgress = true
        try {
            gatt?.disconnect()
            gatt?.close()
            resetTransport()
            gatt = null
            val device = localAdapter.getRemoteDevice(incrementLastAddressByte(encodedAddress))
            rememberDevice(device)
            connect(device)
        } catch (_: SecurityException) {
            pairingAttemptInProgress = false
            return mapOf("paired" to false, "reason" to "permission")
        } catch (_: IllegalArgumentException) {
            pairingAttemptInProgress = false
            startScan(immediate = true)
        }
        return mapOf("paired" to true, "connecting" to true)
    }

    fun send(payload: ByteArray) {
        val payloadText = String(payload, Charset.forName("UTF-8"))
        val screenPayload = isScreenPayload(payload)
        val languagePayload = isLanguagePayload(payload)
        synchronized(outbox) {
            if (screenPayload || languagePayload) {
                val retained = ArrayDeque<ByteArray>()
                while (outbox.isNotEmpty()) {
                    val queued = outbox.removeFirst()
                    val superseded = shouldSupersedeQueuedTpodPayload(
                        String(queued, Charset.forName("UTF-8")),
                        payloadText,
                    )
                    if (!superseded) retained.addLast(queued)
                }
                outbox.addAll(retained)
            }
            if (outbox.size >= 16) outbox.removeFirst()
            outbox.add(payload)
        }
        Log.d("TPOD_BLE", "queue ${payloadLabel(payload)} bytes=${payload.size}")
        flush()
        if (!connected) {
            if (screenPayload && sleepReconnectDelayMs() != null) {
                Log.d("TPOD_BLE", "screen queued until TPOD wake or 15min sync")
                startSleepWatchScan()
            } else {
                reconnect(immediate = true)
            }
        }
    }

    fun close() {
        stopScan()
        try {
            gatt?.disconnect()
            gatt?.close()
        } catch (_: SecurityException) {
        }
        resetTransport()
        gatt = null
    }

    @SuppressLint("MissingPermission")
    private fun startSleepWatchScan() {
        if (!hasBlePermission() || connected || sleepReconnectDelayMs() == null) return
        if (scanning) {
            if (sleepWatchScan) return
            if (activeScanMode == ScanSettings.SCAN_MODE_LOW_LATENCY) return
            stopScan()
        }
        startScan(immediate = false, continuous = true)
    }

    private fun startScan(immediate: Boolean, continuous: Boolean = false) {
        if (!hasBlePermission()) return
        val scanner = adapter?.bluetoothLeScanner ?: return
        scanning = true
        sleepWatchScan = continuous
        activeScanMode = when {
            immediate -> ScanSettings.SCAN_MODE_LOW_LATENCY
            continuous -> ScanSettings.SCAN_MODE_BALANCED
            else -> ScanSettings.SCAN_MODE_LOW_POWER
        }
        val generation = ++scanGeneration
        try {
            val filters = mutableListOf(
                ScanFilter.Builder().setServiceUuid(ParcelUuid(serviceUuid)).build(),
                ScanFilter.Builder().setDeviceName("M5STAMPS3BAT-ADPCM").build(),
            )
            preferredAddress?.let { address ->
                filters += ScanFilter.Builder().setDeviceAddress(address).build()
            }
            val settings = ScanSettings.Builder()
                .setScanMode(activeScanMode ?: ScanSettings.SCAN_MODE_LOW_POWER)
                .build()
            scanner.startScan(filters, settings, scanCallback)
            if (!continuous) {
                mainHandler.postDelayed({
                    if (generation != scanGeneration) return@postDelayed
                    stopScan()
                    if (!connected) {
                        val restMs = if (immediate) 800L else 52_000L
                        mainHandler.postDelayed({ reconnect(immediate = immediate) }, restMs)
                    }
                }, 8000)
            }
        } catch (_: SecurityException) {
            scanning = false
            sleepWatchScan = false
            activeScanMode = null
        }
    }

    @SuppressLint("MissingPermission")
    private fun stopScan() {
        if (!scanning) return
        scanning = false
        activeScanMode = null
        sleepWatchScan = false
        ++scanGeneration
        try {
            adapter?.bluetoothLeScanner?.stopScan(scanCallback)
        } catch (_: SecurityException) {
        }
    }

    @SuppressLint("MissingPermission")
    private fun connect(device: BluetoothDevice) {
        if (!hasBlePermission() || connected || connecting) return
        connecting = true
        rememberDevice(device)
        try {
            gatt = device.connectGatt(context, false, gattCallback, BluetoothDevice.TRANSPORT_LE)
        } catch (_: SecurityException) {
            connecting = false
        } catch (_: IllegalArgumentException) {
            connecting = false
        }
    }

    @SuppressLint("MissingPermission")
    private fun rememberDevice(device: BluetoothDevice) {
        val address = try {
            device.address
        } catch (_: SecurityException) {
            null
        } ?: return
        preferredAddress = address
        preferences.edit().putString("last_address", address).apply()
    }

    @SuppressLint("MissingPermission")
    private fun flush() {
        if (!transportReady || writeInFlight) return
        val characteristic = rxCharacteristic ?: return
        val activeGatt = gatt ?: return
        val payload = synchronized(outbox) {
            if (outbox.isEmpty()) null else outbox.removeFirst()
        } ?: return
        try {
            Log.d("TPOD_BLE", "write ${payloadLabel(payload)} bytes=${payload.size}")
            characteristic.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
            characteristic.value = payload
            writeInFlight = true
            inFlightPayload = payload
            val writeToken = ++writeGeneration
            val accepted = activeGatt.writeCharacteristic(characteristic)
            if (!accepted) {
                synchronized(outbox) {
                    outbox.addFirst(payload)
                }
                inFlightPayload = null
                writeInFlight = false
                writeGeneration += 1
                disconnectForRetry(activeGatt, 500)
                return
            }
            mainHandler.postDelayed({
                if (!writeInFlight || writeGeneration != writeToken || inFlightPayload !== payload) {
                    return@postDelayed
                }
                Log.w("TPOD_BLE", "write timeout: ${payloadLabel(payload)} bytes=${payload.size}")
                synchronized(outbox) {
                    outbox.addFirst(payload)
                }
                inFlightPayload = null
                writeInFlight = false
                writeGeneration += 1
                val timedOutGatt = gatt
                if (timedOutGatt != null) {
                    disconnectForRetry(timedOutGatt, 500)
                } else {
                    reconnect(immediate = true)
                }
            }, writeTimeoutMs)
        } catch (_: SecurityException) {
            synchronized(outbox) {
                outbox.addFirst(payload)
            }
            inFlightPayload = null
            writeInFlight = false
            writeGeneration += 1
        }
    }

    private fun handleNotification(value: ByteArray?) {
        if (value == null || value.isEmpty()) return
        if (handleSleepHint(value)) return
        onPacket(value)
    }

    private fun handleSleepHint(value: ByteArray): Boolean {
        val text = value.toString(Charset.forName("UTF-8")).trim()
        if (!text.startsWith("SLEEP|", ignoreCase = true)) return false
        val fields = mutableMapOf<String, String>()
        text.split("|").drop(1).forEach { part ->
            val separator = part.indexOf('=')
            if (separator > 0) {
                fields[part.substring(0, separator).trim().lowercase(Locale.US)] =
                    part.substring(separator + 1).trim()
            }
        }
        val delayMs = fields["ms"]
            ?.toLongOrNull()
            ?.coerceIn(15_000L, sleepSyncIntervalMs)
            ?: sleepSyncIntervalMs
        sleepReconnectAt = System.currentTimeMillis() + delayMs
        Log.d("TPOD_BLE", "sleep sync hint: ${delayMs}ms")
        return true
    }

    private fun sleepReconnectDelayMs(): Long? {
        val delayMs = sleepReconnectAt - System.currentTimeMillis()
        return if (delayMs > 0L) delayMs else null
    }

    private fun clearSleepReconnect() {
        sleepReconnectAt = 0L
    }

    private fun isScreenPayload(payload: ByteArray): Boolean =
        String(payload, Charset.forName("UTF-8")).startsWith("TPODSHARD|")

    private fun isLanguagePayload(payload: ByteArray): Boolean =
        String(payload, Charset.forName("UTF-8")).startsWith("TPODLANG|")

    private fun payloadLabel(payload: ByteArray): String = when {
        isScreenPayload(payload) -> "screen"
        isLanguagePayload(payload) -> "language"
        String(payload, Charset.forName("UTF-8")) == "PING" -> "ping"
        String(payload, Charset.forName("UTF-8")).startsWith("TIME|") -> "time"
        else -> "command"
    }

    private fun incrementLastAddressByte(address: String): String {
        val bytes = address.split(':').map { it.toInt(16) }.toMutableList()
        bytes[bytes.lastIndex] = (bytes.last() + 1) and 0xff
        return bytes.joinToString(":") { value -> "%02X".format(Locale.US, value) }
    }

    private fun hasBlePermission(): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            context.checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN) == PackageManager.PERMISSION_GRANTED &&
                context.checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED
        } else {
            true
        }
    }
}

private fun cleanField(value: String, maxChars: Int): String {
    return value
        .replace(Regex("[\\r\\n\\t]+"), " ")
        .replace("|", "｜")
        .trim()
        .take(maxChars)
}

private fun cleanTaskBody(value: String, maxChars: Int): String {
    return value
        .replace("\r", "\n")
        .replace("\t", " ")
        .replace("|", "｜")
        .split("\n")
        .map { Regex(" +").replace(it, " ").trim() }
        .filter { it.isNotBlank() }
        .joinToString("\n")
        .take(maxChars)
}

private fun consoleText(value: String): String {
    var text = cleanField(value, 220).ifBlank { ">READY" }
    val upper = text.uppercase(Locale.US)
    text = when {
        "REC" in upper || text.lowercase(Locale.US) == "listening" -> "LISTENING"
        "ANALYZ" in upper || text.lowercase(Locale.US) == "working" -> "ANALYZING"
        "SEARCH" in upper || text.lowercase(Locale.US) == "searching" -> "SEARCHING"
        "READY" in upper -> "READY"
        "ERROR" in upper -> "ERROR"
        else -> text
    }
    text = Regex("^[●◌⚠\\s>]+").replace(text, "").replace("…", "").trim()
    return ">${text.ifBlank { "READY" }}"
}

private fun truncateUtf8(text: String, maxBytes: Int): String {
    if (maxBytes <= 0) return ""
    val builder = StringBuilder()
    var used = 0
    for (char in text) {
        val bytes = char.toString().toByteArray(Charset.forName("UTF-8")).size
        if (used + bytes > maxBytes) break
        builder.append(char)
        used += bytes
    }
    return builder.toString()
}

internal fun parseBatteryTelemetry(text: String): BatteryTelemetry? {
    val trimmed = text.trim()
    if (!trimmed.startsWith("BAT|") &&
        !trimmed.startsWith("VBAT", ignoreCase = true) &&
        !trimmed.startsWith("BAT:", ignoreCase = true)
    ) {
        return null
    }

    val fields = mutableMapOf<String, String>()
    if (trimmed.startsWith("BAT|")) {
        trimmed.split("|").drop(1).forEach { part ->
            val separator = part.indexOf('=')
            if (separator > 0) {
                fields[part.substring(0, separator).trim().lowercase(Locale.US)] =
                    part.substring(separator + 1).trim()
            }
        }
    } else {
        Regex("([A-Za-z0-9_]+)\\s*[:=]\\s*([0-9.]+)").findAll(trimmed).forEach {
            fields[it.groupValues[1].lowercase(Locale.US)] = it.groupValues[2]
        }
    }

    fun mvFor(vararg keys: String): Int {
        for (key in keys) {
            val raw = fields[key.lowercase(Locale.US)] ?: continue
            val numeric = raw.toFloatOrNull() ?: continue
            return if (numeric < 20f) (numeric * 1000f).roundToIntSafe() else numeric.roundToIntSafe()
        }
        return 0
    }

    fun percentFor(vararg keys: String): Int? {
        for (key in keys) {
            val raw = fields[key.lowercase(Locale.US)] ?: continue
            val numeric = raw.toFloatOrNull() ?: continue
            return numeric.roundToIntSafe().coerceIn(0, 100)
        }
        return null
    }

    val vbat = mvFor("vbat", "bat", "vbatmv", "battery")
    if (vbat <= 0) return null
    val vin = mvFor("vin", "usb", "vinmv")
    val five = mvFor("five", "5v", "5vinout", "fivevoltmv")
    val explicitSource = fields["src"] ?: fields["source"]
    val explicitMode = fields["mode"] ?: fields["state"]
    val voltageSuggestsExternal = vin >= 4300 || five >= 4300
    val source = explicitSource ?: if (voltageSuggestsExternal) "usb" else "bat"
    val mode = explicitMode ?: if (voltageSuggestsExternal) "usb" else "battery"
    val firmwarePercent = percentFor(
        "tpod_pct",
        "body_pct",
        "pct",
        "raw_pct",
        "percent",
        "batterypercent",
        "battery_pct",
    )

    return BatteryTelemetry(
        vbatMv = vbat,
        vinMv = vin,
        fiveVoltMv = five,
        source = source,
        mode = mode,
        firmwarePercent = firmwarePercent,
    )
}

private fun Float.roundToIntSafe(): Int = when {
    isNaN() || isInfinite() -> 0
    this > Int.MAX_VALUE -> Int.MAX_VALUE
    this < Int.MIN_VALUE -> Int.MIN_VALUE
    else -> roundToInt()
}
