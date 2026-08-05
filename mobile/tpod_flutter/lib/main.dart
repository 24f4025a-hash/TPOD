import 'dart:async';
import 'dart:math' as math;

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:mobile_scanner/mobile_scanner.dart';

import 'tpod_strings.dart';

void main() {
  runApp(const TpodApp());
}

class TpodApp extends StatefulWidget {
  const TpodApp({super.key});

  @override
  State<TpodApp> createState() => _TpodAppState();
}

class _TpodAppState extends State<TpodApp> {
  late String _languageCode =
      WidgetsBinding.instance.platformDispatcher.locale.languageCode == 'ja'
      ? 'ja'
      : 'en';

  void _setLanguage(String languageCode) {
    final normalized = languageCode == 'ja' ? 'ja' : 'en';
    if (_languageCode == normalized) return;
    setState(() => _languageCode = normalized);
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'TPOD',
      debugShowCheckedModeBanner: false,
      locale: Locale(_languageCode),
      supportedLocales: const [Locale('en'), Locale('ja')],
      localizationsDelegates: const [
        GlobalMaterialLocalizations.delegate,
        GlobalWidgetsLocalizations.delegate,
        GlobalCupertinoLocalizations.delegate,
      ],
      theme: ThemeData(
        useMaterial3: true,
        fontFamily: 'monospace',
        colorScheme: const ColorScheme.dark(
          surface: Color(0xFF090D0B),
          primary: Color(0xFF2BFF9A),
          secondary: Color(0xFFFFB84D),
          error: Color(0xFFFF5364),
        ),
      ),
      home: TpodHomePage(
        languageCode: _languageCode,
        onLanguageChanged: _setLanguage,
      ),
    );
  }
}

class TpodHomePage extends StatefulWidget {
  const TpodHomePage({
    required this.languageCode,
    required this.onLanguageChanged,
    super.key,
  });

  final String languageCode;
  final ValueChanged<String> onLanguageChanged;

  @override
  State<TpodHomePage> createState() => _TpodHomePageState();
}

class _TpodHomePageState extends State<TpodHomePage>
    with SingleTickerProviderStateMixin {
  static const _native = MethodChannel('tpod/native');
  static const _events = EventChannel('tpod/events');

  final _textController = TextEditingController();
  final _composerFocusNode = FocusNode();
  final List<TpodTask> _tasks = [];
  final List<String> _console = ['>READY'];
  StreamSubscription<dynamic>? _subscription;
  late final AnimationController _ticker;
  late final PageController _pageController;
  Timer? _confirmTimer;
  Timer? _facePulseTimer;

  bool _connected = false;
  bool _recording = false;
  bool _processing = false;
  bool _confirming = false;
  int _confirmRemainingMs = 0;
  String _status = '>READY';
  String _transcript = '';
  String _llmStatus = 'rules+local LLM slot';
  _BatterySnapshot? _battery;
  DateTime? _lastSyncAt;
  _FaceMode? _facePulse;
  DateTime _calendarMonth = DateTime(DateTime.now().year, DateTime.now().month);
  DateTime _calendarDay = DateUtils.dateOnly(DateTime.now());

  @override
  void initState() {
    super.initState();
    _ticker = AnimationController(
      vsync: this,
      duration: const Duration(milliseconds: 1200),
    )..repeat();
    _pageController = PageController();
    _subscription = _events.receiveBroadcastStream().listen(_handleEvent);
    _bootstrap();
    _confirmTimer = Timer.periodic(const Duration(milliseconds: 120), (timer) {
      if (!mounted) {
        timer.cancel();
        return;
      }
      if (_confirming && _confirmRemainingMs > 0) {
        setState(() {
          _confirmRemainingMs = math.max(0, _confirmRemainingMs - 120);
          if (_confirmRemainingMs == 0) {
            _confirming = false;
          }
        });
      }
    });
  }

  @override
  void dispose() {
    _confirmTimer?.cancel();
    _facePulseTimer?.cancel();
    _subscription?.cancel();
    _ticker.dispose();
    _pageController.dispose();
    _composerFocusNode.dispose();
    _textController.dispose();
    super.dispose();
  }

  Future<void> _bootstrap() async {
    try {
      await _native.invokeMethod('requestPermissions');
      final snapshot = await _native.invokeMethod<dynamic>('initialize');
      if (snapshot is Map) {
        final language = snapshot['language']?.toString();
        if (language == 'ja' || language == 'en') {
          widget.onLanguageChanged(language!);
        }
        _handleEvent(snapshot);
      }
    } on MissingPluginException {
      _pushConsole('>NATIVE CHANNEL OFFLINE');
    }
  }

  void _handleEvent(dynamic raw) {
    if (!mounted || raw is! Map) return;
    final event = Map<String, dynamic>.from(raw);
    final type = event['type']?.toString();
    setState(() {
      switch (type) {
        case 'snapshot':
          _connected = event['connected'] == true;
          _recording = event['recording'] == true;
          _processing = event['processing'] == true;
          _confirming = event['confirming'] == true;
          _confirmRemainingMs = _asInt(event['confirmRemainingMs']);
          _status = event['status']?.toString() ?? _status;
          _transcript = event['transcript']?.toString() ?? _transcript;
          _battery = _BatterySnapshot.fromMap(event['battery']);
          _lastSyncAt = _dateTimeFromMillis(event['lastSyncAt']);
          _replaceTasks(event['tasks']);
          break;
        case 'connection':
          _connected = event['connected'] == true;
          _pushConsole(_connected ? '>TPOD CONNECTED' : '>TPOD LINK LOST');
          break;
        case 'recording':
          _recording = event['recording'] == true;
          break;
        case 'confirm':
          _confirming = event['active'] == true;
          _confirmRemainingMs = _asInt(event['remainingMs']);
          if (event['text'] != null) {
            _transcript = event['text'].toString();
          }
          break;
        case 'transcript':
          _transcript = event['text']?.toString() ?? '';
          _pushConsole('>VOICE $_transcript');
          break;
        case 'analysis':
          final payload = event['payload'];
          if (payload is Map && payload['llm_model'] != null) {
            _llmStatus = payload['llm_model'].toString();
          }
          break;
        case 'tasks':
          _replaceTasks(event['tasks']);
          break;
        case 'status':
          _status = event['status']?.toString() ?? _status;
          _processing =
              _status.contains('ANALYZ') || _status.contains('DETECTED');
          _pulseFaceForStatus(_status);
          _pushConsole(_status);
          break;
        case 'battery':
          _battery = _BatterySnapshot.fromMap(event);
          break;
        case 'sync':
          _lastSyncAt = _dateTimeFromMillis(event['lastSyncAt']) ?? _lastSyncAt;
          break;
        case 'ai':
          _llmStatus = event['llm']?.toString() ?? _llmStatus;
          _pushConsole('>AI ${event['stt'] ?? 'STT'} / $_llmStatus');
          break;
        case 'error':
          _status = event['status']?.toString() ?? '>ERROR';
          _pushConsole('>ERROR ${event['message'] ?? ''}');
          break;
      }
    });
  }

  void _replaceTasks(dynamic raw) {
    _tasks
      ..clear()
      ..addAll(
        (raw is List ? raw : const []).whereType<Map>().map(
          (item) => TpodTask.fromMap(Map<String, dynamic>.from(item)),
        ),
      );
  }

  void _pulseFaceForStatus(String status) {
    final upper = status.toUpperCase();
    final pulse = upper.contains('ADDED')
        ? _FaceMode.write
        : upper.contains('CLEARED') || upper.contains('CANCEL')
        ? _FaceMode.cancel
        : null;
    if (pulse == null) return;
    _facePulse = pulse;
    _facePulseTimer?.cancel();
    _facePulseTimer = Timer(const Duration(milliseconds: 1400), () {
      if (!mounted) return;
      setState(() => _facePulse = null);
    });
  }

  int _asInt(dynamic value) {
    if (value is int) return value;
    if (value is num) return value.round();
    return int.tryParse(value?.toString() ?? '') ?? 0;
  }

  DateTime? _dateTimeFromMillis(dynamic value) {
    final millis = value is int
        ? value
        : value is num
        ? value.round()
        : int.tryParse(value?.toString() ?? '');
    if (millis == null || millis <= 0) return null;
    return DateTime.fromMillisecondsSinceEpoch(millis);
  }

  void _pushConsole(String line) {
    final cleaned = line.trim();
    if (cleaned.isEmpty) return;
    if (_console.isNotEmpty && _console.last == cleaned) return;
    _console.add(cleaned.startsWith('>') ? cleaned : '>$cleaned');
    while (_console.length > 6) {
      _console.removeAt(0);
    }
  }

  Future<void> _toggleVoice() async {
    HapticFeedback.selectionClick();
    if (_recording) {
      await _native.invokeMethod('stopVoice');
    } else {
      await _native.invokeMethod('startVoice');
    }
  }

  Future<void> _submitText() async {
    final text = _textController.text.trim();
    if (text.isEmpty) return;
    _textController.clear();
    HapticFeedback.lightImpact();
    await _native.invokeMethod('submitText', {'text': text});
  }

  Future<void> _deleteTask(String id) async {
    if (_processing || _confirming) return;
    HapticFeedback.selectionClick();
    await _native.invokeMethod('deleteTask', {'id': id});
  }

  Future<void> _editTask(String id, String task) async {
    if (_processing || _confirming) return;
    HapticFeedback.selectionClick();
    await _native.invokeMethod('updateTask', {'id': id, 'task': task});
  }

  Future<void> _cancelConfirm() async {
    HapticFeedback.mediumImpact();
    await _native.invokeMethod('cancelConfirm');
  }

  Future<void> _reconnect() async {
    await _native.invokeMethod('reconnect');
  }

  Future<void> _resetLcd() async {
    HapticFeedback.mediumImpact();
    try {
      final result = await _native.invokeMethod<dynamic>('resetLcd');
      if (result is Map && result['accepted'] == true) {
        setState(() => _pushConsole('>DISPLAY REDRAW SENT'));
      } else {
        setState(() => _pushConsole('>DISPLAY REDRAW QUEUED'));
      }
    } on MissingPluginException {
      setState(() => _pushConsole('>NATIVE CHANNEL OFFLINE'));
    }
  }

  Future<void> _toggleLanguage() async {
    final next = widget.languageCode == 'ja' ? 'en' : 'ja';
    HapticFeedback.selectionClick();
    try {
      final result = await _native.invokeMethod<dynamic>('setLanguage', {
        'language': next,
      });
      final applied = result is Map ? result['language']?.toString() : next;
      if (applied == 'ja' || applied == 'en') {
        widget.onLanguageChanged(applied!);
      }
    } on MissingPluginException {
      widget.onLanguageChanged(next);
    }
  }

  void _openCalendar() {
    _pageController.animateToPage(
      1,
      duration: const Duration(milliseconds: 240),
      curve: Curves.easeOutCubic,
    );
  }

  Future<void> _showPairScanner() async {
    final paired = await Navigator.of(context).push<bool>(
      MaterialPageRoute(
        builder: (context) => _TpodPairScanner(
          onCode: (payload) async {
            final result = await _native.invokeMethod<dynamic>('pairFromQr', {
              'payload': payload,
            });
            return result is Map && result['paired'] == true;
          },
        ),
      ),
    );
    if (paired == true) HapticFeedback.mediumImpact();
  }

  void _changeCalendarMonth(int delta) {
    final next = DateTime(_calendarMonth.year, _calendarMonth.month + delta);
    setState(() {
      _calendarMonth = next;
      _calendarDay = DateTime(next.year, next.month, 1);
    });
  }

  Future<void> _showCalendarTaskSheet() async {
    if (_processing || _confirming) return;
    final draft = await showModalBottomSheet<_CalendarTaskDraft>(
      context: context,
      isScrollControlled: true,
      backgroundColor: const Color(0xFF0D1511),
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.vertical(top: Radius.circular(8)),
      ),
      builder: (sheetContext) => _CalendarTaskSheet(initialDay: _calendarDay),
    );
    if (!mounted || draft == null) return;
    try {
      await _native.invokeMethod('addCalendarTask', {
        'task': draft.task,
        'scheduledAt': draft.scheduledAt.millisecondsSinceEpoch,
      });
    } on PlatformException catch (error) {
      if (mounted) {
        setState(() => _pushConsole('>CALENDAR ERROR ${error.code}'));
      }
    }
  }

  _FaceMode get _faceMode {
    final upper = _status.toUpperCase();
    if (_facePulse != null) return _facePulse!;
    if (upper.contains('ERROR')) return _FaceMode.error;
    if (_recording || upper.contains('LISTEN')) return _FaceMode.listening;
    if (_confirming) return _FaceMode.cancel;
    if (_processing || upper.contains('ANALYZ')) {
      return _FaceMode.thinking;
    }
    if (upper.contains('DETECTED') || upper.contains('SEARCH')) {
      return _FaceMode.search;
    }
    if (upper.contains('TALK') || upper.contains('VOICE')) {
      return _FaceMode.talk;
    }
    return _FaceMode.idle;
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xFF090D0B),
      body: SafeArea(
        child: Stack(
          children: [
            const Positioned.fill(child: _ScanlineBackdrop()),
            Column(
              children: [
                _Header(
                  connected: _connected,
                  status: _status,
                  llmStatus: _llmStatus,
                  ticker: _ticker,
                  faceMode: _faceMode,
                  battery: _battery,
                  lastSyncAt: _lastSyncAt,
                  onReconnect: _reconnect,
                  onResetLcd: _resetLcd,
                  onCalendar: _openCalendar,
                  onPair: _showPairScanner,
                  languageCode: widget.languageCode,
                  onLanguageChanged: _toggleLanguage,
                ),
                Expanded(
                  child: PageView(
                    controller: _pageController,
                    children: [
                      Padding(
                        padding: const EdgeInsets.fromLTRB(14, 0, 14, 78),
                        child: Column(
                          children: [
                            if (_confirming)
                              _ConfirmPanel(
                                remainingMs: _confirmRemainingMs,
                                transcript: _transcript,
                                onCancel: _cancelConfirm,
                              ),
                            if (_confirming) const SizedBox(height: 8),
                            Expanded(
                              child: _TaskList(
                                tasks: _tasks,
                                disabled: _processing || _confirming,
                                onDelete: _deleteTask,
                                onEdit: _showEditTaskSheet,
                              ),
                            ),
                          ],
                        ),
                      ),
                      Padding(
                        padding: const EdgeInsets.fromLTRB(14, 0, 14, 78),
                        child: _CalendarPanel(
                          month: _calendarMonth,
                          selectedDay: _calendarDay,
                          tasks: _tasks,
                          onMonthChanged: _changeCalendarMonth,
                          onDaySelected: (day) =>
                              setState(() => _calendarDay = day),
                          onAddTask: _showCalendarTaskSheet,
                          onEditTask: _showEditTaskSheet,
                        ),
                      ),
                    ],
                  ),
                ),
              ],
            ),
            Positioned(
              left: 10,
              right: 10,
              bottom: 10,
              child: _ChatComposer(
                controller: _textController,
                focusNode: _composerFocusNode,
                enabled: !_processing && !_confirming,
                recording: _recording,
                onSubmit: _submitText,
                onVoice: _toggleVoice,
              ),
            ),
          ],
        ),
      ),
    );
  }

  Future<void> _showEditTaskSheet(TpodTask task) async {
    if (_processing || _confirming) return;
    final controller = TextEditingController(
      text: task.task,
    )..selection = TextSelection(baseOffset: 0, extentOffset: task.task.length);

    try {
      final updated = await showModalBottomSheet<String>(
        context: context,
        isScrollControlled: true,
        backgroundColor: const Color(0xFF0D1511),
        shape: const RoundedRectangleBorder(
          borderRadius: BorderRadius.vertical(top: Radius.circular(8)),
        ),
        builder: (sheetContext) {
          void submit() {
            final value = controller.text.trim();
            if (value.isEmpty) return;
            Navigator.pop(sheetContext, value);
          }

          return SingleChildScrollView(
            child: Padding(
              padding: EdgeInsets.only(
                left: 18,
                right: 18,
                top: 18,
                bottom: MediaQuery.of(sheetContext).viewInsets.bottom + 18,
              ),
              child: TextField(
                controller: controller,
                autofocus: true,
                minLines: 1,
                maxLines: 3,
                textInputAction: TextInputAction.done,
                onSubmitted: (_) => submit(),
                style: const TextStyle(color: Color(0xFFE5FFE8), fontSize: 14),
                decoration: InputDecoration(
                  suffixIcon: IconButton(
                    onPressed: submit,
                    icon: const Icon(Icons.check),
                    tooltip: TpodStrings.of(context).save,
                  ),
                  filled: true,
                  fillColor: const Color(0xEE0D1511),
                  enabledBorder: OutlineInputBorder(
                    borderRadius: BorderRadius.circular(6),
                    borderSide: const BorderSide(color: Color(0xFF22543B)),
                  ),
                  focusedBorder: OutlineInputBorder(
                    borderRadius: BorderRadius.circular(6),
                    borderSide: const BorderSide(color: Color(0xFF2BFF9A)),
                  ),
                ),
              ),
            ),
          );
        },
      );

      if (!mounted || updated == null || updated == task.task) return;
      await _editTask(task.id, updated);
    } on PlatformException catch (error) {
      if (mounted) {
        setState(() => _pushConsole('>EDIT ERROR ${error.code}'));
      }
    } finally {
      controller.dispose();
    }
  }
}

class TpodTask {
  const TpodTask({
    required this.id,
    required this.task,
    required this.deadline,
    required this.scheduledAt,
    required this.scheduledHasTime,
    required this.label,
  });

  factory TpodTask.fromMap(Map<String, dynamic> map) {
    return TpodTask(
      id: map['id']?.toString() ?? '',
      task: map['task']?.toString() ?? '',
      deadline: map['deadline']?.toString() ?? '',
      scheduledAt: _asDateTime(map['scheduledAt']),
      scheduledHasTime: map['scheduledHasTime'] == true,
      label: map['label']?.toString() ?? map['task']?.toString() ?? '',
    );
  }

  final String id;
  final String task;
  final String deadline;
  final DateTime? scheduledAt;
  final bool scheduledHasTime;
  final String label;
}

DateTime? _asDateTime(dynamic value) {
  final millis = value is num
      ? value.toInt()
      : int.tryParse(value?.toString() ?? '') ?? 0;
  return millis > 0 ? DateTime.fromMillisecondsSinceEpoch(millis) : null;
}

String _formatCalendarDate(DateTime day) =>
    '${day.year.toString().padLeft(4, '0')}.${day.month.toString().padLeft(2, '0')}.${day.day.toString().padLeft(2, '0')}';

class _BatterySnapshot {
  const _BatterySnapshot({
    required this.vbatMv,
    required this.vinMv,
    required this.fiveVoltMv,
    required this.source,
    required this.mode,
    required this.runtimePercent,
    required this.remainingMinutes,
  });

  factory _BatterySnapshot.fromMap(dynamic raw) {
    if (raw is! Map) return const _BatterySnapshot.empty();
    final map = Map<String, dynamic>.from(raw);
    return _BatterySnapshot(
      vbatMv: _asMapInt(map['vbatMv']),
      vinMv: _asMapInt(map['vinMv']),
      fiveVoltMv: _asMapInt(map['fiveVoltMv']),
      source: map['source']?.toString() ?? 'unknown',
      mode: map['mode']?.toString() ?? 'unknown',
      runtimePercent: _asNullableMapInt(map['runtimePercent'] ?? map['pct']),
      remainingMinutes: _asNullableMapInt(map['remainingMinutes']),
    );
  }

  const _BatterySnapshot.empty()
    : vbatMv = 0,
      vinMv = 0,
      fiveVoltMv = 0,
      source = 'unknown',
      mode = 'unknown',
      runtimePercent = null,
      remainingMinutes = null;

  final int vbatMv;
  final int vinMv;
  final int fiveVoltMv;
  final String source;
  final String mode;
  final int? runtimePercent;
  final int? remainingMinutes;

  bool get hasVoltage => vbatMv > 2500;

  bool get externalPower {
    final lowerMode = mode.toLowerCase();
    final lowerSource = source.toLowerCase();
    return lowerMode == 'charging' ||
        lowerMode == 'usb' ||
        lowerMode == 'full' ||
        lowerSource == 'usb' ||
        lowerSource == '5vin' ||
        lowerSource == '5vinout' ||
        vinMv >= 4300 ||
        fiveVoltMv >= 4300;
  }

  int? get percent {
    if (runtimePercent != null) return runtimePercent;
    if (externalPower) return null;
    if (!hasVoltage) return null;
    const curve = [
      (4200, 100),
      (4100, 96),
      (4050, 93),
      (4000, 88),
      (3950, 80),
      (3900, 68),
      (3850, 55),
      (3800, 35),
      (3750, 22),
      (3700, 12),
      (3650, 6),
      (3600, 3),
      (3500, 1),
      (3300, 0),
    ];
    if (vbatMv >= curve.first.$1) return 100;
    if (vbatMv <= curve.last.$1) return 0;
    for (var i = 0; i < curve.length - 1; i++) {
      final high = curve[i];
      final low = curve[i + 1];
      if (vbatMv <= high.$1 && vbatMv >= low.$1) {
        final ratio = (vbatMv - low.$1) / (high.$1 - low.$1);
        return (low.$2 + (high.$2 - low.$2) * ratio)
            .round()
            .clamp(0, 100)
            .toInt();
      }
    }
    return null;
  }

  String get label {
    final pct = percent;
    final pctText = pct == null ? '--' : '$pct%';
    final minutes = remainingMinutes;
    final timeText = minutes == null
        ? null
        : minutes >= 60
        ? '${minutes ~/ 60}h${(minutes % 60).toString().padLeft(2, '0')}'
        : '${minutes}m';
    final runtimeText = timeText == null ? '' : ' ≈$timeText';
    return '$pctText$runtimeText';
  }

  String get badgeLabel {
    final pct = percent;
    if (externalPower) return pct == null ? 'CHG' : 'CHG $pct%';
    return pct == null ? '--' : '$pct%';
  }
}

int _asMapInt(dynamic value) {
  if (value is int) return value;
  if (value is num) return value.round();
  return int.tryParse(value?.toString() ?? '') ?? 0;
}

int? _asNullableMapInt(dynamic value) {
  if (value == null) return null;
  if (value is int) return value;
  if (value is num) return value.round();
  return int.tryParse(value.toString());
}

enum _FaceMode { idle, listening, thinking, search, talk, write, cancel, error }

class _CompactIconButton extends StatelessWidget {
  const _CompactIconButton({
    required this.onPressed,
    required this.icon,
    required this.tooltip,
    this.color,
    this.disabledColor,
    this.size = 38,
    this.iconSize = 21,
  });

  final VoidCallback? onPressed;
  final Widget icon;
  final String tooltip;
  final Color? color;
  final Color? disabledColor;
  final double size;
  final double iconSize;

  @override
  Widget build(BuildContext context) {
    return IconButton(
      onPressed: onPressed,
      icon: icon,
      tooltip: tooltip,
      color: color,
      disabledColor: disabledColor,
      iconSize: iconSize,
      visualDensity: VisualDensity.compact,
      padding: EdgeInsets.zero,
      constraints: BoxConstraints.tightFor(width: size, height: size),
    );
  }
}

class _Header extends StatelessWidget {
  const _Header({
    required this.connected,
    required this.status,
    required this.llmStatus,
    required this.ticker,
    required this.faceMode,
    required this.battery,
    required this.lastSyncAt,
    required this.onReconnect,
    required this.onResetLcd,
    required this.onCalendar,
    required this.onPair,
    required this.languageCode,
    required this.onLanguageChanged,
  });

  final bool connected;
  final String status;
  final String llmStatus;
  final Animation<double> ticker;
  final _FaceMode faceMode;
  final _BatterySnapshot? battery;
  final DateTime? lastSyncAt;
  final VoidCallback onReconnect;
  final VoidCallback onResetLcd;
  final VoidCallback onCalendar;
  final VoidCallback onPair;
  final String languageCode;
  final VoidCallback onLanguageChanged;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    return Padding(
      padding: const EdgeInsets.fromLTRB(14, 10, 10, 6),
      child: Row(
        children: [
          _TpodFace(ticker: ticker, connected: connected, mode: faceMode),
          const SizedBox(width: 12),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Row(
                  children: [
                    const Flexible(
                      child: Text(
                        'TPOD',
                        maxLines: 1,
                        overflow: TextOverflow.ellipsis,
                        style: TextStyle(
                          color: Color(0xFFE5FFE8),
                          fontSize: 22,
                          fontWeight: FontWeight.w800,
                          letterSpacing: 0,
                        ),
                      ),
                    ),
                    if (battery != null) ...[
                      const SizedBox(width: 8),
                      Flexible(child: _BatteryBadge(battery: battery!)),
                    ],
                  ],
                ),
                Row(
                  children: [
                    Expanded(
                      child: Text(
                        '${connected ? strings.linked : strings.scanning}  ${strings.statusLabel(status)}',
                        overflow: TextOverflow.ellipsis,
                        style: const TextStyle(
                          color: Color(0xFF7CFFB7),
                          fontSize: 12,
                        ),
                      ),
                    ),
                    const SizedBox(width: 8),
                    Text(
                      _formatSyncTime(lastSyncAt, strings.sync),
                      maxLines: 1,
                      style: TextStyle(
                        color: lastSyncAt == null
                            ? const Color(0xFF476355)
                            : const Color(0xFFFFB84D),
                        fontSize: 10,
                        fontWeight: FontWeight.w800,
                      ),
                    ),
                  ],
                ),
              ],
            ),
          ),
          _CompactIconButton(
            onPressed: onLanguageChanged,
            color: const Color(0xFFE5FFE8),
            icon: Text(
              languageCode == 'ja' ? 'EN' : '日',
              style: const TextStyle(
                color: Color(0xFFE5FFE8),
                fontSize: 12,
                fontWeight: FontWeight.w900,
              ),
            ),
            tooltip: languageCode == 'ja'
                ? strings.switchToEnglish
                : strings.switchToJapanese,
            size: 34,
          ),
          _CompactIconButton(
            onPressed: onCalendar,
            color: const Color(0xFFFFB84D),
            icon: const Icon(Icons.calendar_month),
            tooltip: strings.calendar,
          ),
          _CompactIconButton(
            onPressed: connected ? onResetLcd : null,
            color: const Color(0xFFFF8A78),
            disabledColor: const Color(0xFF315044),
            icon: const Icon(Icons.restart_alt),
            tooltip: strings.displayRedraw,
          ),
          _CompactIconButton(
            onPressed: onPair,
            color: const Color(0xFF91D6FF),
            icon: const Icon(Icons.qr_code_scanner),
            tooltip: strings.pairTpod,
          ),
          _CompactIconButton(
            onPressed: onReconnect,
            color: const Color(0xFF2BFF9A),
            icon: const Icon(Icons.bluetooth_searching),
            tooltip: strings.reconnect,
          ),
        ],
      ),
    );
  }
}

class _BatteryBadge extends StatelessWidget {
  const _BatteryBadge({required this.battery});

  final _BatterySnapshot battery;

  @override
  Widget build(BuildContext context) {
    final external = battery.externalPower;
    final color = external ? const Color(0xFFFFB84D) : const Color(0xFF2BFF9A);
    return Container(
      constraints: const BoxConstraints(minWidth: 58),
      padding: const EdgeInsets.symmetric(horizontal: 7, vertical: 3),
      decoration: BoxDecoration(
        color: const Color(0xAA0B120E),
        border: Border.all(color: color.withValues(alpha: 0.75)),
        borderRadius: BorderRadius.circular(5),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          if (external) ...[
            Icon(Icons.power, size: 12, color: color),
            const SizedBox(width: 3),
          ],
          Text(
            battery.badgeLabel,
            textAlign: TextAlign.center,
            maxLines: 1,
            overflow: TextOverflow.ellipsis,
            style: TextStyle(
              color: color,
              fontSize: 10,
              fontWeight: FontWeight.w800,
              letterSpacing: 0,
            ),
          ),
        ],
      ),
    );
  }
}

class _ConfirmPanel extends StatelessWidget {
  const _ConfirmPanel({
    required this.remainingMs,
    required this.transcript,
    required this.onCancel,
  });

  final int remainingMs;
  final String transcript;
  final VoidCallback onCancel;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    final progress = (remainingMs / 5000).clamp(0.0, 1.0);
    return Container(
      decoration: BoxDecoration(
        color: const Color(0xFF171507),
        border: Border.all(color: const Color(0xFFFFB84D)),
        borderRadius: BorderRadius.circular(6),
      ),
      padding: const EdgeInsets.all(12),
      child: Row(
        children: [
          SizedBox(
            width: 42,
            height: 42,
            child: Stack(
              fit: StackFit.expand,
              children: [
                CircularProgressIndicator(
                  value: progress,
                  strokeWidth: 4,
                  backgroundColor: const Color(0xFF3B3420),
                  valueColor: const AlwaysStoppedAnimation(Color(0xFFFFB84D)),
                ),
                Center(
                  child: Text(
                    '${(remainingMs / 1000).ceil()}',
                    style: const TextStyle(
                      color: Color(0xFFFFE1A3),
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(width: 12),
          Expanded(
            child: Text(
              transcript,
              maxLines: 2,
              overflow: TextOverflow.ellipsis,
              style: const TextStyle(color: Color(0xFFFFE1A3), fontSize: 13),
            ),
          ),
          IconButton(
            onPressed: onCancel,
            icon: const Icon(Icons.close),
            color: const Color(0xFFFFB84D),
            tooltip: strings.cancel,
          ),
        ],
      ),
    );
  }
}

class _TaskList extends StatelessWidget {
  const _TaskList({
    required this.tasks,
    required this.disabled,
    required this.onDelete,
    required this.onEdit,
  });

  final List<TpodTask> tasks;
  final bool disabled;
  final ValueChanged<String> onDelete;
  final ValueChanged<TpodTask> onEdit;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    if (tasks.isEmpty) {
      return Center(
        child: Text(
          strings.taskBufferEmpty,
          style: const TextStyle(color: Color(0xFF476355), fontSize: 13),
        ),
      );
    }
    return ListView.separated(
      padding: const EdgeInsets.only(top: 2, bottom: 4),
      itemCount: tasks.length,
      separatorBuilder: (context, index) => const SizedBox(height: 3),
      itemBuilder: (context, index) {
        final task = tasks[index];
        const color = Color(0xFF2BFF9A);
        final scheduleLabel = _taskScheduleLabel(task);
        return Dismissible(
          key: ValueKey(task.id),
          direction: disabled
              ? DismissDirection.none
              : DismissDirection.endToStart,
          confirmDismiss: (_) async {
            onDelete(task.id);
            return false;
          },
          background: Container(
            alignment: Alignment.centerRight,
            padding: const EdgeInsets.only(right: 18),
            decoration: BoxDecoration(
              color: const Color(0xFF33120F),
              border: Border.all(color: const Color(0xFFFF8A78)),
              borderRadius: BorderRadius.circular(6),
            ),
            child: const Icon(Icons.delete_outline, color: Color(0xFFFF8A78)),
          ),
          child: GestureDetector(
            behavior: HitTestBehavior.opaque,
            onTap: disabled ? null : () => onEdit(task),
            onLongPress: disabled ? null : () => onEdit(task),
            child: Container(
              decoration: BoxDecoration(
                border: Border.all(color: color.withValues(alpha: 0.55)),
                color: const Color(0xA00D1511),
                borderRadius: BorderRadius.circular(5),
              ),
              padding: const EdgeInsets.fromLTRB(8, 4, 1, 4),
              child: Row(
                children: [
                  Container(
                    width: 3,
                    height: 18,
                    decoration: BoxDecoration(
                      color: color,
                      borderRadius: BorderRadius.circular(2),
                    ),
                  ),
                  const SizedBox(width: 7),
                  Expanded(
                    child: Text(
                      task.task,
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: const TextStyle(
                        color: Color(0xFFE5FFE8),
                        fontSize: 13,
                        height: 1.12,
                      ),
                    ),
                  ),
                  if (scheduleLabel != null) ...[
                    const SizedBox(width: 6),
                    SizedBox(
                      width: 82,
                      child: Text(
                        scheduleLabel,
                        textAlign: TextAlign.right,
                        maxLines: 1,
                        overflow: TextOverflow.ellipsis,
                        style: const TextStyle(
                          color: Color(0xFFFFC45A),
                          fontSize: 10,
                          fontWeight: FontWeight.w800,
                        ),
                      ),
                    ),
                  ],
                  _CompactIconButton(
                    onPressed: disabled ? null : () => onDelete(task.id),
                    icon: const Icon(Icons.delete_outline),
                    color: disabled
                        ? const Color(0xFF354039)
                        : const Color(0xFFFF8A78),
                    tooltip: strings.delete,
                    size: 28,
                    iconSize: 17,
                  ),
                ],
              ),
            ),
          ),
        );
      },
    );
  }
}

class _CalendarPanel extends StatelessWidget {
  const _CalendarPanel({
    required this.month,
    required this.selectedDay,
    required this.tasks,
    required this.onMonthChanged,
    required this.onDaySelected,
    required this.onAddTask,
    required this.onEditTask,
  });

  final DateTime month;
  final DateTime selectedDay;
  final List<TpodTask> tasks;
  final ValueChanged<int> onMonthChanged;
  final ValueChanged<DateTime> onDaySelected;
  final VoidCallback onAddTask;
  final ValueChanged<TpodTask> onEditTask;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    final firstDay = DateTime(month.year, month.month, 1);
    final leadingDays = firstDay.weekday % 7;
    final dayCount = DateTime(month.year, month.month + 1, 0).day;
    final gridCount = leadingDays + dayCount;
    final rows = (gridCount / 7).ceil();
    final selectedTasks =
        tasks
            .where(
              (task) =>
                  task.scheduledAt != null &&
                  DateUtils.isSameDay(task.scheduledAt, selectedDay),
            )
            .toList()
          ..sort((a, b) => a.scheduledAt!.compareTo(b.scheduledAt!));

    return LayoutBuilder(
      builder: (context, constraints) => SingleChildScrollView(
        child: ConstrainedBox(
          constraints: BoxConstraints(minHeight: constraints.maxHeight),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              Row(
                children: [
                  IconButton(
                    onPressed: () => onMonthChanged(-1),
                    icon: const Icon(Icons.chevron_left),
                    color: const Color(0xFF2BFF9A),
                    tooltip: strings.previousMonth,
                  ),
                  Expanded(
                    child: Text(
                      '${month.year}.${month.month.toString().padLeft(2, '0')}',
                      textAlign: TextAlign.center,
                      style: const TextStyle(
                        color: Color(0xFFE5FFE8),
                        fontSize: 17,
                        fontWeight: FontWeight.w800,
                      ),
                    ),
                  ),
                  IconButton(
                    onPressed: () => onMonthChanged(1),
                    icon: const Icon(Icons.chevron_right),
                    color: const Color(0xFF2BFF9A),
                    tooltip: strings.nextMonth,
                  ),
                ],
              ),
              const SizedBox(height: 2),
              Row(
                children: [
                  _WeekdayLabel(strings.weekdays[0], const Color(0xFFFF8A78)),
                  _WeekdayLabel(strings.weekdays[1], const Color(0xFF789382)),
                  _WeekdayLabel(strings.weekdays[2], const Color(0xFF789382)),
                  _WeekdayLabel(strings.weekdays[3], const Color(0xFF789382)),
                  _WeekdayLabel(strings.weekdays[4], const Color(0xFF789382)),
                  _WeekdayLabel(strings.weekdays[5], const Color(0xFF789382)),
                  _WeekdayLabel(strings.weekdays[6], const Color(0xFF91D6FF)),
                ],
              ),
              const SizedBox(height: 5),
              SizedBox(
                height: rows * 52.0,
                child: GridView.builder(
                  physics: const NeverScrollableScrollPhysics(),
                  itemCount: rows * 7,
                  gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
                    crossAxisCount: 7,
                    mainAxisExtent: 48,
                    mainAxisSpacing: 4,
                    crossAxisSpacing: 4,
                  ),
                  itemBuilder: (context, index) {
                    final dayNumber = index - leadingDays + 1;
                    if (dayNumber < 1 || dayNumber > dayCount) {
                      return const SizedBox.shrink();
                    }
                    final day = DateTime(month.year, month.month, dayNumber);
                    final dayTasks = tasks
                        .where(
                          (task) =>
                              task.scheduledAt != null &&
                              DateUtils.isSameDay(task.scheduledAt, day),
                        )
                        .toList();
                    final selected = DateUtils.isSameDay(day, selectedDay);
                    final today = DateUtils.isSameDay(day, DateTime.now());
                    return Material(
                      color: selected
                          ? const Color(0xFF173523)
                          : const Color(0x8A0B120E),
                      shape: RoundedRectangleBorder(
                        side: BorderSide(
                          color: selected
                              ? const Color(0xFF2BFF9A)
                              : today
                              ? const Color(0xAAFFB84D)
                              : const Color(0xFF1A3F2B),
                        ),
                        borderRadius: BorderRadius.circular(4),
                      ),
                      child: InkWell(
                        onTap: () => onDaySelected(day),
                        borderRadius: BorderRadius.circular(4),
                        child: Padding(
                          padding: const EdgeInsets.fromLTRB(3, 3, 3, 2),
                          child: Column(
                            crossAxisAlignment: CrossAxisAlignment.start,
                            children: [
                              Text(
                                '$dayNumber',
                                style: TextStyle(
                                  color: selected
                                      ? const Color(0xFFE5FFE8)
                                      : const Color(0xFF83A48E),
                                  fontSize: 10,
                                  fontWeight: selected
                                      ? FontWeight.w800
                                      : FontWeight.w500,
                                ),
                              ),
                              const Spacer(),
                              Wrap(
                                spacing: 2,
                                runSpacing: 2,
                                children: dayTasks
                                    .take(4)
                                    .map(_taskDot)
                                    .toList(),
                              ),
                            ],
                          ),
                        ),
                      ),
                    );
                  },
                ),
              ),
              const SizedBox(height: 8),
              Container(height: 1, color: const Color(0xFF1A3F2B)),
              Row(
                children: [
                  Expanded(
                    child: Text(
                      _formatCalendarDate(selectedDay),
                      style: const TextStyle(
                        color: Color(0xFF9DC5AA),
                        fontSize: 12,
                        fontWeight: FontWeight.w800,
                      ),
                    ),
                  ),
                  IconButton(
                    onPressed: onAddTask,
                    icon: const Icon(Icons.add_circle_outline),
                    color: const Color(0xFFFFB84D),
                    tooltip: strings.addScheduledTask,
                  ),
                ],
              ),
              selectedTasks.isEmpty
                  ? SizedBox(
                      height: 88,
                      child: Center(
                        child: Text(
                          strings.noTasksOnDate,
                          style: const TextStyle(
                            color: Color(0xFF476355),
                            fontSize: 12,
                          ),
                        ),
                      ),
                    )
                  : ListView.separated(
                      shrinkWrap: true,
                      physics: const NeverScrollableScrollPhysics(),
                      padding: const EdgeInsets.only(top: 2, bottom: 4),
                      itemCount: selectedTasks.length,
                      separatorBuilder: (context, index) =>
                          const SizedBox(height: 4),
                      itemBuilder: (context, index) {
                        final task = selectedTasks[index];
                        const color = Color(0xFF2BFF9A);
                        final time = task.scheduledHasTime
                            ? '${task.scheduledAt!.hour.toString().padLeft(2, '0')}:${task.scheduledAt!.minute.toString().padLeft(2, '0')}'
                            : strings.allDay;
                        return GestureDetector(
                          behavior: HitTestBehavior.opaque,
                          onTap: () => onEditTask(task),
                          onLongPress: () => onEditTask(task),
                          child: Container(
                            decoration: BoxDecoration(
                              color: const Color(0xA00D1511),
                              border: Border.all(
                                color: color.withValues(alpha: 0.58),
                              ),
                              borderRadius: BorderRadius.circular(6),
                            ),
                            padding: const EdgeInsets.symmetric(
                              horizontal: 8,
                              vertical: 5,
                            ),
                            child: Row(
                              children: [
                                Text(
                                  time,
                                  style: TextStyle(
                                    color: color,
                                    fontSize: 11,
                                    fontWeight: FontWeight.w800,
                                  ),
                                ),
                                const SizedBox(width: 10),
                                Expanded(
                                  child: Text(
                                    task.task,
                                    maxLines: 1,
                                    overflow: TextOverflow.ellipsis,
                                    style: const TextStyle(
                                      color: Color(0xFFE5FFE8),
                                      fontSize: 13,
                                    ),
                                  ),
                                ),
                              ],
                            ),
                          ),
                        );
                      },
                    ),
            ],
          ),
        ),
      ),
    );
  }

  Widget _taskDot(TpodTask task) {
    return Container(
      width: 5,
      height: 5,
      decoration: BoxDecoration(
        color: const Color(0xFF2BFF9A),
        shape: BoxShape.circle,
      ),
    );
  }
}

class _WeekdayLabel extends StatelessWidget {
  const _WeekdayLabel(this.label, this.color);

  final String label;
  final Color color;

  @override
  Widget build(BuildContext context) {
    return Expanded(
      child: Text(
        label,
        textAlign: TextAlign.center,
        style: TextStyle(
          color: color,
          fontSize: 9,
          fontWeight: FontWeight.w800,
        ),
      ),
    );
  }
}

class _TpodPairScanner extends StatefulWidget {
  const _TpodPairScanner({required this.onCode});

  final Future<bool> Function(String payload) onCode;

  @override
  State<_TpodPairScanner> createState() => _TpodPairScannerState();
}

class _TpodPairScannerState extends State<_TpodPairScanner> {
  bool _submitting = false;
  String? _error;

  Future<void> _onDetect(BarcodeCapture capture) async {
    if (_submitting) return;
    final payload = capture.barcodes
        .map((barcode) => barcode.rawValue)
        .whereType<String>()
        .firstWhere((value) => value.startsWith('TPODPAIR|'), orElse: () => '');
    if (payload.isEmpty) {
      setState(() => _error = 'invalid');
      return;
    }
    setState(() {
      _submitting = true;
      _error = null;
    });
    final paired = await widget.onCode(payload);
    if (!mounted) return;
    if (paired) {
      Navigator.of(context).pop(true);
      return;
    }
    setState(() {
      _submitting = false;
      _error = 'failed';
    });
  }

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    final errorMessage = switch (_error) {
      'invalid' => strings.invalidTpodQr,
      'failed' => strings.pairingFailed,
      _ => null,
    };
    return Scaffold(
      backgroundColor: Colors.black,
      body: SafeArea(
        child: Stack(
          fit: StackFit.expand,
          children: [
            MobileScanner(onDetect: _onDetect),
            IgnorePointer(
              child: Center(
                child: Container(
                  width: 236,
                  height: 236,
                  decoration: BoxDecoration(
                    border: Border.all(
                      color: const Color(0xFF2BFF9A),
                      width: 2,
                    ),
                    borderRadius: BorderRadius.circular(6),
                  ),
                ),
              ),
            ),
            Positioned(
              top: 8,
              left: 8,
              child: IconButton(
                onPressed: () => Navigator.of(context).pop(false),
                icon: const Icon(Icons.close),
                color: const Color(0xFFE5FFE8),
                tooltip: strings.closeScanner,
              ),
            ),
            Positioned(
              top: 20,
              left: 64,
              right: 24,
              child: Text(
                _submitting ? strings.pairing : strings.pairTitle,
                textAlign: TextAlign.center,
                style: const TextStyle(
                  color: Color(0xFFE5FFE8),
                  fontSize: 15,
                  fontWeight: FontWeight.w800,
                ),
              ),
            ),
            if (errorMessage != null)
              Positioned(
                left: 24,
                right: 24,
                bottom: 36,
                child: Text(
                  errorMessage,
                  textAlign: TextAlign.center,
                  style: const TextStyle(
                    color: Color(0xFFFF8A78),
                    fontSize: 12,
                    fontWeight: FontWeight.w800,
                  ),
                ),
              ),
          ],
        ),
      ),
    );
  }
}

String _formatSyncTime(DateTime? value, String syncLabel) {
  if (value == null) return '$syncLabel --:--';
  final now = DateTime.now();
  final hh = value.hour.toString().padLeft(2, '0');
  final mm = value.minute.toString().padLeft(2, '0');
  if (DateUtils.isSameDay(value, now)) {
    return '$syncLabel $hh:$mm';
  }
  final month = value.month.toString().padLeft(2, '0');
  final day = value.day.toString().padLeft(2, '0');
  return '$syncLabel $month/$day $hh:$mm';
}

String? _taskScheduleLabel(TpodTask task) {
  final scheduledAt = task.scheduledAt;
  if (scheduledAt == null) {
    return task.deadline.isBlank ? null : task.deadline;
  }
  final date =
      '${scheduledAt.month.toString().padLeft(2, '0')}/${scheduledAt.day.toString().padLeft(2, '0')}';
  if (!task.scheduledHasTime) return date;
  final time =
      '${scheduledAt.hour.toString().padLeft(2, '0')}:${scheduledAt.minute.toString().padLeft(2, '0')}';
  return '$date/$time';
}

class _CalendarTaskDraft {
  const _CalendarTaskDraft({required this.task, required this.scheduledAt});

  final String task;
  final DateTime scheduledAt;
}

class _CalendarTaskSheet extends StatefulWidget {
  const _CalendarTaskSheet({required this.initialDay});

  final DateTime initialDay;

  @override
  State<_CalendarTaskSheet> createState() => _CalendarTaskSheetState();
}

class _CalendarTaskSheetState extends State<_CalendarTaskSheet> {
  late DateTime _selectedDay;
  late TimeOfDay _selectedTime;
  late final TextEditingController _taskController;

  @override
  void initState() {
    super.initState();
    _selectedDay = DateUtils.dateOnly(widget.initialDay);
    _selectedTime = TimeOfDay.now();
    _taskController = TextEditingController();
  }

  @override
  void dispose() {
    _taskController.dispose();
    super.dispose();
  }

  void _submit() {
    final task = _taskController.text.trim();
    if (task.isEmpty) return;
    Navigator.of(context).pop(
      _CalendarTaskDraft(
        task: task,
        scheduledAt: DateTime(
          _selectedDay.year,
          _selectedDay.month,
          _selectedDay.day,
          _selectedTime.hour,
          _selectedTime.minute,
        ),
      ),
    );
  }

  Future<void> _pickDate() async {
    final picked = await showDatePicker(
      context: context,
      initialDate: _selectedDay,
      firstDate: DateTime(2024),
      lastDate: DateTime(2100),
    );
    if (!mounted || picked == null) return;
    setState(() => _selectedDay = DateUtils.dateOnly(picked));
  }

  Future<void> _pickTime() async {
    final picked = await showTimePicker(
      context: context,
      initialTime: _selectedTime,
    );
    if (!mounted || picked == null) return;
    setState(() => _selectedTime = picked);
  }

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    return SafeArea(
      top: false,
      child: SingleChildScrollView(
        child: Padding(
          padding: EdgeInsets.fromLTRB(
            18,
            18,
            18,
            MediaQuery.of(context).viewInsets.bottom + 18,
          ),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              Row(
                children: [
                  _CompactIconButton(
                    onPressed: _pickDate,
                    icon: const Icon(Icons.calendar_today),
                    color: const Color(0xFF2BFF9A),
                    tooltip: strings.date,
                  ),
                  Expanded(
                    child: Text(
                      _formatCalendarDate(_selectedDay),
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      textAlign: TextAlign.center,
                      style: const TextStyle(color: Color(0xFFE5FFE8)),
                    ),
                  ),
                  _CompactIconButton(
                    onPressed: _submit,
                    icon: const Icon(Icons.check),
                    color: const Color(0xFF2BFF9A),
                    tooltip: strings.addTask,
                  ),
                ],
              ),
              const SizedBox(height: 6),
              Row(
                children: [
                  _CompactIconButton(
                    onPressed: _pickTime,
                    icon: const Icon(Icons.schedule),
                    color: const Color(0xFFFFB84D),
                    tooltip: strings.time,
                  ),
                  Expanded(
                    child: Text(
                      _selectedTime.format(context),
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: const TextStyle(color: Color(0xFFFFE1A3)),
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 10),
              _CommandInput(
                controller: _taskController,
                enabled: true,
                autofocus: true,
                onSubmit: _submit,
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class _CommandInput extends StatelessWidget {
  const _CommandInput({
    required this.controller,
    required this.enabled,
    required this.onSubmit,
    this.autofocus = false,
  });

  final TextEditingController controller;
  final bool enabled;
  final VoidCallback onSubmit;
  final bool autofocus;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    return TextField(
      controller: controller,
      enabled: enabled,
      autofocus: autofocus,
      minLines: 1,
      maxLines: 2,
      textInputAction: TextInputAction.send,
      onSubmitted: (_) => onSubmit(),
      style: const TextStyle(color: Color(0xFFE5FFE8), fontSize: 14),
      decoration: InputDecoration(
        hintText: strings.taskSearchMemo,
        hintStyle: const TextStyle(color: Color(0xFF4A6557), fontSize: 12),
        suffixIcon: IconButton(
          onPressed: enabled ? onSubmit : null,
          icon: const Icon(Icons.send),
          tooltip: strings.send,
        ),
        filled: true,
        fillColor: const Color(0xEE0D1511),
        enabledBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(6),
          borderSide: const BorderSide(color: Color(0xFF22543B)),
        ),
        focusedBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(6),
          borderSide: const BorderSide(color: Color(0xFF2BFF9A)),
        ),
        disabledBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(6),
          borderSide: const BorderSide(color: Color(0xFF26352D)),
        ),
      ),
    );
  }
}

class _ChatComposer extends StatelessWidget {
  const _ChatComposer({
    required this.controller,
    required this.focusNode,
    required this.enabled,
    required this.recording,
    required this.onSubmit,
    required this.onVoice,
  });

  final TextEditingController controller;
  final FocusNode focusNode;
  final bool enabled;
  final bool recording;
  final VoidCallback onSubmit;
  final VoidCallback onVoice;

  @override
  Widget build(BuildContext context) {
    final strings = TpodStrings.of(context);
    return AnimatedBuilder(
      animation: Listenable.merge([controller, focusNode]),
      builder: (context, _) {
        final hasText = controller.text.trim().isNotEmpty;
        final writing = focusNode.hasFocus || hasText;
        final showSend = writing && !recording;
        return DecoratedBox(
          decoration: BoxDecoration(
            color: const Color(0xF20A100D),
            border: Border.all(color: const Color(0xFF173425)),
            borderRadius: BorderRadius.circular(8),
          ),
          child: Padding(
            padding: const EdgeInsets.fromLTRB(8, 7, 8, 7),
            child: Row(
              crossAxisAlignment: CrossAxisAlignment.end,
              children: [
                Expanded(
                  child: TextField(
                    controller: controller,
                    focusNode: focusNode,
                    enabled: enabled && !recording,
                    minLines: 1,
                    maxLines: 4,
                    textInputAction: TextInputAction.send,
                    onSubmitted: (_) {
                      if (enabled && hasText) onSubmit();
                    },
                    style: const TextStyle(
                      color: Color(0xFF101611),
                      fontSize: 16,
                      height: 1.25,
                    ),
                    decoration: InputDecoration(
                      isDense: true,
                      hintText: strings.taskMemo,
                      hintStyle: const TextStyle(
                        color: Color(0xFF5D7468),
                        fontSize: 14,
                      ),
                      filled: true,
                      fillColor: const Color(0xFFEFF5F0),
                      contentPadding: const EdgeInsets.fromLTRB(14, 10, 14, 10),
                      enabledBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(22),
                        borderSide: const BorderSide(color: Color(0xFFEFF5F0)),
                      ),
                      focusedBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(22),
                        borderSide: const BorderSide(color: Color(0xFF9AF7BA)),
                      ),
                      disabledBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(22),
                        borderSide: const BorderSide(color: Color(0xFF25382F)),
                      ),
                    ),
                  ),
                ),
                const SizedBox(width: 8),
                _ComposerActionButton(
                  icon: showSend
                      ? Icons.send_rounded
                      : recording
                      ? Icons.stop_rounded
                      : Icons.mic_none_rounded,
                  color: showSend
                      ? const Color(0xFF4F72FF)
                      : recording
                      ? const Color(0xFFFF7A45)
                      : const Color(0xFF2BFF9A),
                  enabled: enabled && (showSend ? hasText : true),
                  tooltip: showSend
                      ? strings.send
                      : recording
                      ? strings.stop
                      : strings.record,
                  onPressed: showSend ? onSubmit : onVoice,
                ),
              ],
            ),
          ),
        );
      },
    );
  }
}

class _ComposerActionButton extends StatelessWidget {
  const _ComposerActionButton({
    required this.icon,
    required this.color,
    required this.enabled,
    required this.tooltip,
    required this.onPressed,
  });

  final IconData icon;
  final Color color;
  final bool enabled;
  final String tooltip;
  final VoidCallback onPressed;

  @override
  Widget build(BuildContext context) {
    return Tooltip(
      message: tooltip,
      child: SizedBox(
        width: 46,
        height: 46,
        child: IconButton(
          onPressed: enabled ? onPressed : null,
          icon: Icon(icon, size: 28),
          color: color,
          disabledColor: const Color(0xFF3B4A42),
          style: IconButton.styleFrom(
            backgroundColor: const Color(0xFF111A14),
            shape: const CircleBorder(),
            side: BorderSide(
              color: enabled ? color : const Color(0xFF2B382F),
              width: 1.5,
            ),
          ),
        ),
      ),
    );
  }
}

class _ScanlineBackdrop extends StatelessWidget {
  const _ScanlineBackdrop();

  @override
  Widget build(BuildContext context) {
    return CustomPaint(painter: _ScanlinePainter());
  }
}

class _TpodFace extends StatelessWidget {
  const _TpodFace({
    required this.ticker,
    required this.connected,
    required this.mode,
  });

  final Animation<double> ticker;
  final bool connected;
  final _FaceMode mode;

  @override
  Widget build(BuildContext context) {
    return SizedBox(
      width: 68,
      height: 48,
      child: AnimatedBuilder(
        animation: ticker,
        builder: (context, child) => CustomPaint(
          painter: _TpodFacePainter(
            mode: mode,
            phase: ticker.value,
            color: connected
                ? const Color(0xFF2BFF9A)
                : const Color(0xFF53615A),
          ),
        ),
      ),
    );
  }
}

class _TpodFacePainter extends CustomPainter {
  _TpodFacePainter({
    required this.mode,
    required this.phase,
    required this.color,
  });

  final _FaceMode mode;
  final double phase;
  final Color color;

  static const _gridW = 20;
  static const _gridH = 14;

  @override
  void paint(Canvas canvas, Size size) {
    final cell = math.min(size.width / _gridW, size.height / _gridH);
    final dx = (size.width - cell * _gridW) / 2;
    final dy = (size.height - cell * _gridH) / 2;
    final paint = Paint()..color = color;
    canvas.drawRect(
      Rect.fromLTWH(dx, dy, cell * _gridW, cell * _gridH),
      Paint()..color = const Color(0x66070F0B),
    );

    final frame = (phase * 12).floor();
    switch (mode) {
      case _FaceMode.idle:
        _eyes(canvas, paint, dx, dy, cell, blink: frame >= 10);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        break;
      case _FaceMode.listening:
        _recordingFace(canvas, paint, dx, dy, cell, frame);
        break;
      case _FaceMode.thinking:
        _eyes(canvas, paint, dx, dy, cell);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        _orbit(canvas, paint, dx, dy, cell, frame);
        break;
      case _FaceMode.search:
        _eyes(canvas, paint, dx, dy, cell);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        _orbit(canvas, paint, dx, dy, cell, frame);
        break;
      case _FaceMode.talk:
        _eyeCaret(canvas, paint, dx, dy, cell, 2, 4);
        _eyeCaret(canvas, paint, dx, dy, cell, 14, 4);
        _mouthOpen(canvas, paint, dx, dy, cell, frame.isEven);
        break;
      case _FaceMode.write:
        _eyeGreater(canvas, paint, dx, dy, cell, 2, 3);
        _eyeLess(canvas, paint, dx, dy, cell, 14, 3);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        final offset = frame % 4;
        _diag(canvas, paint, dx, dy, cell, 15 - offset, 10, 18 - offset, 7);
        break;
      case _FaceMode.cancel:
        _eyeX(canvas, paint, dx, dy, cell, 2, 3);
        _eyeX(canvas, paint, dx, dy, cell, 14, 3);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        break;
      case _FaceMode.error:
        _eyeX(canvas, paint, dx, dy, cell, 2, 3);
        _eyeX(canvas, paint, dx, dy, cell, 14, 3);
        _mouthUnderscore(canvas, paint, dx, dy, cell);
        break;
    }
  }

  void _eyes(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell, {
    bool blink = false,
  }) {
    if (blink) {
      _line(canvas, paint, dx, dy, cell, 2, 6, 5);
      _line(canvas, paint, dx, dy, cell, 14, 18, 5);
      return;
    }
    _eyeRound(canvas, paint, dx, dy, cell, 2, 3);
    _eyeRound(canvas, paint, dx, dy, cell, 14, 3);
  }

  void _eyeRound(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y,
  ) {
    _line(canvas, paint, dx, dy, cell, x + 1, x + 3, y);
    _line(canvas, paint, dx, dy, cell, x + 1, x + 3, y + 4);
    _line(canvas, paint, dx, dy, cell, x, x, y + 1, y + 3);
    _line(canvas, paint, dx, dy, cell, x + 4, x + 4, y + 1, y + 3);
  }

  void _eyeCaret(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y,
  ) {
    _diag(canvas, paint, dx, dy, cell, x, y + 2, x + 2, y);
    _diag(canvas, paint, dx, dy, cell, x + 2, y, x + 4, y + 2);
  }

  void _eyeX(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y,
  ) {
    _diag(canvas, paint, dx, dy, cell, x, y, x + 4, y + 4);
    _diag(canvas, paint, dx, dy, cell, x + 4, y, x, y + 4);
  }

  void _eyeGreater(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y,
  ) {
    _diag(canvas, paint, dx, dy, cell, x, y, x + 4, y + 3);
    _diag(canvas, paint, dx, dy, cell, x, y + 6, x + 4, y + 3);
  }

  void _eyeLess(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y,
  ) {
    _diag(canvas, paint, dx, dy, cell, x + 4, y, x, y + 3);
    _diag(canvas, paint, dx, dy, cell, x + 4, y + 6, x, y + 3);
  }

  void _mouthUnderscore(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
  ) {
    _line(canvas, paint, dx, dy, cell, 8, 11, 10);
  }

  void _mouthOpen(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    bool open,
  ) {
    if (!open) {
      _mouthUnderscore(canvas, paint, dx, dy, cell);
      return;
    }
    _line(canvas, paint, dx, dy, cell, 8, 11, 9);
    _line(canvas, paint, dx, dy, cell, 8, 11, 11);
    _dot(canvas, paint, dx, dy, cell, 8, 10);
    _dot(canvas, paint, dx, dy, cell, 11, 10);
  }

  void _recordingFace(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int frame,
  ) {
    _eyeRound(canvas, paint, dx, dy, cell, 5, 3);
    _eyeRound(canvas, paint, dx, dy, cell, 11, 3);
    _mouthUnderscore(canvas, paint, dx, dy, cell);
    final pulse = frame % 4;
    for (final segment in const [
      [4, 4, 2, 2],
      [4, 6, 1, 6],
      [4, 8, 2, 10],
      [16, 4, 18, 2],
      [16, 6, 19, 6],
      [16, 8, 18, 10],
    ]) {
      _diag(
        canvas,
        paint,
        dx,
        dy,
        cell,
        segment[0],
        segment[1],
        segment[2],
        segment[3],
      );
    }
    if (pulse >= 1) {
      for (final segment in const [
        [2, 3, 0, 0],
        [2, 6, 0, 6],
        [2, 9, 0, 13],
        [18, 3, 19, 0],
        [18, 6, 19, 6],
        [18, 9, 19, 13],
      ]) {
        _diag(
          canvas,
          paint,
          dx,
          dy,
          cell,
          segment[0],
          segment[1],
          segment[2],
          segment[3],
        );
      }
    }
    if (pulse >= 3) {
      for (final point in const [
        [0, 3],
        [0, 10],
        [19, 3],
        [19, 10],
      ]) {
        _dot(canvas, paint, dx, dy, cell, point[0], point[1]);
      }
    }
  }

  void _orbit(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int frame,
  ) {
    const points = [
      Offset(9, 0),
      Offset(14, 1),
      Offset(18, 4),
      Offset(19, 8),
      Offset(16, 12),
      Offset(10, 13),
      Offset(4, 12),
      Offset(0, 8),
      Offset(1, 4),
      Offset(4, 1),
    ];
    final head = frame % points.length;
    for (var i = 0; i < 4; i++) {
      final point = points[(head + i) % points.length];
      _dot(
        canvas,
        paint..color = color.withValues(alpha: 1 - i * 0.2),
        dx,
        dy,
        cell,
        point.dx.toInt(),
        point.dy.toInt(),
        scale: 0.62,
      );
    }
    paint.color = color;
  }

  void _diag(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x1,
    int y1,
    int x2,
    int y2,
  ) {
    final steps = math.max((x2 - x1).abs(), (y2 - y1).abs());
    for (var i = 0; i <= steps; i++) {
      final t = steps == 0 ? 0.0 : i / steps;
      final x = (x1 + (x2 - x1) * t).round();
      final y = (y1 + (y2 - y1) * t).round();
      _dot(canvas, paint, dx, dy, cell, x, y);
    }
  }

  void _line(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x1,
    int x2,
    int y, [
    int? y2,
  ]) {
    if (y2 != null) {
      final start = math.min(y, y2);
      final end = math.max(y, y2);
      for (var yy = start; yy <= end; yy++) {
        _dot(canvas, paint, dx, dy, cell, x1, yy);
      }
      return;
    }
    final start = math.min(x1, x2);
    final end = math.max(x1, x2);
    for (var x = start; x <= end; x++) {
      _dot(canvas, paint, dx, dy, cell, x, y);
    }
  }

  void _dot(
    Canvas canvas,
    Paint paint,
    double dx,
    double dy,
    double cell,
    int x,
    int y, {
    double scale = 1,
  }) {
    if (x < 0 || x >= _gridW || y < 0 || y >= _gridH) return;
    final inset = cell * (1 - scale) / 2;
    canvas.drawRect(
      Rect.fromLTWH(
        dx + x * cell + inset,
        dy + y * cell + inset,
        cell * scale,
        cell * scale,
      ),
      paint,
    );
  }

  @override
  bool shouldRepaint(covariant _TpodFacePainter oldDelegate) {
    return oldDelegate.mode != mode ||
        oldDelegate.phase != phase ||
        oldDelegate.color != color;
  }
}

class _ScanlinePainter extends CustomPainter {
  _ScanlinePainter();

  @override
  void paint(Canvas canvas, Size size) {
    final bg = Paint()..color = const Color(0xFF090D0B);
    canvas.drawRect(Offset.zero & size, bg);
    final grid = Paint()
      ..color = const Color(0x2215FF80)
      ..strokeWidth = 1;
    for (var y = 0.0; y < size.height; y += 8) {
      canvas.drawLine(Offset(0, y), Offset(size.width, y), grid);
    }
    final vignette = Paint()
      ..shader = RadialGradient(
        colors: [Colors.transparent, Colors.black.withValues(alpha: 0.46)],
      ).createShader(Offset.zero & size);
    canvas.drawRect(Offset.zero & size, vignette);
  }

  @override
  bool shouldRepaint(covariant _ScanlinePainter oldDelegate) => false;
}

extension _BlankString on String {
  bool get isBlank => trim().isEmpty;
}
