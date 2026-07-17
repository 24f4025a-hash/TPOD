package jp.tpod.tpod_flutter

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.view.View
import android.widget.RemoteViews
import org.json.JSONArray
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

class TpodTaskWidgetProvider : AppWidgetProvider() {
    override fun onUpdate(context: Context, appWidgetManager: AppWidgetManager, appWidgetIds: IntArray) {
        update(context, appWidgetManager, appWidgetIds)
    }

    companion object {
        fun updateAll(context: Context) {
            val manager = AppWidgetManager.getInstance(context)
            val ids = manager.getAppWidgetIds(ComponentName(context, TpodTaskWidgetProvider::class.java))
            update(context, manager, ids)
        }

        private fun update(context: Context, manager: AppWidgetManager, ids: IntArray) {
            if (ids.isEmpty()) return
            val rows = loadTaskRows(context)
            ids.forEach { id ->
                manager.updateAppWidget(id, buildViews(context, rows))
            }
        }

        private fun buildViews(context: Context, rows: List<String>): RemoteViews {
            val views = RemoteViews(context.packageName, R.layout.tpod_task_widget)
            val openIntent = Intent(context, MainActivity::class.java).apply {
                flags = Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TOP
            }
            val pendingIntent = PendingIntent.getActivity(
                context,
                2202,
                openIntent,
                PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE,
            )
            views.setOnClickPendingIntent(R.id.widget_root, pendingIntent)
            views.setTextViewText(R.id.widget_count, "${rows.size}")
            val rowIds = listOf(
                R.id.widget_task_1,
                R.id.widget_task_2,
                R.id.widget_task_3,
                R.id.widget_task_4,
                R.id.widget_task_5,
            )
            rowIds.forEachIndexed { index, rowId ->
                val text = rows.getOrNull(index)
                views.setViewVisibility(rowId, if (text == null) View.GONE else View.VISIBLE)
                views.setTextViewText(rowId, text ?: "")
            }
            views.setViewVisibility(R.id.widget_empty, if (rows.isEmpty()) View.VISIBLE else View.GONE)
            return views
        }

        private fun loadTaskRows(context: Context): List<String> {
            val prefs = context.getSharedPreferences("tpod_tasks", Context.MODE_PRIVATE)
            val raw = prefs.getString("items", null) ?: return emptyList()
            return try {
                val array = JSONArray(raw)
                buildList {
                    for (index in 0 until array.length()) {
                        val item = array.optJSONObject(index) ?: continue
                        val task = item.optString("task").trim()
                        if (task.isBlank()) continue
                        val deadline = item.optString("deadline").trim()
                        val scheduledAt = if (item.has("scheduledAt") && !item.isNull("scheduledAt")) {
                            item.optLong("scheduledAt").takeIf { it > 0L }
                        } else {
                            null
                        }
                        val hasTime = item.optBoolean("scheduledHasTime", false)
                        add(compactTaskLabel(task, deadline, scheduledAt, hasTime))
                        if (size >= 5) break
                    }
                }
            } catch (_: Exception) {
                emptyList()
            }
        }

        private fun compactTaskLabel(
            task: String,
            deadline: String,
            scheduledAt: Long?,
            scheduledHasTime: Boolean,
        ): String {
            val schedule = scheduledAt?.let { millis ->
                val pattern = if (scheduledHasTime) "M/d H:mm" else "M/d"
                SimpleDateFormat(pattern, Locale.JAPAN).format(Date(millis))
            } ?: deadline
            val label = if (schedule.isBlank()) task else "$task  $schedule"
            return label.replace(Regex("\\s+"), " ").take(42)
        }
    }
}
