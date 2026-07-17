package jp.tpod.tpod_flutter

import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

class TaskInterpreterDailyDogfoodTest {
    private class NoopLlm : TaskLlmParser, LocalLlmStatus {
        override fun parse(text: String): TaskPayload? = null
        override fun status(): String = "dogfood-noop-llm"
    }

    @Test
    fun dailyLifePhrasesReportCurrentTaskification() {
        val interpreter = LocalTaskInterpreter(NoopLlm())
        val samples = listOf(
            "冷蔵庫の中そろそろ見といた方がいいかも",
            "明日雨っぽいから傘持つ",
            "今度会うときに田中さんに本返す",
            "週末までに部屋いい感じに片付けたい",
            "次スーパー行ったら洗剤買う",
            "Amazonの段ボール捨てる",
            "請求書のやつ、月曜午前に確認",
            "歯医者の予約そろそろ取る",
            "旅行の前にモバイルバッテリー充電",
            "帰ったら洗濯機回す",
            "家出る前にエアコン消す",
            "そういえばパスポートの期限確認",
            "来週の打ち合わせまでに資料ざっくり作る",
            "PayPayにチャージしておく",
            "寝る前に薬",
            "佐藤さんへの返信、急ぎじゃないけど今日中",
            "朝イチで銀行振り込み",
            "金曜日、保育園の書類忘れずに",
            "あとで動画のメモをNotionに移す",
            "出かける前に水筒入れる",
        )

        val rows = samples.map { raw ->
            val normalized = VoiceCommandNormalizer.normalize(raw).ifBlank { raw }
            val payload = interpreter.parse(normalized, allowLlm = false, refineFastPath = false)
            val task = payload.tasks.firstOrNull()
            listOf(
                raw,
                normalized,
                payload.intent,
                task?.task.orEmpty(),
                task?.deadline.orEmpty(),
            )
        }

        val report = buildString {
            appendLine("input\tnormalized\tintent\ttask\tdeadline")
            rows.forEach { row -> appendLine(row.joinToString("\t")) }
        }
        val outFile = File("build/tpod-dogfood/daily-task-dogfood.tsv")
        outFile.parentFile?.mkdirs()
        outFile.writeText(report)
        assertTrue(rows.isNotEmpty())
    }
}
