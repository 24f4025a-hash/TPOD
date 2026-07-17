package jp.tpod.tpod_flutter

import java.util.Calendar
import java.util.Locale
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test

class LanguageBehaviorTest {
    @Test
    fun normalizesSupportedLanguagesAndScreenState() {
        assertEquals("ja", normalizeTpodLanguage("ja-JP"))
        assertEquals("en", normalizeTpodLanguage("en-US"))
        assertEquals("en", normalizeTpodLanguage("fr-FR"))
        assertEquals("write:ja", tpodScreenState("WRITE", "ja"))
        assertEquals("write:en", tpodScreenState("WRITE", "en"))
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
    fun keepsEnglishSearchSeparateFromTasks() {
        val payload = EnglishTaskInterpreter.parse("Search for M5StampS3 documentation")

        assertEquals("search_chat", payload.intent)
        assertEquals("M5StampS3 documentation", payload.searchQuery)
        assertTrue(payload.tasks.isEmpty())
    }
}
