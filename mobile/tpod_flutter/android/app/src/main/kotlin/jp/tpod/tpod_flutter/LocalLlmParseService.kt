package jp.tpod.tpod_flutter

import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.Bundle
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import android.os.Message
import android.os.Messenger
import android.util.Log
import com.arm.aichat.AiChat
import com.arm.aichat.InferenceEngine
import java.io.File
import java.util.concurrent.Executors
import kotlinx.coroutines.flow.filter
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.collect
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withTimeout

class LocalLlmParseService : Service() {
    companion object {
        const val MSG_PARSE = 1
        const val MSG_RESULT = 2
        const val KEY_TEXT = "text"
        const val KEY_LANGUAGE = "language"
        const val KEY_RAW = "raw"
        const val KEY_ERROR = "error"
    }

    private val worker = Executors.newSingleThreadExecutor()
    private var inference: InferenceEngine? = null
    private var loadedModelPath: String? = null
    private val messenger = Messenger(
        object : Handler(Looper.getMainLooper()) {
            override fun handleMessage(msg: Message) {
                if (msg.what != MSG_PARSE) {
                    super.handleMessage(msg)
                    return
                }
                val input = msg.data.getString(KEY_TEXT).orEmpty()
                val language = if (msg.data.getString(KEY_LANGUAGE) == "en") "en" else "ja"
                val replyTo = msg.replyTo ?: return
                worker.execute {
                    val result = runCatching { parse(input, language) }
                    val out = Message.obtain(null, MSG_RESULT)
                    out.data = Bundle().apply {
                        result.getOrNull()?.let { putString(KEY_RAW, it) }
                        result.exceptionOrNull()?.let { putString(KEY_ERROR, it.message ?: "llm_failed") }
                    }
                    runCatching { replyTo.send(out) }
                }
            }
        },
    )

    override fun onBind(intent: Intent?): IBinder = messenger.binder

    override fun onDestroy() {
        runCatching { inference?.destroy() }
        inference = null
        loadedModelPath = null
        worker.shutdownNow()
        super.onDestroy()
    }

    private fun parse(input: String, language: String): String {
        val cleaned = input.replace(Regex("\\s+"), " ").trim()
        require(cleaned.isNotBlank()) { "empty_input" }
        require(cleaned.length <= 96) { "input_too_long" }
        val llm = ensureInference()
        if (language == "en") return parseEnglish(llm, cleaned)
        val deadlineHint = extractDeadlineHint(cleaned)
        val deadlineInstruction = deadlineHint.ifBlank { "なし" }
        val prompt = """
            雑な日本語メモを、実行できる短いタスク1件に直す。
            出力は必ず「タスク|日時」の1行だけ。priorityは絶対に出さない。
            日時欄はこの候補だけ使う: $deadlineInstruction
            候補が「なし」なら日時欄は必ず空欄。日時を推測しない。例の日時を流用しない。
            買い物は品目を全部残す。
            牛乳と卵買う => 牛乳と卵を買う|
            明日雨っぽいから傘持つ => 傘を持つ|明日
            入力: $cleaned
            出力:
        """.trimIndent()
        Log.d("TPOD_LLM", "llama prompt chars=${prompt.length}")
        return runBlocking {
            withTimeout(7_500L) {
                val out = StringBuilder()
                // Output is constrained to one short "task|deadline" line.
                // Longer generation repeatedly exceeded Pixel's 7.5 s budget
                // after the useful answer had already been produced.
                llm.sendUserPrompt(prompt, predictLength = 24).collect { token ->
                    out.append(token)
                }
                postProcessLlamaResponse(cleanLlamaResponse(out.toString()), cleaned, deadlineHint)
            }
        }
    }

    private fun parseEnglish(llm: InferenceEngine, input: String): String {
        val promptInput = normalizePhoneticEnglishInput(input)
        val requiredAction = englishActionHint(promptInput)
        val actionInstruction = requiredAction?.let { "Required action verb: $it" }.orEmpty()
        val phoneticKatakana = Regex("[ァ-ヶ]").containsMatchIn(promptInput)
        val prompt = if (phoneticKatakana) {
            """
                Read phonetic katakana as an English reminder and summarize it.
                Output exactly: concise English action and objects|stated date/time
                Never invent. Treat 1-7 without AM/PM as PM.
                リマインドミーホームワークトゥモロー => submit homework|tomorrow
                コールアレックスネクストマンデーアットテン => call Alex|next Monday at 10 AM
                Input: $promptInput
                Output:
            """.trimIndent()
        } else {
            """
                Convert noisy English speech into one concise actionable task.
                Output exactly: essential action and objects|date/time stated by the user
                Remove reminder wording, filler, politeness, and reasons. Keep every name, item, quantity, and technical term. Never invent or answer.
                Keep date/time out of the task. If 1-7 has no AM/PM, use PM.
                $actionInstruction
                Remind me to submit homework tomorrow at 5 => submit homework|tomorrow at 5 PM
                I need to email Alice the revised budget report next Friday at three => email Alice the revised budget report|next Friday at 3 PM
                Remember to buy milk, eggs, and AA batteries tonight at seven => buy milk, eggs, and AA batteries|tonight at 7 PM
                Input: $promptInput
                Output:
            """.trimIndent()
        }
        Log.d("TPOD_LLM", "English task summary prompt chars=${prompt.length}")
        return runBlocking {
            withTimeout(7_500L) {
                val out = StringBuilder()
                llm.sendUserPrompt(prompt, predictLength = 24).collect { token ->
                    out.append(token)
                }
                postProcessEnglishLlamaResponse(cleanLlamaResponse(out.toString()), promptInput)
            }
        }
    }

    private fun ensureInference(): InferenceEngine {
        val modelPath = findModelPath(this) ?: error("model_missing")
        inference?.let {
            if (loadedModelPath == modelPath.absolutePath) return it
            runCatching { it.cleanUp() }
        }

        val engine = AiChat.getInferenceEngine(applicationContext)
        runBlocking {
            withTimeout(10_000L) {
                engine.state
                    .filter { state ->
                        state !is InferenceEngine.State.Uninitialized &&
                            state !is InferenceEngine.State.Initializing
                    }
                    .first()
            }
            if (engine.state.value is InferenceEngine.State.Error) {
                engine.cleanUp()
            }
            if (engine.state.value !is InferenceEngine.State.ModelReady) {
                engine.loadModel(modelPath.absolutePath)
            }
        }
        inference = engine
        loadedModelPath = modelPath.absolutePath
        Log.i("TPOD_LLM", "loaded llama.cpp LLM in dedicated process: ${modelPath.name}")
        return engine
    }
}

fun findLocalLlmModelPath(context: Context): File? = findModelPath(context)

private fun findModelPath(context: Context): File? {
    val candidates = listOfNotNull(
        File("/data/local/tmp/llm/tpod.gguf"),
        File("/data/local/tmp/llm/model.gguf"),
        File("/data/local/tmp/llm/qwen2.5-0.5b-instruct-q4_k_m.gguf"),
        File(context.filesDir, "llm/tpod.gguf"),
        File(context.filesDir, "llm/model.gguf"),
        context.getExternalFilesDir(null)?.let { File(it, "llm/tpod.gguf") },
        context.getExternalFilesDir(null)?.let { File(it, "llm/model.gguf") },
    )
    return candidates.firstOrNull { it.exists() && it.length() > 0L }
        ?: File("/data/local/tmp/llm").listFiles()?.firstOrNull {
            it.isFile && it.extension == "gguf" && it.length() > 0L
        }
}

private fun cleanLlamaResponse(raw: String): String {
    val text = raw.replace("\r", "\n").trim()
    val line = text.lines()
        .map { it.trim() }
        .firstOrNull { it.isNotBlank() && (it.contains("|") || it.contains("｜")) }
        ?: text
    return line
        .substringAfter("=>", line)
        .substringAfter("->", line)
        .trim(' ', '　', '`', '"', '。')
}

private fun postProcessLlamaResponse(raw: String, input: String, deadlineHint: String): String {
    val parts = raw
        .substringBefore("<|im_end|>")
        .substringBefore("入力:")
        .substringBefore("出力:")
        .split(Regex("[|｜]"), limit = 2)
        .map { it.trim(' ', '　', '`', '"', '。') }
    val llmTask = stripTaskTimeNoise(parts.getOrNull(0).orEmpty(), deadlineHint)
    val fallbackTask = inferTaskFromInput(input, deadlineHint)
    val task = if (shouldPreferInputTask(llmTask, fallbackTask, input)) fallbackTask else llmTask
    val safeTask = task.ifBlank { fallbackTask }
        .ifBlank { stripTaskTimeNoise(input, deadlineHint) }
        .replace(Regex("^(?:に|で)(?=[A-Za-z0-9])"), "")
        .let { stripLeadingScheduleConnector(it) }
    return "${safeTask.take(80)}|$deadlineHint"
}

private fun englishActionHint(input: String): String? {
    val actions = listOf(
        "pick up", "follow up", "add", "book", "buy", "call", "cancel", "check", "clean",
        "collect", "confirm", "email", "finish", "fix", "get", "make", "order", "pay",
        "prepare", "read", "reply", "review", "schedule", "send", "submit", "update", "write",
    )
    val lower = input.lowercase()
    return actions.firstOrNull { Regex("\\b${Regex.escape(it)}\\b").containsMatchIn(lower) }
}

private fun normalizePhoneticEnglishInput(input: String): String {
    var out = input
    val replacements = listOf(
        "リマインドミー" to " remind me ",
        "リマインミー" to " remind me ",
        "サブミッド" to " submit ",
        "サブミット" to " submit ",
        "ホームワーク" to " homework ",
        "トゥモロー" to " tomorrow ",
        "ネクスト" to " next ",
        "マンデー" to " Monday ",
        "チューズデー" to " Tuesday ",
        "ウェンズデー" to " Wednesday ",
        "サーズデー" to " Thursday ",
        "フライデー" to " Friday ",
        "サタデー" to " Saturday ",
        "サンデー" to " Sunday ",
        "コール" to " call ",
        "メール" to " email ",
    )
    replacements.forEach { (from, to) -> out = out.replace(from, to, ignoreCase = true) }
    out = Regex("ラッ\\s*(?=\\d)").replace(out, " at ")
    out = Regex("remind me\\s*2\\s*(?=[A-Za-z])", RegexOption.IGNORE_CASE).replace(out, "remind me to ")
    return Regex("\\s+").replace(out, " ").trim()
}

private fun postProcessEnglishLlamaResponse(raw: String, input: String): String {
    val parts = raw
        .substringBefore("<|im_end|>")
        .substringBefore("Input:")
        .substringBefore("Output:")
        .split(Regex("[|｜]"), limit = 2)
    val firstField = parts.firstOrNull().orEmpty()
        .replace(Regex("^(?:corrected command|command|task)\\s*[:=]\\s*", RegexOption.IGNORE_CASE), "")
        .trim(' ', '`', '"', '.', '。')
    val safeTask = firstField
        .takeIf { it.isNotBlank() && it.length <= 160 }
        ?: input
    val safeDeadline = parts.getOrNull(1)
        .orEmpty()
        .replace(Regex("^(?:date/time|deadline|when)\\s*[:=]\\s*", RegexOption.IGNORE_CASE), "")
        .trim(' ', '`', '"', '.', '。')
        .take(40)
    return "${safeTask.take(80)}|$safeDeadline"
}

private fun stripLeadingScheduleConnector(value: String): String {
    return value
        .replace(Regex("^から(?!(?:あげ|揚げ))"), "")
        .replace(Regex("^に(?!ん|ゅ|ュ)"), "")
        .replace(Regex("^で(?=.)"), "")
        .trim(' ', '　', '、', '。')
}

private fun shouldPreferInputTask(llmTask: String, fallbackTask: String, input: String): Boolean {
    if (fallbackTask.isBlank()) return false
    if (llmTask.isBlank()) return true
    if (Regex("^(タスク|todo|TODO|用事|予定)$").matches(llmTask)) return true
    if (llmTask.length <= 4 && fallbackTask.length > llmTask.length) return true
    if (Regex("^(?:から|に|で).+").matches(llmTask) && !Regex("^(?:から|に|で).+").matches(fallbackTask)) return true
    if (hasActionWord(input) && !hasActionWord(llmTask) && hasActionWord(fallbackTask)) return true
    if (looksLikeShoppingInput(input) && !containsShoppingItems(llmTask, input)) return true
    if (containsTimeWord(llmTask) && !containsTimeWord(fallbackTask)) return true
    return false
}

private fun inferTaskFromInput(input: String, deadlineHint: String): String {
    shoppingTask(input)?.let { return it }
    val withoutReason = Regex("^.*?(?:から|ので|ため)\\s*(?=.+(?:持|買|送|返信|確認|電話|直す|追加|作る|振込|振り込み|出し|飲む|歯医者))")
        .replace(input, "")
    var out = stripTaskTimeNoise(withoutReason, deadlineHint)
    out = Regex("^(?:えっと|えーと|あの|そうだ|とりあえず|あと)\\s*[、,]?\\s*").replace(out, "")
    out = Regex("(?:急ぎじゃないけど|急ぎではないけど|できれば|忘れないように|忘れないよう|忘れずに|いい感じに|あとで|後で)")
        .replace(out, " ")
    out = Regex("\\s+").replace(out, " ").trim(' ', '　', '、', '。')

    Regex("^(.+?)への?(返信|返事)$").find(out)?.let {
        return "${it.groupValues[1].trim()}に${it.groupValues[2]}"
    }
    if (Regex("請求書.*確認|確認.*請求書").containsMatchIn(out)) return "請求書を確認"
    if (Regex("部屋.*片付").containsMatchIn(out)) return "部屋を片付ける"
    if (Regex("傘.*持").containsMatchIn(out)) return "傘を持つ"
    if (Regex("薬.*飲").containsMatchIn(out)) return "薬を飲む"
    if (Regex("(ゴミ|ごみ).*出").containsMatchIn(out)) return "ゴミ出し"
    if (Regex("銀行.*振").containsMatchIn(out)) return "銀行振り込み"
    if (out.contains("歯医者")) return "歯医者"
    if (Regex("^(.+?)に\\s*電話").find(out) != null) {
        return Regex("^(.+?)に\\s*電話.*$").replace(out, "$1に電話")
    }
    Regex("^(.+?)\\s*(確認|送る|直す|追加|作る|提出)$").find(out)?.let {
        val target = it.groupValues[1].trim(' ', '　', 'を', 'の', '、')
        return when (it.groupValues[2]) {
            "確認" -> "${target}を確認"
            else -> "$target${it.groupValues[2]}"
        }
    }
    return normalizeLooseTask(out)
}

private fun shoppingTask(input: String): String? {
    if (!Regex("(買う|買って|購入)").containsMatchIn(input)) return null
    val body = input
        .substringBefore("買う")
        .substringBefore("買って")
        .substringBefore("購入")
        .replace(Regex("^(?:帰りに|帰り|仕事帰りに|学校帰りに|ついでに|あとで|後で)\\s*"), "")
        .replace(Regex("(?:を|買い物|買い出し)$"), "")
    val items = body.split(Regex("[,、，\\s　]+|あと|それと|と"))
        .map { it.trim(' ', '　', '、', '。') }
        .filter { it.isNotBlank() && !containsTimeWord(it) }
    return if (items.size >= 2) "${items.joinToString("と")}を買う" else null
}

private fun normalizeLooseTask(value: String): String {
    var out = value.trim(' ', '　', '、', '。')
    out = Regex("^(.+?)(持つ|もつ)(?:の)?$").replace(out, "$1を持つ")
    out = Regex("^(.+?)(飲む|のむ)(?:の)?$").replace(out, "$1を飲む")
    out = Regex("^(.+?)への?(返信|返事)$").replace(out, "$1に$2")
    return out.trim(' ', '　', '、', '。')
}

private fun stripTaskTimeNoise(value: String, deadlineHint: String): String {
    var out = value.trim(' ', '　', '、', '。')
    var removedTime = false
    if (deadlineHint.isNotBlank()) {
        out = Regex(Regex.escape(deadlineHint)).replace(out) {
            removedTime = true
            " "
        }
        out = Regex(Regex.escape(deadlineHint.replace("の", ""))).replace(out) {
            removedTime = true
            " "
        }
    }
    out = Regex(timeNoisePattern()).replace(out) {
        removedTime = true
        " "
    }
    out = Regex("(?:急ぎじゃないけど|急ぎではないけど|できれば|忘れないように|忘れないよう|忘れずに|いい感じに|あとで|後で)")
        .replace(out, " ")
    if (removedTime) {
        out = Regex("(?:までに|まで|には|から|に|で)$").replace(out, " ")
        out = Regex("^(?:までに|まで|には|から|に|で)\\s*").replace(out, " ")
    }
    out = Regex("\\s+").replace(out, " ")
    return normalizeLooseTask(out)
}

private fun extractDeadlineHint(input: String): String {
    val raw = TaskSchedule.normalizedText(input).take(160)
    val patterns = listOf(
        "20\\d{2}[/-]\\d{1,2}[/-]\\d{1,2}(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?",
        "\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?",
        "\\d{1,2}/\\d{1,2}(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?",
        "来週\\s*[月火水木金土日]曜(?:日)?(?:\\s*の?\\s*(?:午前|午後)?\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?|\\s*の?\\s*(?:朝|昼|夕方|夜|深夜))?",
        "(?:今週末|週末)(?:\\s*まで)?",
        "今日中|本日中",
        "(?:明後日|あさって|明日|今日|今夜|今週|来週)(?:\\s*の?\\s*(?:朝イチ|朝一|朝|昼休み|昼|夕方|夜|深夜))?(?:\\s*まで)?",
        "[月火水木金土日]曜(?:日)?(?:\\s*の?\\s*(?:午前|午後|朝イチ|朝一|朝|昼|夕方|夜|深夜))?(?:\\s*まで)?",
        "(?:午前|午後)\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?",
        "\\d{1,2}\\s*[:：]\\s*\\d{2}",
        "\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?",
        "朝イチ|朝一|昼休み|朝|昼|夕方|夜|深夜",
    )
    for (pattern in patterns) {
        Regex(pattern).find(raw)?.let {
            return Regex("\\s+").replace(it.value, "")
                .replace(Regex("曜(?:日)?の(?=\\d|午前|午後|朝|昼|夕方|夜|深夜)"), "曜")
                .replace("朝一", "朝イチ")
        }
    }
    return ""
}

private fun containsShoppingItems(task: String, input: String): Boolean {
    val itemPart = input.substringBefore("買う").substringBefore("買って").substringBefore("購入")
    val items = itemPart.split(Regex("[,、，\\s　]+|あと|それと|と"))
        .map { it.trim(' ', '　', '、', '。') }
        .filter { it.length in 1..12 && !containsTimeWord(it) }
    return items.isNotEmpty() && items.all { task.contains(it) }
}

private fun looksLikeShoppingInput(input: String): Boolean =
    Regex("(買う|買って|購入)").containsMatchIn(input) && Regex("[,、，]|あと|それと|と").containsMatchIn(input)

private fun hasActionWord(value: String): Boolean =
    Regex("(片付|返信|返事|振込|振り込み|確認|持つ|持ち|持|買う|購入|電話|送る|直す|追加|作る|飲む|出し|提出|予約)")
        .containsMatchIn(value)

private fun containsTimeWord(value: String): Boolean = Regex(timeNoisePattern()).containsMatchIn(value)

private fun timeNoisePattern(): String =
    "(?:20\\d{2}[/-])?\\d{1,2}[/-]\\d{1,2}(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?|" +
        "\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?|" +
        "来週\\s*[月火水木金土日]曜(?:日)?(?:\\s*の?\\s*(?:午前|午後)?\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?|\\s*の?\\s*(?:朝|昼|夕方|夜|深夜))?|" +
        "(?:今週末|週末)(?:\\s*まで)?|" +
        "今日中|本日中|" +
        "(?:明後日|あさって|明日|今日|今夜|今週|来週)(?:\\s*の?\\s*(?:朝イチ|朝一|朝|昼休み|昼|夕方|夜|深夜))?(?:\\s*まで)?|" +
        "[月火水木金土日]曜(?:日)?(?:\\s*の?\\s*(?:午前|午後|朝イチ|朝一|朝|昼|夕方|夜|深夜))?(?:\\s*まで)?|" +
        "(?:午前|午後)\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?|" +
        "\\d{1,2}\\s*[:：]\\s*\\d{2}|" +
        "\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?|" +
        "朝イチ|朝一|昼休み|朝|昼|夕方|夜|深夜"
