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
import java.util.concurrent.CountDownLatch
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class LocalLlmInstrumentedTest {
    @Test
    fun localLlamaCanParseJapaneseAndCorrectEnglish() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        val model = findLocalLlmModelPath(context)
        assertTrue("missing local GGUF model", model != null && model.isFile && model.length() > 0L)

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
        var serviceMessenger: Messenger? = null
        var bound = false
        val connection = object : ServiceConnection {
            override fun onServiceConnected(name: ComponentName?, service: IBinder?) {
                serviceMessenger = service?.let { Messenger(it) }
                connected.countDown()
            }

            override fun onServiceDisconnected(name: ComponentName?) = Unit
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

            val started = SystemClock.elapsedRealtime()
            val msg = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
            msg.replyTo = reply
            msg.data = Bundle().apply {
                putString(LocalLlmParseService.KEY_TEXT, "明日雨っぽいから傘持つ")
            }
            serviceMessenger!!.send(msg)
            val bundle = responses.poll(30, TimeUnit.SECONDS)
            val elapsed = SystemClock.elapsedRealtime() - started
            val raw = bundle?.getString(LocalLlmParseService.KEY_RAW).orEmpty()
            val error = bundle?.getString(LocalLlmParseService.KEY_ERROR).orEmpty()
            Log.i("TPOD_LLM_TEST", "elapsed=${elapsed}ms raw=${raw.take(500)} error=$error")
            assertTrue("local LLM error: $error", error.isBlank())
            assertTrue("local LLM response should be task pipe: $raw", raw.contains("|") || raw.contains("｜"))

            val englishStarted = SystemClock.elapsedRealtime()
            val englishMessage = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
            englishMessage.replyTo = reply
            englishMessage.data = Bundle().apply {
                putString(
                    LocalLlmParseService.KEY_TEXT,
                    "Uh please remind me to email the budget sheet next Friday at three PM",
                )
                putString(LocalLlmParseService.KEY_LANGUAGE, "en")
            }
            serviceMessenger!!.send(englishMessage)
            val englishBundle = responses.poll(30, TimeUnit.SECONDS)
            val englishElapsed = SystemClock.elapsedRealtime() - englishStarted
            val englishRaw = englishBundle?.getString(LocalLlmParseService.KEY_RAW).orEmpty()
            val englishError = englishBundle?.getString(LocalLlmParseService.KEY_ERROR).orEmpty()
            Log.i(
                "TPOD_LLM_TEST",
                "English elapsed=${englishElapsed}ms raw=${englishRaw.take(500)} error=$englishError",
            )
            assertTrue("English local LLM error: $englishError", englishError.isBlank())
            assertTrue("English summary should be one pipe line: $englishRaw", englishRaw.contains("|"))
            assertTrue(
                "English correction lost the user's task: $englishRaw",
                englishRaw.contains("budget", ignoreCase = true) &&
                    englishRaw.contains("email", ignoreCase = true),
            )

            val accentedStarted = SystemClock.elapsedRealtime()
            val accentedMessage = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
            accentedMessage.replyTo = reply
            accentedMessage.data = Bundle().apply {
                putString(
                    LocalLlmParseService.KEY_TEXT,
                    "リマインドミー2サブミッドホームワークトゥモローラッ5",
                )
                putString(LocalLlmParseService.KEY_LANGUAGE, "en")
            }
            serviceMessenger!!.send(accentedMessage)
            val accentedBundle = responses.poll(30, TimeUnit.SECONDS)
            val accentedElapsed = SystemClock.elapsedRealtime() - accentedStarted
            val accentedRaw = accentedBundle?.getString(LocalLlmParseService.KEY_RAW).orEmpty()
            val accentedError = accentedBundle?.getString(LocalLlmParseService.KEY_ERROR).orEmpty()
            Log.i(
                "TPOD_LLM_TEST",
                "Accented English elapsed=${accentedElapsed}ms raw=${accentedRaw.take(500)} error=$accentedError",
            )
            assertTrue("Accented English local LLM error: $accentedError", accentedError.isBlank())
            assertTrue(
                "Accented English correction lost homework: $accentedRaw",
                accentedRaw.contains("homework", ignoreCase = true) &&
                    accentedRaw.contains("submit", ignoreCase = true),
            )

            fun summarizeEnglish(label: String, input: String): String {
                val caseStarted = SystemClock.elapsedRealtime()
                val message = Message.obtain(null, LocalLlmParseService.MSG_PARSE)
                message.replyTo = reply
                message.data = Bundle().apply {
                    putString(LocalLlmParseService.KEY_TEXT, input)
                    putString(LocalLlmParseService.KEY_LANGUAGE, "en")
                }
                serviceMessenger!!.send(message)
                val result = responses.poll(30, TimeUnit.SECONDS)
                val caseElapsed = SystemClock.elapsedRealtime() - caseStarted
                val caseRaw = result?.getString(LocalLlmParseService.KEY_RAW).orEmpty()
                val caseError = result?.getString(LocalLlmParseService.KEY_ERROR).orEmpty()
                Log.i("TPOD_LLM_TEST", "$label elapsed=${caseElapsed}ms raw=$caseRaw error=$caseError")
                assertTrue("$label local LLM error: $caseError", caseError.isBlank())
                assertTrue("$label response needs task|when: $caseRaw", caseRaw.contains("|"))
                return caseRaw
            }

            val errand = summarizeEnglish(
                "Errand",
                "I need to pick up the dry cleaning tomorrow at six",
            )
            assertTrue("Errand summary lost action: $errand", errand.contains("pick up", true))
            assertTrue("Errand summary lost object: $errand", errand.contains("dry cleaning", true))
            assertTrue("Errand summary needs a time hint: $errand", errand.substringAfter("|").isNotBlank())

            val shopping = summarizeEnglish(
                "Shopping",
                "Please remember to buy bread, yogurt, and a USB-C cable Saturday at four",
            )
            assertTrue("Shopping summary lost bread: $shopping", shopping.contains("bread", true))
            assertTrue("Shopping summary lost yogurt: $shopping", shopping.contains("yogurt", true))
            assertTrue("Shopping summary lost cable: $shopping", shopping.contains("USB-C cable", true))
            assertTrue("Shopping summary lost action: $shopping", shopping.contains("buy", true))
            assertTrue("Shopping summary needs a time hint: $shopping", shopping.substringAfter("|").isNotBlank())

            val technical = summarizeEnglish(
                "Technical",
                "Could you remind me to review PR 482 with Mika next Monday at ten AM",
            )
            assertTrue("Technical summary lost PR: $technical", technical.contains("PR 482", true))
            assertTrue("Technical summary lost Mika: $technical", technical.contains("Mika", true))
            val technicalSchedule = EnglishTaskInterpreter.parse(technical.replace('|', ' '))
                .tasks
                .firstOrNull()
                ?.scheduledAtMillis
            assertTrue(
                "Technical summary must retain a parseable time, whether before or after the pipe: $technical",
                technicalSchedule != null,
            )
        } finally {
            if (bound) {
                instrumentation.runOnMainSync {
                    runCatching { context.unbindService(connection) }
                }
            }
        }
    }
}
