package jp.tpod.tpod_flutter

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.util.Calendar

class TaskInterpreterDogfoodTest {
    private data class ExpectedTask(
        val input: String,
        val task: String,
        val deadline: String = "",
    )

    private class FakeLlm(
        private val outputs: Map<String, TaskPayload?> = emptyMap(),
    ) : TaskLlmParser, LocalLlmStatus {
        override fun parse(text: String): TaskPayload? = outputs[text]
        override fun status(): String = "fake-local-llm"
    }

    @Test
    fun fuzzyShortInputsBecomeUsefulTasks() {
        val interpreter = LocalTaskInterpreter(FakeLlm())
        val cases = listOf(
            ExpectedTask("英語 課題", "英語の課題"),
            ExpectedTask("英語課題", "英語の課題"),
            ExpectedTask("英語の課題 明日の５時", "英語の課題", "5時"),
            ExpectedTask("進化課題だす", "進化の課題を出す"),
            ExpectedTask("5時 会議", "会議", "5時"),
            ExpectedTask("５時に会議", "会議", "5時"),
            ExpectedTask("会議5時くらい", "会議", "5時くらい"),
            ExpectedTask("金曜まで レポート", "レポート", "金曜まで"),
            ExpectedTask("明日朝 ゴミ", "ゴミを出す", "明日朝"),
            ExpectedTask("薬 夜", "薬を飲む", "夜"),
            ExpectedTask("山田さん返信", "山田さんに返信"),
            ExpectedTask("買う 牛乳 卵", "牛乳と卵を買う"),
            ExpectedTask("卵、牛乳、電池", "卵と牛乳と電池を買う"),
            ExpectedTask("歯医者 12/20 14:00", "歯医者", "12/20 14:00"),
            ExpectedTask("今日中 サーバ直す", "サーバ直す", "今日中"),
        )

        for (case in cases) {
            val payload = interpreter.parse(case.input)
            assertEquals(case.input, "task_add", payload.intent)
            assertEquals(case.input, case.task, payload.tasks.firstOrNull()?.task)
            assertEquals(case.input, case.deadline, payload.tasks.firstOrNull()?.deadline)
        }
    }

    @Test
    fun llmReplyOnlyDoesNotSwallowObviousTask() {
        val interpreter = LocalTaskInterpreter(
            FakeLlm(
                mapOf(
                    "英語 課題" to TaskPayload(intent = "search_chat", reply = "はい。", model = "mediapipe"),
                ),
            ),
        )

        val payload = interpreter.parse("英語 課題")

        assertEquals("task_add", payload.intent)
        assertEquals("英語の課題", payload.tasks.firstOrNull()?.task)
    }

    @Test
    fun searchAndMemoStayOutOfTaskList() {
        val interpreter = LocalTaskInterpreter(FakeLlm())

        val search = interpreter.parse("今日の天気教えて")
        assertEquals("search_chat", search.intent)
        assertEquals("今日の天気", search.searchQuery)

        val memo = interpreter.parse("メモ: TPODの外装案")
        assertEquals("memo", memo.intent)
        assertEquals("TPODの外装案", memo.memoText)
    }

    @Test
    fun llmJsonCanBeDogfoodedDirectly() {
        val payload = TaskPayloadParser.fromJson(
            "17時 ミーティング",
            """
                わかりました。
                {"intent":"task_add","tasks":[{"task":"ミーティング","priority":"medium","deadline":"17時"}],"search_query":null,"reply":"","summary":"タスク追加","memo_text":""}
            """.trimIndent(),
            model = "mediapipe",
        )

        assertNotNull(payload)
        assertEquals("task_add", payload?.intent)
        assertEquals("ミーティング", payload?.tasks?.firstOrNull()?.task)
        assertEquals("17時", payload?.tasks?.firstOrNull()?.deadline)
    }

    @Test
    fun llmPipeTextCanBeDogfoodedDirectly() {
        val payload = TaskPayloadParser.fromLlmText(
            "8時からデート",
            """
                8時からデート => デート|8時
            """.trimIndent(),
            model = "isolated-mediapipe",
        )

        assertNotNull(payload)
        assertEquals("task_add", payload?.intent)
        assertEquals("デート", payload?.tasks?.firstOrNull()?.task)
        assertEquals("8時", payload?.tasks?.firstOrNull()?.deadline)
    }

    @Test
    fun legacyLlmPriorityColumnIsIgnored() {
        val payload = TaskPayloadParser.fromLlmText(
            "佐藤さんへの返信、急ぎじゃないけど今日中",
            "佐藤さんに返信|今日中|medium",
            model = "isolated-mediapipe",
        )

        assertNotNull(payload)
        assertEquals("佐藤さんに返信", payload?.tasks?.firstOrNull()?.task)
        assertEquals("今日中", payload?.tasks?.firstOrNull()?.deadline)
    }

    @Test
    fun shortTimedTasksSkipLlmAndResolveToCalendarTime() {
        val interpreter = LocalTaskInterpreter(
            object : TaskLlmParser {
                override fun parse(text: String): TaskPayload? = error("short task must not wait for LLM")
            },
        )

        val payload = interpreter.parse("8時 会議")

        assertEquals("会議", payload.tasks.single().task)
        assertNotNull(payload.tasks.single().scheduledAtMillis)
        assertEquals(true, payload.tasks.single().scheduledHasTime)
    }

    @Test
    fun ordinaryVoiceTasksSkipLlm() {
        val interpreter = LocalTaskInterpreter(
            object : TaskLlmParser {
                override fun parse(text: String): TaskPayload? = error("voice task must not wait for LLM")
            },
        )

        val payload = interpreter.parse("帰りにスーパーで牛乳と卵を買っておく")

        assertEquals("task_add", payload.intent)
        assertEquals("帰りにスーパーで牛乳と卵を買っておく", payload.tasks.single().task)
    }

    @Test
    fun textInputDoesNotWaitForLlmEvenWhenModelExists() {
        val interpreter = LocalTaskInterpreter(
            object : TaskLlmParser {
                override fun parse(text: String): TaskPayload? = error("text input must not wait for LLM")
            },
        )

        val payload = interpreter.parse("8時からデート", allowLlm = false, refineFastPath = false)

        assertEquals("task_add", payload.intent)
        assertEquals("デート", payload.tasks.single().task)
        assertEquals("8時", payload.tasks.single().deadline)
    }

    @Test
    fun localRulesHandleNaturalVoiceTaskPhrasesWithoutLlm() {
        val interpreter = LocalTaskInterpreter(
            object : TaskLlmParser {
                override fun parse(text: String): TaskPayload? = error("local rules should handle natural task phrases")
            },
        )
        val cases = listOf(
            ExpectedTask("えっと8時からデートお願いします", "デート", "8時"),
            ExpectedTask("20時からデート", "デート", "20時"),
            ExpectedTask("明日の5時に英語の課題を出す", "英語の課題を出す", "5時"),
            ExpectedTask("金曜までにレポート提出", "レポート提出", "金曜まで"),
            ExpectedTask("帰りに牛乳買う", "帰りに牛乳買う"),
            ExpectedTask("明日朝にゴミ出し", "ゴミ出し", "明日朝"),
        )

        for (case in cases) {
            val normalized = VoiceCommandNormalizer.normalize(case.input).ifBlank { case.input }
            val payload = interpreter.parse(normalized, allowLlm = false, refineFastPath = false)
            assertEquals(case.input, "task_add", payload.intent)
            assertEquals(case.input, case.task, payload.tasks.single().task)
            assertEquals(case.input, case.deadline, payload.tasks.single().deadline)
        }
    }

    @Test
    fun sttMisrecognitionsAreRepairedBeforeTaskParsing() {
        val interpreter = LocalTaskInterpreter(
            object : TaskLlmParser {
                override fun parse(text: String): TaskPayload? = error("stt correction should keep common cases local")
            },
        )
        val cases = listOf(
            ExpectedTask("英語の課題てっ出", "英語の課題を出す"),
            ExpectedTask("明日までにレポートてつ出", "レポート提出", "明日まで"),
            ExpectedTask("宿代ていしゅつ", "宿題提出"),
            ExpectedTask("明日の朝ごみだし", "ゴミ出し", "明日朝"),
        )

        for (case in cases) {
            val normalized = VoiceCommandNormalizer.normalize(case.input).ifBlank { case.input }
            val payload = interpreter.parse(normalized, allowLlm = false, refineFastPath = false)
            assertEquals(case.input, "task_add", payload.intent)
            assertEquals(case.input, case.task, payload.tasks.single().task)
            assertEquals(case.input, case.deadline, payload.tasks.single().deadline)
        }
    }

    @Test
    fun voiceModeCanUseLlmToPolishScheduleNoise() {
        val interpreter = LocalTaskInterpreter(
            FakeLlm(
                mapOf(
                    "8時からデート" to TaskPayload(
                        intent = "task_add",
                        tasks = listOf(TaskEntry(task = "デート", deadline = "8時")),
                        model = "mediapipe",
                    ),
                ),
            ),
        )

        val payload = interpreter.parse("8時からデート", allowLlm = true, refineFastPath = true)

        assertEquals("task_add", payload.intent)
        assertEquals("デート", payload.tasks.single().task)
        assertEquals("8時", payload.tasks.single().deadline)
    }

    @Test
    fun exceptionalDailyPhrasesCanUseLlmEvenWhenFastPathExists() {
        val interpreter = LocalTaskInterpreter(
            FakeLlm(
                mapOf(
                    "週末までに部屋いい感じに片付けたい" to TaskPayload(
                        intent = "task_add",
                        tasks = listOf(TaskEntry(task = "部屋を片付ける", deadline = "週末まで")),
                        model = "fake-local-llm",
                    ),
                    "佐藤さんへの返信 急ぎじゃないけど今日中" to TaskPayload(
                        intent = "task_add",
                        tasks = listOf(TaskEntry(task = "佐藤さんに返信", deadline = "今日中")),
                        model = "fake-local-llm",
                    ),
                ),
            ),
        )

        val room = interpreter.parse("週末までに部屋いい感じに片付けたい", allowLlm = true, refineFastPath = false)
        assertEquals("部屋を片付ける", room.tasks.single().task)
        assertEquals("週末まで", room.tasks.single().deadline)

        val reply = interpreter.parse("佐藤さんへの返信 急ぎじゃないけど今日中", allowLlm = true, refineFastPath = false)
        assertEquals("佐藤さんに返信", reply.tasks.single().task)
        assertEquals("今日中", reply.tasks.single().deadline)
    }

    @Test
    fun timeOnlyAndRelativeDatesUsePcStyleScheduleResolution() {
        val now = Calendar.getInstance().apply {
            set(2026, Calendar.JUNE, 21, 16, 0, 0)
            set(Calendar.MILLISECOND, 0)
        }

        val evening = TaskSchedule.parse("8時 会議", now.timeInMillis)
        val tomorrowMorning = TaskSchedule.parse("明日8時 会議", now.timeInMillis)
        val eveningCalendar = Calendar.getInstance().apply { timeInMillis = evening!!.atMillis }
        val tomorrowCalendar = Calendar.getInstance().apply { timeInMillis = tomorrowMorning!!.atMillis }

        assertEquals(20, eveningCalendar.get(Calendar.HOUR_OF_DAY))
        assertEquals(0, eveningCalendar.get(Calendar.MINUTE))
        assertEquals(22, tomorrowCalendar.get(Calendar.DAY_OF_MONTH))
        assertEquals(8, tomorrowCalendar.get(Calendar.HOUR_OF_DAY))
    }

    @Test
    fun trailingParticleIsRemovedAfterRelativeDateExtraction() {
        val task = LocalTaskInterpreter(FakeLlm()).parse("英語の課題 明日の5時").tasks.single()

        assertEquals("英語の課題", task.task)
        assertNotNull(task.scheduledAtMillis)
        assertTrue(task.scheduledHasTime)
    }
}
