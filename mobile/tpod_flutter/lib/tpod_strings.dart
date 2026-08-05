import 'package:flutter/widgets.dart';

/// Small, dependency-free localization layer for TPOD-specific copy.
///
/// Material's built-in widgets use Flutter's localization delegates; this
/// class covers the product strings that belong to TPOD itself.
class TpodStrings {
  const TpodStrings(this.languageCode);

  factory TpodStrings.of(BuildContext context) =>
      TpodStrings(Localizations.localeOf(context).languageCode);

  final String languageCode;

  bool get isJapanese => languageCode == 'ja';

  String get linked => isJapanese ? '接続済み' : 'LINKED';
  String get scanning => isJapanese ? '検索中' : 'SCANNING';
  String get calendar => isJapanese ? 'カレンダー' : 'Calendar';
  String get displayRedraw => isJapanese ? '画面を再描画' : 'Display redraw';
  String get pairTpod => isJapanese ? 'TPODをペアリング' : 'Pair TPOD';
  String get reconnect => isJapanese ? '再接続' : 'Reconnect';
  String get switchToEnglish => isJapanese ? '英語に切り替え' : 'Switch to English';
  String get switchToJapanese =>
      isJapanese ? '日本語に切り替え' : 'Switch to Japanese';
  String get save => isJapanese ? '保存' : 'Save';
  String get cancel => isJapanese ? 'キャンセル' : 'Cancel';
  String get taskBufferEmpty => isJapanese ? 'タスクはありません' : 'TASK BUFFER EMPTY';
  String get delete => isJapanese ? '削除' : 'Delete';
  String get previousMonth => isJapanese ? '前の月' : 'Previous month';
  String get nextMonth => isJapanese ? '次の月' : 'Next month';
  String get addScheduledTask => isJapanese ? '予定タスクを追加' : 'Add scheduled task';
  String get noTasksOnDate =>
      isJapanese ? 'この日のタスクはありません' : 'NO TASKS ON THIS DATE';
  String get allDay => isJapanese ? '終日' : 'ALL DAY';
  String get invalidTpodQr =>
      isJapanese ? 'TPODのQRコードではありません' : 'INVALID TPOD QR';
  String get pairingFailed => isJapanese ? 'ペアリングに失敗しました' : 'PAIRING FAILED';
  String get closeScanner => isJapanese ? 'スキャナーを閉じる' : 'Close scanner';
  String get pairing => isJapanese ? 'ペアリング中…' : 'PAIRING...';
  String get pairTitle => isJapanese ? 'TPOD ペアリング' : 'TPOD PAIR';
  String get date => isJapanese ? '日付' : 'Date';
  String get addTask => isJapanese ? 'タスクを追加' : 'Add task';
  String get time => isJapanese ? '時刻' : 'Time';
  String get taskSearchMemo =>
      isJapanese ? 'タスク／検索／メモ' : 'TASK / SEARCH / MEMO';
  String get taskMemo => isJapanese ? 'タスク／メモ' : 'TASK / MEMO';
  String get send => isJapanese ? '送信' : 'Send';
  String get stop => isJapanese ? '停止' : 'Stop';
  String get record => isJapanese ? '録音' : 'Record';
  String get sync => isJapanese ? '同期' : 'SYNC';
  String get languageChanged => isJapanese ? '日本語モード' : 'ENGLISH MODE';

  List<String> get weekdays => isJapanese
      ? const ['日', '月', '火', '水', '木', '金', '土']
      : const ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'];

  String statusLabel(String status) {
    if (!isJapanese) return status;
    const labels = <String, String>{
      '>READY': '>待機中',
      '>LISTENING': '>録音中',
      '>DETECTED TASK': '>音声を検出',
      '>ANALYZING': '>解析中',
      '>ADDED TASK': '>タスクを追加',
      '>UPDATED TASK': '>タスクを更新',
      '>CANCELLED': '>キャンセル',
      '>SEARCH SENT': '>検索を開始',
      '>SEARCH UNAVAILABLE': '>検索できません',
      '>ERROR': '>エラー',
    };
    return labels[status] ?? status;
  }
}
