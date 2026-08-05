package jp.tpod.tpod_flutter

import java.util.Calendar
import java.util.Locale
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test

class LanguageBehaviorTest {
    private class LanguageAwareLlm(
        private val output: String,
        private val deadline: String = "",
    ) : TaskLlmParser {
        var requestedLanguage: String? = null

        override fun parse(text: String): TaskPayload? = null

        override fun parse(text: String, language: String): TaskPayload {
            requestedLanguage = language
            return TaskPayload(
                intent = "task_add",
                tasks = listOf(TaskEntry(output, deadline)),
                model = "fake-llm",
            )
        }
    }

    @Test
    fun normalizesSupportedLanguagesAndScreenState() {
        assertEquals("ja", normalizeTpodLanguage("ja-JP"))
        assertEquals("en", normalizeTpodLanguage("en-US"))
        assertEquals("en", normalizeTpodLanguage("fr-FR"))
        assertEquals("write:ja", tpodScreenState("WRITE", "ja"))
        assertEquals("write:en", tpodScreenState("WRITE", "en"))
        assertEquals("TPODLANG|ja", tpodLanguageCommand("ja-JP"))
        assertEquals("TPODLANG|en", tpodLanguageCommand("en-US"))
    }

    @Test
    fun keepsOnlyTheLatestReplaceablePayloadType() {
        assertTrue(shouldSupersedeQueuedTpodPayload("TPODLANG|en", "TPODLANG|ja"))
        assertTrue(
            shouldSupersedeQueuedTpodPayload(
                "TPODSHARD|idle:en|||Waiting for tasks",
                "TPODSHARD|idle:ja|||タスク待機中",
            ),
        )
        assertTrue(!shouldSupersedeQueuedTpodPayload("TIME|1", "TPODLANG|en"))
        assertTrue(!shouldSupersedeQueuedTpodPayload("TPODLANG|en", "TIME|2"))
    }

    @Test
    fun parsesEnglishTaskWithTomorrowAndTime() {
        val now = Calendar.getInstance(Locale.US).apply {
            set(2026, Calendar.JULY, 17, 12, 0, 0)
            set(Calendar.MILLISECOND, 0)
        }
        val payload = EnglishTaskInterpreter.parse(
            "Remind me to buy milk tomorrow at 5 PM",
            now.timeInMillis,
        )

        assertEquals("task_add", payload.intent)
        assertEquals("buy milk", payload.tasks.single().task)
        assertTrue(payload.tasks.single().scheduledHasTime)
        val scheduledAt = payload.tasks.single().scheduledAtMillis
        assertNotNull(scheduledAt)
        val scheduled = Calendar.getInstance(Locale.US).apply { timeInMillis = scheduledAt!! }
        assertEquals(18, scheduled.get(Calendar.DAY_OF_MONTH))
        assertEquals(17, scheduled.get(Calendar.HOUR_OF_DAY))
    }

    @Test
    fun interpretsAmbiguousFiveAsFivePmAndRemovesItFromTask() {
        val now = Calendar.getInstance(Locale.US).apply {
            set(2026, Calendar.AUGUST, 1, 12, 0, 0)
            set(Calendar.MILLISECOND, 0)
        }
        val payload = EnglishTaskInterpreter.parse(
            "Remind me to submit homework tomorrow at 5",
            now.timeInMillis,
        )

        val task = payload.tasks.single()
        val scheduled = Calendar.getInstance(Locale.US).apply {
            timeInMillis = requireNotNull(task.scheduledAtMillis)
        }
        assertEquals("submit homework", task.task)
        assertEquals(2, scheduled.get(Calendar.DAY_OF_MONTH))
        assertEquals(17, scheduled.get(Calendar.HOUR_OF_DAY))
        assertTrue(task.scheduledHasTime)
    }

    @Test
    fun keepsEnglishSearchSeparateFromTasks() {
        val payload = EnglishTaskInterpreter.parse("Search for M5StampS3 documentation")

        assertEquals("search_chat", payload.intent)
        assertEquals("M5StampS3 documentation", payload.searchQuery)
        assertTrue(payload.tasks.isEmpty())
    }

    @Test
    fun parsesEnglishMemoWithoutTurningItIntoATask() {
        val payload = EnglishTaskInterpreter.parse("Memo: VPN credentials rotate quarterly")

        assertEquals("memo", payload.intent)
        assertEquals("VPN credentials rotate quarterly", payload.memoText)
        assertTrue(payload.tasks.isEmpty())
    }

    @Test
    fun parsesNextWeekdayAndRemovesScheduleFromTaskText() {
        val now = Calendar.getInstance(Locale.US).apply {
            set(2026, Calendar.JULY, 17, 12, 0, 0)
            set(Calendar.MILLISECOND, 0)
        }
        val payload = EnglishTaskInterpreter.parse(
            "Remind me to call Alex next Friday at 3:30 PM",
            now.timeInMillis,
        )

        val task = payload.tasks.single()
        assertEquals("call Alex", task.task)
        assertTrue(task.scheduledHasTime)
        val scheduled = Calendar.getInstance(Locale.US).apply {
            timeInMillis = requireNotNull(task.scheduledAtMillis)
        }
        assertEquals(24, scheduled.get(Calendar.DAY_OF_MONTH))
        assertEquals(15, scheduled.get(Calendar.HOUR_OF_DAY))
        assertEquals(30, scheduled.get(Calendar.MINUTE))
    }

    @Test
    fun rollsPastTimeOnlyReminderToTomorrow() {
        val now = Calendar.getInstance(Locale.US).apply {
            set(2026, Calendar.JULY, 17, 12, 0, 0)
            set(Calendar.MILLISECOND, 0)
        }
        val payload = EnglishTaskInterpreter.parse(
            "Remind me to stretch at 9 AM",
            now.timeInMillis,
        )

        val task = payload.tasks.single()
        val scheduled = Calendar.getInstance(Locale.US).apply {
            timeInMillis = requireNotNull(task.scheduledAtMillis)
        }
        assertEquals("stretch", task.task)
        assertEquals(18, scheduled.get(Calendar.DAY_OF_MONTH))
        assertEquals(9, scheduled.get(Calendar.HOUR_OF_DAY))
    }

    @Test
    fun refinesNoisyEnglishVoiceWithEnglishLlm() {
        val llm = LanguageAwareLlm("submit homework", "tomorrow at 5 PM")
        val payload = LocalTaskInterpreter(llm).parse(
            "Um remind me to submit home work tomorrow at 5 PM",
            allowLlm = true,
            language = "en",
        )

        assertEquals("en", llm.requestedLanguage)
        assertEquals("submit homework", payload.tasks.single().task)
        assertTrue(payload.tasks.single().scheduledHasTime)
        assertEquals("llama.cpp-local", payload.model)
    }

    @Test
    fun refinesPhoneticKatakanaEnglishWithEnglishLlm() {
        val llm = LanguageAwareLlm("submit homework", "tomorrow")
        val payload = LocalTaskInterpreter(llm).parse(
            "リマインドミートゥサブミットホームワークトゥモロー",
            allowLlm = true,
            language = "en",
        )

        assertEquals("en", llm.requestedLanguage)
        assertEquals("submit homework", payload.tasks.single().task)
        assertEquals("llama.cpp-local", payload.model)
    }

    @Test
    fun rejectsHallucinatedEnglishCorrection() {
        val llm = LanguageAwareLlm("Book a flight to London next Tuesday")
        val input = "Um remind me to submit homework tomorrow"
        val payload = LocalTaskInterpreter(llm).parse(input, allowLlm = true, language = "en")

        assertEquals("submit homework", payload.tasks.single().task)
        assertEquals("rules", payload.model)
    }

    @Test
    fun keepsRuleParsedTimeWhenEnglishLlmChangesIt() {
        val input = "Um remind me to call Alex tomorrow at 4 PM"
        val rulePayload = EnglishTaskInterpreter.parse(input)
        val llm = LanguageAwareLlm("call Alex", "tomorrow at 9 PM")
        val payload = LocalTaskInterpreter(llm).parse(input, allowLlm = true, language = "en")

        assertEquals(rulePayload.tasks.single().scheduledAtMillis, payload.tasks.single().scheduledAtMillis)
        assertEquals(rulePayload.tasks.single().deadline, payload.tasks.single().deadline)
    }

    @Test
    fun acceptsFlexibleLlmSummaryWhilePreservingNamesAndTerms() {
        val llm = LanguageAwareLlm("prepare Q3 launch slides for Mika", "Friday at 6 PM")
        val payload = LocalTaskInterpreter(llm).parse(
            "Um I need to prepare the Q3 launch slides for Mika before the review on Friday at 6 PM",
            allowLlm = true,
            language = "en",
        )

        assertEquals("prepare Q3 launch slides for Mika", payload.tasks.single().task)
        assertEquals("llama.cpp-local", payload.model)
    }

    @Test
    fun skipsLlmForShortClearEnglishCommand() {
        val llm = LanguageAwareLlm("Buy eggs and invent something")
        val payload = LocalTaskInterpreter(llm).parse("Buy milk", allowLlm = true, language = "en")

        assertEquals(null, llm.requestedLanguage)
        assertEquals("Buy milk", payload.tasks.single().task)
        assertEquals("rules", payload.model)
    }
}
