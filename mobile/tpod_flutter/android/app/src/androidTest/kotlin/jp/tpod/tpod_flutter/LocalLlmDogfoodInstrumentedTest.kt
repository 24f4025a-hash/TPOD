package jp.tpod.tpod_flutter

import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.ServiceConnection
import android.os.Bundle
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import android.os.Message
import android.os.Messenger
import android.os.SystemClock
import android.util.Log
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File
import java.util.concurrent.CountDownLatch
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit

@RunWith(AndroidJUnit4::class)
class LocalLlmDogfoodInstrumentedTest {
    private data class DogfoodCase(
        val input: String,
        val expectedTask: String,
        val expectedDeadline: String = "",
    )

    @Test
    fun dogfoodIsolatedTaskParserSamples() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        val context = instrumentation.targetContext
        val model = findLocalLlmModelPath(context)
        val report = StringBuilder()
        val failures = mutableListOf<String>()
        report.appendLine("model=${model?.absolutePath ?: "missing"} size=${model?.length() ?: 0}")
        val cases = listOf(
            DogfoodCase("8時からデート", "デート", "8時"),
            DogfoodCase("明日の朝ゴミ出し忘れないように", "ゴミ出し", "明日の朝"),
            DogfoodCase("帰りに牛乳と卵、あと電池買う", "牛乳と卵と電池を買う"),
            DogfoodCase("金曜までにレポートの図だけ直す", "レポートの図だけ直す", "金曜まで"),
            DogfoodCase("母にあとで電話、できれば夜", "母に電話", "夜"),
            DogfoodCase("カフェで山田さんに請求書送る", "山田さんに請求書送る"),
            DogfoodCase("来週火曜の15時に歯医者", "歯医者", "来週火曜15時"),
            DogfoodCase("えっと、薬飲むの夜にして", "薬を飲む", "夜"),
            DogfoodCase("昼休みに銀行で振込", "銀行", "昼休み"),
            DogfoodCase("明後日までにプレゼン資料を3枚追加", "プレゼン資料を3枚追加", "明後日まで"),
            DogfoodCase("今日中にtpodの電池ログ確認", "tpodの電池ログ", "今日中"),
            DogfoodCase("週末キャンプの持ち物リスト作る", "キャンプの持ち物リスト作る", "週末"),
        )

        if (model == null) {
            writeReport(context, report.appendLine("status=model_missing").toString())
            assertTrue("missing local LLM model", false)
        }

        val responses = LinkedBlockingQueue<Bundle>()
        val reply = Messenger(
            Handler(Looper.getMainLooper()) { msg ->
                if (msg.what == LocalLlmParseService.MSG_RESULT) {
                    responses.offer(Bundle(msg.data))
                    true
                } else {
                    false
                }
            },
        )
        val connected = CountDownLatch(1)
        val disconnected = CountDownLatch(1)
        var serviceMessenger: Messenger? = null
        var bound = false
        val connection = object : ServiceConnection {
            override fun onServiceConnected(name: ComponentName?, service: IBinder?) {
                serviceMessenger = service?.let { Messenger(it) }
                connected.countDown()
            }

            override fun onServiceDisconnected(name: ComponentName?) {
                disconnected.countDown()
            }

            override fun onBindingDied(name: ComponentName?) {
                disconnected.countDown()
            }

            override fun onNullBinding(name: ComponentName?) {
                disconnected.countDown()
            }
        }

        try {
            instrumentation.runOnMainSync {
                bound = context.bindService(
                    Intent(context, LocalLlmParseService::class.java),
                    connection,
                    Context.BIND_AUTO_CREATE,
                )
            }
            assertTrue("bind LocalLlmParseService", bound)
            assertTrue("connect LocalLlmParseService", connected.await(10, TimeUnit.SECONDS))
            val messenger = serviceMessenger
            assertTrue("service messenger missing", messenger != null)

            for ((index, case) in cases.withIndex()) {
                val started = SystemClock.elapsedRealtime()
                val msg = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
                msg.replyTo = reply
                msg.data = Bundle().apply {
                    putString(LocalLlmParseService.KEY_TEXT, case.input)
                }
                runCatching { messenger!!.send(msg) }.onFailure { exc ->
                    report.appendLine("${index + 1}. ${case.input}")
                    report.appendLine("  send_error=${exc::class.java.simpleName}:${exc.message}")
                    continue
                }
                val bundle = responses.poll(30, TimeUnit.SECONDS)
                val elapsed = SystemClock.elapsedRealtime() - started
                val raw = bundle?.getString(LocalLlmParseService.KEY_RAW).orEmpty()
                val error = bundle?.getString(LocalLlmParseService.KEY_ERROR).orEmpty()
                val parsed = raw.takeIf { it.isNotBlank() }
                    ?.let { TaskPayloadParser.fromLlmText(case.input, it, model = "dogfood") }
                val task = parsed?.tasks?.firstOrNull()?.task.orEmpty()
                val deadline = parsed?.tasks?.firstOrNull()?.deadline.orEmpty()
                val taskHit = case.expectedTask.isBlank() || task.contains(case.expectedTask) || case.expectedTask.contains(task)
                val deadlineHit = case.expectedDeadline.isBlank() ||
                    deadline.contains(case.expectedDeadline) ||
                    case.expectedDeadline.contains(deadline)

                report.appendLine("${index + 1}. ${case.input}")
                report.appendLine("  expected=${case.expectedTask}|${case.expectedDeadline}")
                report.appendLine("  elapsed=${elapsed}ms error=${error.ifBlank { "-" }}")
                report.appendLine("  raw=${raw.replace('\n', ' ').take(220).ifBlank { "-" }}")
                report.appendLine("  parsed=${task.ifBlank { "-" }}|${deadline.ifBlank { "-" }} hit=$taskHit/$deadlineHit")
                if (error.isNotBlank() || !taskHit || !deadlineHit) {
                    failures += "${case.input} => ${task.ifBlank { "-" }}|${deadline.ifBlank { "-" }} raw=$raw error=$error"
                }

                if (bundle == null || disconnected.count == 0L) {
                    report.appendLine("  stopped=service_disconnected_or_timeout")
                    failures += "${case.input} => service_disconnected_or_timeout"
                    break
                }
            }
        } finally {
            if (bound) {
                instrumentation.runOnMainSync {
                    runCatching { context.unbindService(connection) }
                }
            }
            val finalReport = report.toString()
            Log.i("TPOD_LLM_TEST", "\n$finalReport")
            writeReport(context, finalReport)
        }
        assertTrue("dogfood quality failures:\n${failures.joinToString("\n")}\n\n$report", failures.isEmpty())
    }

    private fun writeReport(context: Context, value: String) {
        File(context.filesDir, "llm_dogfood_report.txt").writeText(value)
    }
}
