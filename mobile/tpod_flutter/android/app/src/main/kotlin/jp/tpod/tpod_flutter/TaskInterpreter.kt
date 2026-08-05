package jp.tpod.tpod_flutter

import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Locale

data class TaskPayload(
    val intent: String,
    val tasks: List<TaskEntry> = emptyList(),
    val searchQuery: String? = null,
    val reply: String = "",
    val summary: String = "",
    val memoText: String = "",
    val model: String = "rules",
) {
    fun toMap(): Map<String, Any?> = mapOf(
        "intent" to intent,
        "tasks" to tasks.map { it.toMap() },
        "search_query" to searchQuery,
        "reply" to reply,
        "summary" to summary,
        "memo_text" to memoText,
        "llm_model" to model,
    )
}

data class TaskEntry(
    val task: String,
    val deadline: String = "",
    val scheduledAtMillis: Long? = null,
    val scheduledHasTime: Boolean = false,
) {
    fun toMap() = mapOf(
        "task" to task,
        "deadline" to deadline,
        "scheduledAt" to scheduledAtMillis,
        "scheduledHasTime" to scheduledHasTime,
    )
}

interface TaskLlmParser {
    fun parse(text: String): TaskPayload?

    fun parse(text: String, language: String): TaskPayload? = parse(text)
}

fun stripTaskSchedulePhrases(value: String): String {
    val original = cleanField(value, 160)
    var out = TaskSchedule.normalizedText(original)
    var removed = false
    val patterns = listOf(
        "(?:20\\d{2}[/-])?\\d{1,2}[/-]\\d{1,2}(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?",
        "\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日(?:\\s+\\d{1,2}\\s*[:：]\\s*\\d{2})?",
        "(?:午前|午後)\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?(?:\\s*(?:くらい|ぐらい|ごろ|頃))?",
        "\\d{1,2}\\s*[:：]\\s*\\d{2}",
        "(?<!\\d)\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?(?:\\s*(?:くらい|ぐらい|ごろ|頃))?",
        "今日中|本日中|明後日|あさって|明日|今日|今夜|今週|来週",
        "(?:月|火|水|木|金|土|日)曜(?:日)?",
    )
    for (pattern in patterns) {
        val next = Regex(
            "($pattern)(?:\\s*(?:時点で|時点から|時点まで|から(?:の|に|は)?|まで(?:には|に|の|は)?|以降(?:に)?|以後(?:に)?|前に|後に|には|では|へは|に|へ|で|を|が|は|と))?",
        ).replace(out) {
            removed = true
            " "
        }
        out = next
    }
    if (!removed) return original
    out = stripScheduleBoundaryConnectors(out)
    out = Regex("\\s+").replace(out, " ").trim(' ', '　', '。')
    return out.ifBlank { original }
}

private fun stripScheduleBoundaryConnectors(value: String): String {
    var out = value.trim(' ', '　', '。')
    val trailing = Regex(
        "\\s*(?:時点で|時点から|時点まで|から(?:の|に|は)?|まで(?:には|に|の|は)?|以降(?:に)?|以後(?:に)?|前に|後に|くらい|ぐらい|ごろ|頃|の|に|へ|で|を|が|は|と)$",
    )
    val leading = Regex(
        "^\\s*(?:時点から|時点まで|時点で|までには|以降に|以後に|からの|からに|からは|までに|までの|までは|以降|以後|前に|後に|から|まで|には|では|へは|の|に|へ|で|を|が|は|と)\\s*",
    )
    while (true) {
        val next = leading.replace(trailing.replace(out, ""), "").trim(' ', '　', '。')
        if (next == out) return out
        out = next
    }
}

class LocalTaskInterpreter(private val llm: TaskLlmParser) {
    fun status(): String = when (llm) {
        is LocalLlmStatus -> llm.status()
        else -> "rules+local LLM slot"
    }

    fun parse(
        text: String,
        allowLlm: Boolean = true,
        refineFastPath: Boolean = false,
        language: String = "ja",
    ): TaskPayload {
        if (language == "en") return parseEnglish(text, allowLlm)
        // Voice capture should feel immediate; clear task-like input must not wait for the local LLM.
        fastPath(text)?.let { fastPayload ->
            val shouldTryLlm = allowLlm &&
                (
                    refineFastPath && shouldRefineFastPath(text, fastPayload) ||
                        shouldConsultLlmForExceptionalInput(text, fastPayload)
                    )
            if (shouldTryLlm) {
                val refined = parseWithLlm(text, "ja")?.let { normalize(text, it) }
                if (refined != null && shouldPreferRefinement(text, fastPayload, refined)) {
                    return refined
                }
            }
            return fastPayload
        }
        if (allowLlm) {
            parseWithLlm(text, "ja")?.let { return normalize(text, it) }
        }
        val raw = cleanField(text, 240)
        if (raw.isNotBlank()) {
            return TaskPayload(intent = "task_add", tasks = listOf(buildTask(raw)), summary = "タスク追加")
        }
        return normalize(text, TaskPayload(intent = if (scoreTask(text) >= scoreSearch(text)) "task_add" else "search_chat"))
    }

    private fun parseWithLlm(text: String, language: String): TaskPayload? {
        val llmPayload = llm.parse(text, language)
        if (llmPayload != null &&
            (llmPayload.tasks.isNotEmpty() || !llmPayload.searchQuery.isNullOrBlank() || llmPayload.memoText.isNotBlank())
        ) {
            return llmPayload
        }
        return null
    }

    private fun parseEnglish(text: String, allowLlm: Boolean): TaskPayload {
        val rulePayload = EnglishTaskInterpreter.parse(text)
        if (!allowLlm || !shouldRefineEnglish(text, rulePayload)) return rulePayload

        val llmTask = parseWithLlm(text, "en")?.tasks?.firstOrNull() ?: return rulePayload
        val summary = llmTask.task.trim()
        val llmDeadline = llmTask.deadline.trim()
        if (!isSafeEnglishSummary(text, summary, llmDeadline)) return rulePayload

        val summarizedCommand = listOf(summary, llmDeadline)
            .filter { it.isNotBlank() }
            .joinToString(" ")
        val refined = EnglishTaskInterpreter.parse(summarizedCommand)
        if (rulePayload.intent in setOf("memo", "search_chat") && refined.intent != rulePayload.intent) {
            return rulePayload
        }
        if (refined.intent != "task_add") return refined.copy(model = "llama.cpp-local")

        val refinedTask = refined.tasks.firstOrNull() ?: return rulePayload
        val ruleTask = rulePayload.tasks.firstOrNull()
        val mergedTask = if (ruleTask?.scheduledAtMillis != null) {
            refinedTask.copy(
                deadline = ruleTask.deadline,
                scheduledAtMillis = ruleTask.scheduledAtMillis,
                scheduledHasTime = ruleTask.scheduledHasTime,
            )
        } else {
            refinedTask
        }
        return refined.copy(tasks = listOf(mergedTask), model = "llama.cpp-local")
    }

    private fun shouldRefineEnglish(text: String, payload: TaskPayload): Boolean {
        val raw = cleanField(text, 160)
        if (raw.isBlank() || raw.length > 96) return false
        if (payload.intent != "task_add") return false
        if (Regex("[ぁ-んァ-ヶ一-龯]").containsMatchIn(raw)) return true
        if (Regex("\\b(?:um+|uh+|erm+|like|you know|I mean|sort of|kind of)\\b", RegexOption.IGNORE_CASE).containsMatchIn(raw)) {
            return true
        }
        if (Regex("\\b(\\w+)\\s+\\1\\b", RegexOption.IGNORE_CASE).containsMatchIn(raw)) return true
        return raw.length >= 16
    }

    private fun isSafeEnglishSummary(original: String, summary: String, deadline: String): Boolean {
        if (summary.isBlank() || summary.length > 80 || deadline.length > 40) return false
        val combined = "$summary $deadline".trim()
        if (Regex("(?:input|output|instruction|example)\\s*:", RegexOption.IGNORE_CASE).containsMatchIn(combined)) {
            return false
        }
        if (combined.length > original.length * 2 + 24) return false

        val originalWords = englishContentWords(original)
        val summarizedWords = englishContentWords(combined)
        if (originalWords.isEmpty()) {
            return Regex("[ぁ-んァ-ヶ一-龯]").containsMatchIn(original) && summarizedWords.size >= 2
        }
        val shared = originalWords.intersect(summarizedWords).size
        val requiredShared = if (originalWords.size <= 2) 1 else 2
        if (shared < requiredShared) return false

        val originalNumbers = Regex("\\d+").findAll(original).map { it.value }.toSet()
        val summarizedNumbers = Regex("\\d+").findAll(combined).map { it.value }.toSet()
        if (!summarizedNumbers.containsAll(originalNumbers)) return false

        val actionWords = setOf(
            "add", "book", "buy", "call", "cancel", "check", "clean", "collect", "confirm",
            "email", "finish", "fix", "get", "make", "order", "pay", "pick", "prepare",
            "read", "reply", "review", "schedule", "send", "submit", "update", "write",
        )
        val originalActions = originalWords.intersect(actionWords)
        if (originalActions.isNotEmpty() && summarizedWords.intersect(originalActions).isEmpty()) return false

        val protectedNames = Regex("\\b[A-Z][A-Za-z0-9'-]+\\b")
            .findAll(original)
            .map { it.value.lowercase(Locale.US) }
            .filterNot { it in setOf("remind", "please", "could", "would", "can", "i", "um", "uh") }
            .toSet()
        val lowerCombined = combined.lowercase(Locale.US)
        return protectedNames.all { lowerCombined.contains(it) }
    }

    private fun englishContentWords(value: String): Set<String> {
        val ignored = setOf(
            "a", "an", "the", "to", "for", "me", "my", "please", "could", "would", "can",
            "you", "i", "um", "uh", "like", "and", "at", "on", "by", "in", "of", "it",
        )
        return Regex("[A-Za-z0-9]+")
            .findAll(value.lowercase(Locale.US))
            .map { it.value }
            .filter { it !in ignored }
            .toSet()
    }

    private fun shouldRefineFastPath(text: String, payload: TaskPayload): Boolean {
        val raw = cleanField(text, 160)
        if (raw.isBlank() || raw.length > 72 || payload.intent == "memo") return false
        if (payload.intent == "search_chat") return true
        val task = payload.tasks.firstOrNull()?.task.orEmpty()
        if (task.isBlank()) return true
        if (hasDatetime(raw) && hasDatetime(task)) return true
        if (hasDatetime(raw) && Regex("(から|まで|には|ごろ|頃|くらい|ぐらい)").containsMatchIn(raw)) return true
        if (Regex("(えっと|えーと|あの|なんか|みたい|っていう|という|お願い|ください|下さい)").containsMatchIn(raw)) return true
        return raw.length >= 24 && Regex("(して|する|買う|行く|送る|連絡|返信|確認|予約|提出|準備|支払)").containsMatchIn(raw)
    }

    private fun shouldConsultLlmForExceptionalInput(text: String, payload: TaskPayload): Boolean {
        val raw = cleanField(text, 160)
        if (raw.isBlank() || raw.length > 96 || payload.intent == "memo") return false
        if (payload.intent == "search_chat") return true
        if (payload.intent != "task_add") return false
        val task = payload.tasks.firstOrNull()?.task.orEmpty()
        if (task.isBlank()) return true
        if (Regex("(例の|あれ|それ|やつ|いい感じ|適当|なんとか|忘れそう|忘れない|気がする|たぶん|できれば|急ぎじゃない|じゃないけど|ついで|ついでに|方がいい|しておいた方がいい)").containsMatchIn(raw)) {
            return true
        }
        if (Regex("(てっ\\s*出|てつ\\s*出|ていしゅつ|宿代|課代|ごみだし|ゴミだし)", RegexOption.IGNORE_CASE).containsMatchIn(raw)) {
            return true
        }
        if (task.length >= 24 && Regex("(あとで|できれば|お願い|ください|下さい|しておく|しておきたい|忘れない)").containsMatchIn(raw)) {
            return true
        }
        return false
    }

    private fun shouldPreferRefinement(text: String, current: TaskPayload, refined: TaskPayload): Boolean {
        val raw = cleanField(text, 160)
        if (refined.intent == "memo" || refined.intent == "search_chat") {
            return !looksLikeShortTask(raw) && refined.intent != current.intent
        }
        if (refined.intent != "task_add" || refined.tasks.isEmpty()) return false
        if (current.intent != "task_add" || current.tasks.isEmpty()) return true

        val currentTask = current.tasks.first().task
        val refinedTask = refined.tasks.first().task
        if (refinedTask.isBlank() || refinedTask.length > 48) return false
        if (hasDatetime(raw) && hasDatetime(currentTask) && !hasDatetime(refinedTask)) return true
        if (refined.tasks.first().deadline.isNotBlank() && current.tasks.first().deadline.isBlank()) return true
        if (refinedTask.length < currentTask.length && currentTask.length - refinedTask.length >= 4) return true
        return false
    }

    private fun fastPath(text: String): TaskPayload? {
        val raw = cleanField(text, 240)
        if (raw.isBlank()) return null
        Regex("^(メモ|めも)\\s*[:：]?\\s*(.*)$").find(raw)?.let {
            val memo = it.groupValues.getOrElse(2) { "" }.ifBlank { raw }
            return TaskPayload(intent = "memo", memoText = memo, summary = "メモ")
        }
        val explicitSearch = isSearch(raw)
        if (isTask(raw) && !explicitSearch) {
            return TaskPayload(intent = "task_add", tasks = listOf(buildTask(raw)), summary = "タスク追加")
        }
        if (looksLikeShortTask(raw) && !explicitSearch) {
            return TaskPayload(intent = "task_add", tasks = listOf(buildTask(raw)), summary = "タスク追加")
        }
        if (explicitSearch && !isExplicitTaskCommand(raw)) {
            return TaskPayload(intent = "search_chat", searchQuery = sanitizeSearch(raw), summary = "検索")
        }
        return null
    }

    private fun normalize(userText: String, payload: TaskPayload): TaskPayload {
        if (payload.intent == "memo") {
            return payload.copy(tasks = emptyList(), searchQuery = null, memoText = payload.memoText.ifBlank { userText })
        }
        val explicitSearch = isSearch(userText)
        val explicitTask = isTask(userText) || hasDatetime(userText) || looksLikeShortTask(userText)
        val tasks = payload.tasks.mapNotNull {
            val task = sanitizeTask(it.task)
            val schedule = TaskSchedule.parse("$userText ${it.deadline}")
            if (task.isBlank()) {
                null
            } else {
                it.copy(
                    task = task,
                    deadline = it.deadline.ifBlank { extractDeadline(userText) },
                    scheduledAtMillis = it.scheduledAtMillis ?: schedule?.atMillis,
                    scheduledHasTime = it.scheduledHasTime || schedule?.hasTime == true,
                )
            }
        }
        if (explicitTask && !explicitSearch) {
            return TaskPayload("task_add", tasks.ifEmpty { listOf(buildTask(userText)) }, summary = "タスク追加", model = payload.model)
        }
        if (explicitSearch && tasks.isEmpty()) {
            return TaskPayload("search_chat", searchQuery = sanitizeSearch(payload.searchQuery ?: userText), reply = "", summary = "検索", model = payload.model)
        }
        if (tasks.isNotEmpty()) return payload.copy(intent = "task_add", tasks = tasks, searchQuery = null, reply = "")
        return payload.copy(intent = "search_chat", searchQuery = null, reply = payload.reply.ifBlank { "はい。" })
    }

    private fun buildTask(text: String): TaskEntry {
        val cleaned = sanitizeTask(text)
        val schedule = TaskSchedule.parse(text)
        return TaskEntry(
            task = cleaned.ifBlank { cleanField(text, 120) },
            deadline = extractDeadline(text),
            scheduledAtMillis = schedule?.atMillis,
            scheduledHasTime = schedule?.hasTime == true,
        )
    }

    private fun isTask(text: String): Boolean {
        return Regex("(タスク|todo|リマインド|追加|登録|忘れない|提出|連絡|購入|買|支払|払|作る|準備|確認|送る|洗濯|干す|掃除|メール|電話|予約|予定|行く|見る|読む|やる|しなきゃ|しないと|課題|宿題|レポート|提出物|買い物|用事|会議|打合せ|ミーティング|返信|返事|薬|ゴミ|歯医者|病院)", RegexOption.IGNORE_CASE).containsMatchIn(cleanField(text, 240))
    }

    private fun isExplicitTaskCommand(text: String): Boolean {
        return Regex("(タスク|todo|リマインド|追加|登録|忘れない|予定|締切|期限)", RegexOption.IGNORE_CASE)
            .containsMatchIn(cleanField(text, 240))
    }

    private fun isSearch(text: String): Boolean {
        return Regex("(検索|調べ|教えて|知りたい|天気|ニュース|株価|価格|意味|使い方|おすすめ|[？?]|search|look up|what is|how to)", RegexOption.IGNORE_CASE).containsMatchIn(cleanField(text, 240))
    }

    private fun hasDatetime(text: String): Boolean {
        return Regex("(\\d{1,2}[:：]\\d{2}|\\d{1,2}時|今日|明日|明後日|あさって|今夜|今週|来週|月曜|火曜|水曜|木曜|金曜|土曜|日曜)").containsMatchIn(cleanField(text, 240))
    }

    private fun looksLikeShortTask(text: String): Boolean {
        val raw = cleanField(text, 80)
        if (raw.isBlank() || isSearch(raw)) return false
        if (Regex("[？?]|^(なぜ|どう|何|誰|いつ|どこ|教えて|検索|調べ)", RegexOption.IGNORE_CASE).containsMatchIn(raw)) return false
        val tokens = raw.split(Regex("[\\s　]+")).filter { it.isNotBlank() }
        if (tokens.size in 1..5 && raw.length <= 36) return true
        return Regex("(課題|宿題|レポート|提出物|買い物|用事)$").containsMatchIn(raw)
    }

    private fun scoreTask(text: String) = if (isTask(text)) 3 else 0
    private fun scoreSearch(text: String) = if (isSearch(text)) 3 else 0

    private fun sanitizeTask(text: String): String {
        var out = cleanField(text, 120)
        out = Regex("^(タスク|todo)\\s*[:：]?\\s*", RegexOption.IGNORE_CASE).replace(out, "")
        out = Regex("^(タスク(に)?(追加|登録|作成)(して)?\\s*)").replace(out, "")
        out = Regex("(を)?タスク(に)?(追加|登録|作成)(して(ください|下さい)?|してください|下さい|お願いします)?$").replace(out, "")
        out = Regex("(を)?(追加|登録|作成)(して(ください|下さい)?|して|お願いします)?$").replace(out, "")
        out = Regex("(してください|して下さい|お願いします)$").replace(out, "")

        val deadline = extractDeadline(out)
        if (deadline.isNotBlank()) {
            out = Regex(Regex.escape(deadline)).replace(out, " ")
            out = Regex(Regex.escape(deadline.replace(" ", ""))).replace(out, " ")
        }
        out = stripTaskSchedulePhrases(out)
        out = Regex("(今日中|本日中|明日|明後日|あさって|今日|今夜|今週|来週|朝|昼|夕方|夜|深夜)").replace(out, " ")
        out = Regex("(?:月|火|水|木|金|土|日)曜(?:日)?(?:まで)?").replace(out, " ")
        out = Regex("\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日").replace(out, " ")
        out = Regex("\\d{1,2}/\\d{1,2}").replace(out, " ")
        out = Regex("\\d{1,2}\\s*[:：]\\s*\\d{2}").replace(out, " ")
        out = Regex("\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?(?:\\s*(?:くらい|ぐらい|ごろ|頃))?").replace(out, " ")
        out = stripLooseConnectors(out, removedDeadline = deadline.isNotBlank())
        out = normalizeCommonTask(out)
        return Regex("\\s+").replace(out, " ").trim(' ', '　', '。')
    }

    private fun stripLooseConnectors(value: String, removedDeadline: Boolean): String {
        var out = value.trim(' ', '　', '。')
        val trailing = Regex(
            "\\s*(?:時点で|時点から|時点まで|から(?:の|に|は)?|まで(?:には|に|の|は)?|以降(?:に)?|以後(?:に)?|前に|後に|くらい|ぐらい|ごろ|頃|の|に|へ|で|を|が|は|と)$",
        )
        while (true) {
            val next = stripLeadingLooseConnector(trailing.replace(out, "").trim(' ', '　', '。'), removedDeadline)
            if (next == out) return out
            out = next
        }
    }

    private fun stripLeadingLooseConnector(value: String, removedDeadline: Boolean): String {
        if (value.isBlank()) return value
        val strongConnectors = listOf(
            "時点から",
            "時点まで",
            "時点で",
            "までには",
            "以降に",
            "以後に",
            "からの",
            "からに",
            "からは",
            "までに",
            "までの",
            "までは",
            "以降",
            "以後",
            "前に",
            "後に",
            "まで",
        )
        for (connector in strongConnectors) {
            if (value.startsWith(connector)) {
                val rest = value.removePrefix(connector).trimStart(' ', '　')
                if (rest.isNotBlank()) return rest
            }
        }

        val guardedConnectors = if (removedDeadline) {
            listOf("から", "には", "では", "へは", "の", "に", "へ", "で", "を", "が", "は", "と")
        } else {
            listOf("には", "では", "へは", "に", "へ", "で", "を", "が", "は", "と")
        }
        for (connector in guardedConnectors) {
            if (!value.startsWith(connector)) continue
            val rest = value.removePrefix(connector).trimStart(' ', '　')
            if (rest.isNotBlank() && looksLikeConnectorRemainder(rest)) {
                return rest
            }
        }
        return value
    }

    private fun looksLikeConnectorRemainder(value: String): Boolean {
        val first = value.firstOrNull() ?: return false
        if (first in '一'..'龥' || first in 'ァ'..'ヶ' || first in 'A'..'Z' || first in 'a'..'z' || first in '0'..'9') {
            return true
        }
        return Regex("^(?:やる|する|いく|行く|みる|見る|よむ|読む|かう|買う|おくる|送る|はじめる|始める|出す|だす|提出|確認|連絡|返信|返事)")
            .containsMatchIn(value)
    }

    private fun normalizeCommonTask(value: String): String {
        var out = Regex("\\s+").replace(value.trim(' ', '　', '。'), " ")
        Regex("^(.+?)\\s*(課題|宿題|レポート)$").find(out)?.let {
            return "${it.groupValues[1].trimEnd().removeSuffix("の")}の${it.groupValues[2]}"
        }
        Regex("^(.+?)(課題|宿題|レポート)(だす|出す|提出)$").find(out)?.let {
            return "${it.groupValues[1].trimEnd().removeSuffix("の")}の${it.groupValues[2]}を出す"
        }
        Regex("^(.+?)(返信|返事)$").find(out)?.let {
            val target = it.groupValues[1].trimEnd()
            val action = it.groupValues[2]
            return when {
                target.endsWith("への") -> "${target.removeSuffix("への")}に$action"
                target.endsWith("に") || target.endsWith("へ") -> "$target$action"
                else -> "${target}に$action"
            }
        }
        if (out == "薬") return "薬を飲む"
        if (out == "ゴミ") return "ゴミを出す"
        Regex("^(買う|購入)\\s+(.+)$").find(out)?.let {
            return joinItems(it.groupValues[2]) + "を買う"
        }
        if (looksLikeShoppingList(out)) return joinItems(out) + "を買う"
        return out
    }

    private fun looksLikeShoppingList(value: String): Boolean {
        if (!Regex("[,、，]").containsMatchIn(value)) return false
        val items = splitItems(value)
        return items.size in 2..6 && items.all { it.length in 1..12 }
    }

    private fun joinItems(value: String): String = splitItems(value).joinToString("と").ifBlank { value.trim() }

    private fun splitItems(value: String): List<String> {
        return value.split(Regex("[,、，\\s　]+")).map { it.trim() }.filter { it.isNotBlank() }
    }

    private fun extractDeadline(text: String): String {
        val raw = TaskSchedule.normalizedText(text).take(160)
        val patterns = listOf(
            "20\\d{2}[/-]\\d{1,2}[/-]\\d{1,2}\\s+\\d{1,2}\\s*[:：]\\s*\\d{2}",
            "\\d{1,2}/\\d{1,2}\\s+\\d{1,2}\\s*[:：]\\s*\\d{2}",
            "\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日\\s+\\d{1,2}\\s*[:：]\\s*\\d{2}",
            "(?:午前|午後)\\s*\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?",
            "\\d{1,2}\\s*[:：]\\s*\\d{2}",
            "\\d{1,2}\\s*時(?:\\s*\\d{1,2}\\s*分|半)?(?:\\s*(?:くらい|ぐらい|ごろ|頃))?",
            "今日中|本日中",
            "(?:明後日|あさって|明日|今日|今夜|今週|来週)(?:\\s*(?:朝|昼|夕方|夜|深夜|まで))?",
            "朝|昼|夕方|夜|深夜",
            "(?:月|火|水|木|金|土|日)曜(?:日)?(?:まで)?",
            "\\d{1,2}\\s*月\\s*\\d{1,2}\\s*日",
            "\\d{1,2}/\\d{1,2}",
        )
        for (pattern in patterns) {
            Regex(pattern).find(raw)?.let {
                val collapsed = Regex("\\s+").replace(it.value.trim(), " ")
                return if (Regex("\\d{1,2}(?:/|月)\\d{1,2}(?:日)? \\d{1,2}:\\d{2}").matches(collapsed)) {
                    collapsed
                } else {
                    collapsed.replace(" ", "")
                }
            }
        }
        return ""
    }

    private fun sanitizeSearch(text: String): String {
        var out = cleanField(text, 120)
        out = Regex("^(検索|調べて|検索して|教えて|知りたい)\\s*[:：]?\\s*").replace(out, "")
        out = Regex("(について)?(検索|調べて|検索して|教えて)(ください|下さい)?$").replace(out, "")
        return out.trim(' ', '　', '。', '？', '?').ifBlank { cleanField(text, 120) }
    }
}

object EnglishTaskInterpreter {
    fun parse(text: String, nowMillis: Long = System.currentTimeMillis()): TaskPayload {
        val raw = normalizeSpeechInput(cleanField(text, 240))
        if (raw.isBlank()) return TaskPayload(intent = "task_add")

        Regex("^memo\\s*[:,-]?\\s*(.*)$", RegexOption.IGNORE_CASE).find(raw)?.let { match ->
            val memo = match.groupValues[1].ifBlank { raw }
            return TaskPayload(intent = "memo", memoText = memo, summary = "Memo")
        }

        if (looksLikeSearch(raw)) {
            return TaskPayload(
                intent = "search_chat",
                searchQuery = sanitizeSearch(raw),
                summary = "Search",
            )
        }

        val schedule = EnglishTaskSchedule.parse(raw, nowMillis)
        val task = sanitizeTask(raw).ifBlank { raw }
        val deadline = schedule?.let {
            SimpleDateFormat(if (it.hasTime) "MM/dd HH:mm" else "MM/dd", Locale.US)
                .format(java.util.Date(it.atMillis))
        }.orEmpty()
        return TaskPayload(
            intent = "task_add",
            tasks = listOf(
                TaskEntry(
                    task = task,
                    deadline = deadline,
                    scheduledAtMillis = schedule?.atMillis,
                    scheduledHasTime = schedule?.hasTime == true,
                ),
            ),
            summary = "Task added",
        )
    }

    private fun looksLikeSearch(value: String): Boolean {
        val raw = value.trim()
        return raw.endsWith("?") || Regex(
            "^(?:search(?: for)?|look up|find out|what(?:'s| is)|how(?: do| to)|why|where|when|who)\\b",
            RegexOption.IGNORE_CASE,
        ).containsMatchIn(raw)
    }

    private fun normalizeSpeechInput(value: String): String {
        var out = value.trim()
        out = Regex(
            "^(?:(?:um+|uh+|erm+|hmm+|okay|ok|hey)\\b[,.!?-]*\\s*)+",
            RegexOption.IGNORE_CASE,
        ).replace(out, "")
        out = Regex("\\b([A-Za-z]+)(?:\\s+\\1)+\\b", RegexOption.IGNORE_CASE).replace(out, "$1")
        val spokenHours = mapOf(
            "one" to "1", "two" to "2", "three" to "3", "four" to "4",
            "five" to "5", "six" to "6", "seven" to "7", "eight" to "8",
            "nine" to "9", "ten" to "10", "eleven" to "11", "twelve" to "12",
        )
        out = Regex(
            "\\b(at|by)\\s+(one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve)\\b",
            RegexOption.IGNORE_CASE,
        ).replace(out) { match ->
            "${match.groupValues[1]} ${spokenHours.getValue(match.groupValues[2].lowercase(Locale.US))}"
        }
        return Regex("\\s+").replace(out, " ").trim()
    }

    private fun sanitizeSearch(value: String): String = value
        .replace(Regex("^(?:search(?: for)?|look up|find out)\\s*[:,-]?\\s*", RegexOption.IGNORE_CASE), "")
        .trim(' ', '.', '?', '!')
        .ifBlank { value }

    private fun sanitizeTask(value: String): String {
        var out = value
            .replace(
                Regex(
                    "^(?:(?:please\\s+)?(?:(?:can|could|would)\\s+you\\s+)?remind me to|" +
                        "(?:please\\s+)?(?:add|create|make)\\s+(?:a\\s+)?task(?:\\s+to)?|" +
                        "(?:please\\s+)?set\\s+(?:a\\s+)?reminder(?:\\s+to)?|" +
                        "(?:please\\s+)?(?:i\\s+)?(?:need|have|want)\\s+to|" +
                        "i\\s+should|don't\\s+let\\s+me\\s+forget\\s+to|remember to|todo|please)\\s*[:,-]?\\s*",
                    RegexOption.IGNORE_CASE,
                ),
                "",
            )
        val schedulePatterns = listOf(
            "\\bday after tomorrow\\b",
            "\\b(?:today|tomorrow|tonight)\\b",
            "\\bnext\\s+(?:week|monday|tuesday|wednesday|thursday|friday|saturday|sunday)\\b",
            "\\b(?:on|by)\\s+(?:monday|tuesday|wednesday|thursday|friday|saturday|sunday)\\b",
            "\\b(?:monday|tuesday|wednesday|thursday|friday|saturday|sunday)\\b",
            "\\b(?:on|by)\\s+\\d{1,2}[/-]\\d{1,2}(?:[/-]20\\d{2})?\\b",
            "\\b(?:at|by)\\s+\\d{1,2}(?::\\d{2})?\\s*(?:a\\.?m\\.?|p\\.?m\\.?)\\b",
            "\\b(?:at|by)\\s+\\d{1,2}:\\d{2}\\b",
            "\\b(?:at|by)\\s+\\d{1,2}\\b",
        )
        for (pattern in schedulePatterns) {
            out = Regex(pattern, RegexOption.IGNORE_CASE).replace(out, " ")
        }
        out = Regex("\\b(?:please|thanks|thank you)\\b[.!]*$", RegexOption.IGNORE_CASE).replace(out, "")
        out = Regex("\\s+").replace(out, " ").trim(' ', ',', '.', '-', ':')
        return cleanField(out, 120)
    }
}

data class EnglishTaskSchedule(val atMillis: Long, val hasTime: Boolean) {
    companion object {
        fun parse(text: String, nowMillis: Long = System.currentTimeMillis()): EnglishTaskSchedule? {
            val raw = cleanField(text, 240).lowercase(Locale.US)
            val now = Calendar.getInstance().apply { timeInMillis = nowMillis }
            val target = now.clone() as Calendar
            target.set(Calendar.SECOND, 0)
            target.set(Calendar.MILLISECOND, 0)
            var hasDate = false
            var weekdaySpecified = false

            when {
                raw.contains("day after tomorrow") -> {
                    target.add(Calendar.DATE, 2)
                    hasDate = true
                }
                Regex("\\btomorrow\\b").containsMatchIn(raw) -> {
                    target.add(Calendar.DATE, 1)
                    hasDate = true
                }
                Regex("\\b(today|tonight)\\b").containsMatchIn(raw) -> hasDate = true
                raw.contains("next week") -> {
                    target.set(Calendar.DAY_OF_WEEK, Calendar.MONDAY)
                    target.add(Calendar.DATE, 7)
                    hasDate = true
                }
            }

            val weekdayMatch = Regex(
                "\\b(next\\s+)?(monday|tuesday|wednesday|thursday|friday|saturday|sunday)\\b",
            ).find(raw)
            if (weekdayMatch != null) {
                val weekday = mapOf(
                    "sunday" to Calendar.SUNDAY,
                    "monday" to Calendar.MONDAY,
                    "tuesday" to Calendar.TUESDAY,
                    "wednesday" to Calendar.WEDNESDAY,
                    "thursday" to Calendar.THURSDAY,
                    "friday" to Calendar.FRIDAY,
                    "saturday" to Calendar.SATURDAY,
                ).getValue(weekdayMatch.groupValues[2])
                var offset = (weekday - target.get(Calendar.DAY_OF_WEEK) + 7) % 7
                if (weekdayMatch.groupValues[1].isNotBlank() || offset == 0) offset += 7
                target.add(Calendar.DATE, offset)
                hasDate = true
                weekdaySpecified = true
            }

            if (!hasDate) {
                Regex("\\b(\\d{1,2})[/-](\\d{1,2})(?:[/-](20\\d{2}))?\\b").find(raw)?.let { match ->
                    val year = match.groupValues[3].toIntOrNull() ?: now.get(Calendar.YEAR)
                    val month = match.groupValues[1].toInt()
                    val day = match.groupValues[2].toInt()
                    if (setDate(target, year, month, day)) hasDate = true
                }
            }

            val time = findTime(raw)
            if (!hasDate && time == null) return null
            if (time != null) {
                target.set(Calendar.HOUR_OF_DAY, time.first)
                target.set(Calendar.MINUTE, time.second)
            } else {
                target.set(Calendar.HOUR_OF_DAY, 0)
                target.set(Calendar.MINUTE, 0)
            }
            if (!hasDate && time != null && target.timeInMillis <= nowMillis) target.add(Calendar.DATE, 1)
            if (weekdaySpecified && target.timeInMillis <= nowMillis) target.add(Calendar.DATE, 7)
            return EnglishTaskSchedule(target.timeInMillis, time != null)
        }

        private fun findTime(raw: String): Pair<Int, Int>? {
            Regex("\\b(?:at|by)\\s+(\\d{1,2})(?::(\\d{2}))?\\s*(a\\.?m\\.?|p\\.?m\\.?)\\b").find(raw)?.let { match ->
                var hour = match.groupValues[1].toInt()
                val minute = match.groupValues[2].ifBlank { "0" }.toInt()
                val meridiem = match.groupValues[3].replace(".", "")
                if (meridiem == "pm" && hour < 12) hour += 12
                if (meridiem == "am" && hour == 12) hour = 0
                if (hour in 0..23 && minute in 0..59) return hour to minute
            }
            Regex("\\b(?:at|by)\\s+([01]?\\d|2[0-3]):([0-5]\\d)\\b").find(raw)?.let { match ->
                return match.groupValues[1].toInt() to match.groupValues[2].toInt()
            }
            Regex("\\b(?:at|by)\\s+(\\d{1,2})\\b").find(raw)?.let { match ->
                var hour = match.groupValues[1].toInt()
                if (hour in 1..7) hour += 12
                if (hour in 0..23) return hour to 0
            }
            return null
        }

        private fun setDate(target: Calendar, year: Int, month: Int, day: Int): Boolean = try {
            target.isLenient = false
            target.set(year, month - 1, day)
            target.timeInMillis
            target.isLenient = true
            true
        } catch (_: IllegalArgumentException) {
            target.isLenient = true
            false
        }
    }
}

object VoiceCommandNormalizer {
    private val disfluency = Regex("(^|[\\s,、。])(?:えーと|えっと|ええと|えー|あー|あのー?|そのー?|なんか|まあ|うーん|んー)(?=[\\s,、。]|$)")
    private val leadingPreface = Regex("^(?:はい|じゃあ|そうだ|とりあえず|それと|あと(?!で)|えーと|えっと|あのー?|なんか|まあ)[\\s,、。]*")
    private val trailingHedge = Regex("(?:けど|かな|かも|たぶん|と思う|みたいな|みたいです)[\\s,、。]*$")

    fun normalize(text: String): String {
        var out = cleanField(text, 240)
        if (out.isBlank()) return ""

        out = normalizeSymbols(out)
        out = removeDisfluencies(out)
        out = normalizeSttMisrecognitions(out)
        out = normalizeTaskWords(out)
        out = normalizeDateTimeParticles(out)
        out = trailingHedge.replace(out, "")
        out = normalizePoliteVerbEndings(out)
        out = Regex("[、。！!？?]+").replace(out, " ")
        out = Regex("\\s+").replace(out, " ")
        return cleanField(out, 240)
    }

    private fun normalizeSymbols(value: String): String {
        return normalizeJapaneseInput(value)
            .replace("「", "")
            .replace("」", "")
            .replace("『", "")
            .replace("』", "")
            .replace("〜", "ー")
            .replace("～", "ー")
    }

    private fun removeDisfluencies(value: String): String {
        var out = disfluency.replace(value, "$1")
        while (true) {
            val next = leadingPreface.replace(out, "")
            if (next == out) break
            out = next
        }
        return out
    }

    private fun normalizeTaskWords(value: String): String {
        var out = value
        out = Regex("(?:ToDo|TODO|todo|トゥードゥー|トゥードゥ|トードゥー|トゥドゥ)", RegexOption.IGNORE_CASE)
            .replace(out, "タスク")
        out = out.replace("リマインダー", "リマインド")
        out = out.replace("メイル", "メール")
        out = Regex("ライン(?=(?:で|に)?(?:返信|返事|送る|連絡))").replace(out, "LINE")
        out = Regex("((?:洗濯物|布団|シーツ|タオル|衣類|服)を?)押す").replace(out, "$1干す")
        if (Regex("(課題|提出|レポート|学校|授業|終わらせ|出す)").containsMatchIn(out)) {
            out = out.replace("宿代", "宿題")
        }
        return out
    }

    private fun normalizeSttMisrecognitions(value: String): String {
        var out = value
        val taskContext = Regex(
            "(課題|課代|かだい|宿題|宿代|しゅくだい|レポート|れぽーと|学校|授業|締切|期限|提出|てっ\\s*出|てつ\\s*出|ていしゅつ|出す|だす|今日|明日|明後日|あさって|今週|来週|まで)",
            RegexOption.IGNORE_CASE,
        ).containsMatchIn(out)
        if (taskContext) {
            out = Regex("(?:てっ|てつ|てい|テッ|テツ|手っ|鉄)\\s*出").replace(out, "提出")
            out = Regex("(?:てっ|てつ|てい|テッ|テツ)\\s*しゅつ", RegexOption.IGNORE_CASE).replace(out, "提出")
            out = Regex("(?:ていしゅつ|てっしゅつ|テイシュツ|テッシュツ)", RegexOption.IGNORE_CASE).replace(out, "提出")
            out = Regex("(?:宿代|しゅくだい|シュクダイ)", RegexOption.IGNORE_CASE).replace(out, "宿題")
            out = Regex("(?:課代|かだい|カダイ)", RegexOption.IGNORE_CASE).replace(out, "課題")
            out = Regex("(?:れぽーと|リポート)", RegexOption.IGNORE_CASE).replace(out, "レポート")
        }
        if (Regex("(ゴミ|ごみ|明日|今日|朝|夜|出し|捨て)", RegexOption.IGNORE_CASE).containsMatchIn(out)) {
            out = Regex("(?:ごみ|ゴミ)\\s*(?:だし|ダシ)").replace(out, "ゴミ出し")
        }
        return out
    }

    private fun normalizeDateTimeParticles(value: String): String {
        var out = value
        out = Regex("(今日|明日|明後日|あさって|来週|今週)\\s*の\\s*(朝|昼|夕方|夜|深夜)").replace(out, "$1$2")
        out = Regex("(\\d{1,2})\\s*時\\s*(?:煮|二|ニ)(?=[^\\d]|$)").replace(out, "$1時に")
        out = Regex("(今日|明日|明後日|あさって|来週|今週)\\s*(?:煮|二|ニ)(?=\\s|$)").replace(out, "$1に")
        out = Regex("(?<=\\d)\\s+(?=時|分|月|日)").replace(out, "")
        out = Regex("(?<=時)\\s+(?=\\d{1,2}分)").replace(out, "")
        return out
    }

    private fun normalizePoliteVerbEndings(value: String): String {
        var out = value.trim()
        val endings = listOf(
            "買います" to "買う",
            "購入します" to "購入する",
            "送ります" to "送る",
            "確認します" to "確認する",
            "連絡します" to "連絡する",
            "電話します" to "電話する",
            "予約します" to "予約する",
            "提出します" to "提出する",
            "掃除します" to "掃除する",
            "準備します" to "準備する",
            "支払います" to "支払う",
            "払います" to "払う",
            "行きます" to "行く",
            "読みます" to "読む",
            "見ます" to "見る",
            "作ります" to "作る",
        )
        for ((from, to) in endings) {
            if (out.endsWith(from)) {
                out = out.removeSuffix(from) + to
                break
            }
        }
        return out
    }
}

data class TaskSchedule(
    val atMillis: Long,
    val hasTime: Boolean,
) {
    companion object {
        fun parse(text: String, nowMillis: Long = System.currentTimeMillis()): TaskSchedule? {
            val raw = normalizedText(text)
            if (raw.isBlank()) return null

            val now = Calendar.getInstance(Locale.JAPAN).apply { timeInMillis = nowMillis }
            val target = now.clone() as Calendar
            target.set(Calendar.SECOND, 0)
            target.set(Calendar.MILLISECOND, 0)
            var hasDate = false
            var explicitToday = false
            var weekdaySpecified = false

            when {
                Regex("明後日|あさって").containsMatchIn(raw) -> {
                    target.add(Calendar.DATE, 2)
                    hasDate = true
                }
                Regex("明日").containsMatchIn(raw) -> {
                    target.add(Calendar.DATE, 1)
                    hasDate = true
                }
                Regex("今日|本日|今夜|今日中|本日中").containsMatchIn(raw) -> {
                    hasDate = true
                    explicitToday = true
                }
                raw.contains("来週") -> {
                    target.set(Calendar.DAY_OF_WEEK, Calendar.MONDAY)
                    target.add(Calendar.DATE, 7)
                    hasDate = true
                }
            }

            if (!hasDate) {
                Regex("([月火水木金土日])曜(?:日)?").find(raw)?.let { match ->
                    val weekday = mapOf(
                        "月" to Calendar.MONDAY,
                        "火" to Calendar.TUESDAY,
                        "水" to Calendar.WEDNESDAY,
                        "木" to Calendar.THURSDAY,
                        "金" to Calendar.FRIDAY,
                        "土" to Calendar.SATURDAY,
                        "日" to Calendar.SUNDAY,
                    )[match.groupValues[1]] ?: return@let
                    val offset = (weekday - target.get(Calendar.DAY_OF_WEEK) + 7) % 7
                    target.add(Calendar.DATE, offset)
                    hasDate = true
                    weekdaySpecified = true
                }
            }

            if (!hasDate) {
                Regex("(20\\d{2})[/-](\\d{1,2})[/-](\\d{1,2})").find(raw)?.let { match ->
                    if (setDate(target, match.groupValues[1].toInt(), match.groupValues[2].toInt(), match.groupValues[3].toInt())) {
                        hasDate = true
                    }
                }
            }

            if (!hasDate) {
                Regex("(?<!\\d)(\\d{1,2})月(\\d{1,2})日").find(raw)?.let { match ->
                    val year = now.get(Calendar.YEAR)
                    if (setDate(target, year, match.groupValues[1].toInt(), match.groupValues[2].toInt())) {
                        if (target.timeInMillis < startOfToday(now).timeInMillis) target.add(Calendar.YEAR, 1)
                        hasDate = true
                    }
                }
            }

            if (!hasDate) {
                Regex("(?<!\\d)(\\d{1,2})/(\\d{1,2})(?!\\d)").find(raw)?.let { match ->
                    val year = now.get(Calendar.YEAR)
                    if (setDate(target, year, match.groupValues[1].toInt(), match.groupValues[2].toInt())) {
                        if (target.timeInMillis < startOfToday(now).timeInMillis) target.add(Calendar.YEAR, 1)
                        hasDate = true
                    }
                }
            }

            val time = findTime(raw)
            if (!hasDate && time == null) return null
            if (time != null) {
                var hour = time.hour
                if (!time.explicitMeridiem && !hasDate && hour in 1..11 && now.get(Calendar.HOUR_OF_DAY) >= 12 &&
                    !Regex("朝|早朝|朝一|午前|起床|出勤|朝食").containsMatchIn(raw) && hour < now.get(Calendar.HOUR_OF_DAY)
                ) {
                    hour += 12
                }
                target.set(Calendar.HOUR_OF_DAY, hour)
                target.set(Calendar.MINUTE, time.minute)
            } else {
                target.set(Calendar.HOUR_OF_DAY, 0)
                target.set(Calendar.MINUTE, 0)
            }

            if (!hasDate && time != null && !explicitToday && target.timeInMillis <= nowMillis) {
                target.add(Calendar.DATE, 1)
            }
            if (weekdaySpecified && time != null && target.timeInMillis <= nowMillis) {
                target.add(Calendar.DATE, 7)
            }
            return TaskSchedule(target.timeInMillis, time != null)
        }

        fun normalizedText(text: String): String = normalizeJapaneseDateNumbers(cleanField(text, 240))

        private data class ParsedTime(
            val hour: Int,
            val minute: Int,
            val explicitMeridiem: Boolean,
        )

        private fun findTime(raw: String): ParsedTime? {
            Regex("(午前|午後)\\s*(\\d{1,2})\\s*時(?:\\s*(\\d{1,2})\\s*分)?").find(raw)?.let { match ->
                var hour = match.groupValues[2].toInt()
                val minute = match.groupValues[3].ifBlank { "0" }.toInt()
                if (match.groupValues[1] == "午後" && hour < 12) hour += 12
                if (match.groupValues[1] == "午前" && hour == 12) hour = 0
                return validatedTime(hour, minute, true)
            }
            Regex("(?<!\\d)(\\d{1,2})[:：](\\d{2})(?!\\d)").find(raw)?.let { match ->
                return validatedTime(match.groupValues[1].toInt(), match.groupValues[2].toInt(), false)
            }
            Regex("(?<!\\d)(\\d{1,2})\\s*時半").find(raw)?.let { match ->
                return validatedTime(match.groupValues[1].toInt(), 30, false)
            }
            Regex("(?<!\\d)(\\d{1,2})\\s*時\\s*(\\d{1,2})\\s*分").find(raw)?.let { match ->
                return validatedTime(match.groupValues[1].toInt(), match.groupValues[2].toInt(), false)
            }
            Regex("(?<!\\d)(\\d{1,2})\\s*時(?!\\d)").find(raw)?.let { match ->
                return validatedTime(match.groupValues[1].toInt(), 0, false)
            }
            return when {
                raw.contains("朝") -> ParsedTime(9, 0, true)
                raw.contains("昼") -> ParsedTime(12, 0, true)
                raw.contains("夕方") -> ParsedTime(17, 0, true)
                raw.contains("夜") -> ParsedTime(20, 0, true)
                raw.contains("深夜") -> ParsedTime(23, 0, true)
                else -> null
            }
        }

        private fun validatedTime(hour: Int, minute: Int, explicitMeridiem: Boolean): ParsedTime? {
            return if (hour in 0..23 && minute in 0..59) ParsedTime(hour, minute, explicitMeridiem) else null
        }

        private fun setDate(target: Calendar, year: Int, month: Int, day: Int): Boolean {
            return try {
                target.isLenient = false
                target.set(year, month - 1, day)
                target.timeInMillis
                target.isLenient = true
                true
            } catch (_: IllegalArgumentException) {
                target.isLenient = true
                false
            }
        }

        private fun startOfToday(now: Calendar): Calendar {
            return (now.clone() as Calendar).apply {
                set(Calendar.HOUR_OF_DAY, 0)
                set(Calendar.MINUTE, 0)
                set(Calendar.SECOND, 0)
                set(Calendar.MILLISECOND, 0)
            }
        }

        private fun normalizeJapaneseDateNumbers(value: String): String {
            return Regex("([〇零一二三四五六七八九十百千]+)\\s*(時|分|月|日|年)").replace(value) { match ->
                val parsed = japaneseNumber(match.groupValues[1])
                if (parsed == null) match.value else "$parsed${match.groupValues[2]}"
            }
        }

        private fun japaneseNumber(value: String): Int? {
            val digits = mapOf('〇' to 0, '零' to 0, '一' to 1, '二' to 2, '三' to 3, '四' to 4, '五' to 5, '六' to 6, '七' to 7, '八' to 8, '九' to 9)
            var total = 0
            var current = 0
            for (char in value) {
                when (char) {
                    in digits.keys -> current = digits.getValue(char)
                    '十' -> {
                        total += (if (current == 0) 1 else current) * 10
                        current = 0
                    }
                    '百' -> {
                        total += (if (current == 0) 1 else current) * 100
                        current = 0
                    }
                    '千' -> {
                        total += (if (current == 0) 1 else current) * 1000
                        current = 0
                    }
                    else -> return null
                }
            }
            return total + current
        }
    }
}

interface LocalLlmStatus {
    fun status(): String
}

object TaskPayloadParser {
    fun fromJson(userText: String, raw: String, model: String): TaskPayload? {
        val block = Regex("\\{[\\s\\S]*\\}").find(raw)?.value ?: return null
        return try {
            val json = JSONObject(block)
            val tasks = mutableListOf<TaskEntry>()
            val arr = json.optJSONArray("tasks")
            if (arr != null) {
                for (i in 0 until arr.length()) {
                    val item = arr.optJSONObject(i) ?: continue
                    val task = item.optString("task")
                    if (task.isNotBlank()) {
                        tasks += TaskEntry(
                            task = task,
                            deadline = item.optString("deadline", ""),
                        )
                    }
                }
            }
            TaskPayload(
                intent = json.optString("intent", if (tasks.isNotEmpty()) "task_add" else "search_chat"),
                tasks = tasks,
                searchQuery = json.optString("search_query").ifBlank { null },
                reply = json.optString("reply"),
                summary = json.optString("summary", userText),
                memoText = json.optString("memo_text"),
                model = model,
            )
        } catch (_: Exception) {
            null
        }
    }

    fun fromLlmText(userText: String, raw: String, model: String): TaskPayload? {
        fromJson(userText, raw, model)?.let { return it }
        val line = raw.lines()
            .map { it.trim() }
            .firstOrNull { it.isNotBlank() && (it.contains("|") || it.contains("｜")) }
            ?: return null
        val arrowBody = line.substringAfter("=>", line)
        val body = arrowBody
            .substringAfter("->", arrowBody)
            .trim()
            .trim('`', '"', '。')
        // Older local models may still emit a third priority column. Keep
        // reading task/deadline for compatibility, but deliberately ignore
        // every field after the second one.
        val parts = body.split(Regex("[|｜]"), limit = 3)
            .map { it.trim(' ', '　', '`', '"', '。') }
        val task = stripLlmFieldLabel(parts.getOrNull(0).orEmpty(), "task|タスク|本文|内容")
        val deadline = stripLlmFieldLabel(parts.getOrNull(1).orEmpty(), "deadline|日時|時間|期限")
        if (task.isBlank() || task.length > 80) return null
        return TaskPayload(
            intent = "task_add",
            tasks = listOf(
                TaskEntry(
                    task = cleanField(task, 80),
                    deadline = cleanField(deadline, 40),
                ),
            ),
            summary = "タスク追加",
            model = model,
        )
    }

    private fun stripLlmFieldLabel(value: String, labels: String): String {
        return Regex("^(?:$labels)\\s*[:=：]\\s*", RegexOption.IGNORE_CASE)
            .replace(value.trim(), "")
            .trim(' ', '　', '`', '"', '。')
    }
}

private fun cleanField(value: String, maxChars: Int): String {
    return normalizeJapaneseInput(value)
        .replace(Regex("[\\r\\n\\t]+"), " ")
        .replace("|", "｜")
        .trim()
        .take(maxChars)
}

private fun normalizeJapaneseInput(value: String): String {
    val builder = StringBuilder(value.length)
    for (char in value) {
        builder.append(
            when (char) {
                in '０'..'９' -> '0' + (char - '０')
                '：' -> ':'
                '，' -> ','
                '　' -> ' '
                else -> char
            },
        )
    }
    return builder.toString()
}
