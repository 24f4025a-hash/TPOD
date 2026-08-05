import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:tpod_flutter/main.dart';
import 'package:tpod_flutter/tpod_strings.dart';

void main() {
  test('English product copy does not leak Japanese text', () {
    const strings = TpodStrings('en');
    final copy = <String>[
      strings.linked,
      strings.scanning,
      strings.calendar,
      strings.displayRedraw,
      strings.pairTpod,
      strings.reconnect,
      strings.switchToEnglish,
      strings.switchToJapanese,
      strings.save,
      strings.cancel,
      strings.taskBufferEmpty,
      strings.delete,
      strings.previousMonth,
      strings.nextMonth,
      strings.addScheduledTask,
      strings.noTasksOnDate,
      strings.allDay,
      strings.invalidTpodQr,
      strings.pairingFailed,
      strings.closeScanner,
      strings.pairing,
      strings.pairTitle,
      strings.date,
      strings.addTask,
      strings.time,
      strings.taskSearchMemo,
      strings.taskMemo,
      strings.send,
      strings.stop,
      strings.record,
      strings.sync,
      strings.languageChanged,
      ...strings.weekdays,
      strings.statusLabel('>READY'),
      strings.statusLabel('>ANALYZING'),
    ];
    final japanese = RegExp(r'[ぁ-んァ-ヶ一-龠々ー]');

    expect(copy.where(japanese.hasMatch), isEmpty);
  });

  testWidgets(
    'English dogfood flow restores, submits, and switches languages',
    (tester) async {
      const channel = MethodChannel('tpod/native');
      final calls = <MethodCall>[];
      tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(channel, (
        call,
      ) async {
        calls.add(call);
        switch (call.method) {
          case 'initialize':
            return <String, Object?>{
              'type': 'snapshot',
              'language': 'en',
              'connected': false,
              'status': '>READY',
              'tasks': <Object?>[],
            };
          case 'setLanguage':
            final arguments = Map<String, Object?>.from(call.arguments as Map);
            return <String, Object?>{'language': arguments['language']};
          default:
            return <String, Object?>{'accepted': true};
        }
      });
      addTearDown(
        () => tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
          channel,
          null,
        ),
      );

      await tester.pumpWidget(const TpodApp());
      await tester.pump(const Duration(milliseconds: 100));

      expect(find.text('TASK BUFFER EMPTY'), findsOneWidget);
      expect(find.byTooltip('Switch to Japanese'), findsOneWidget);
      expect(find.text('タスクはありません'), findsNothing);

      await tester.enterText(
        find.byType(TextField).first,
        'Remind me to call Alex tomorrow at 9 AM',
      );
      await tester.pump();
      await tester.tap(find.byTooltip('Send'));
      await tester.pump();

      final submit = calls.lastWhere((call) => call.method == 'submitText');
      expect(
        Map<String, Object?>.from(submit.arguments as Map)['text'],
        'Remind me to call Alex tomorrow at 9 AM',
      );

      await tester.tap(find.byTooltip('Switch to Japanese'));
      await tester.pump(const Duration(milliseconds: 100));
      expect(find.text('タスクはありません'), findsOneWidget);
      expect(find.byTooltip('英語に切り替え'), findsOneWidget);

      await tester.tap(find.byTooltip('英語に切り替え'));
      await tester.pump(const Duration(milliseconds: 100));
      expect(find.text('TASK BUFFER EMPTY'), findsOneWidget);

      final languageCalls = calls.where((call) => call.method == 'setLanguage');
      expect(
        languageCalls.map(
          (call) =>
              Map<String, Object?>.from(call.arguments as Map)['language'],
        ),
        orderedEquals(<String>['ja', 'en']),
      );
    },
  );

  testWidgets(
    'condensed English task uses the established Japanese date format',
    (tester) async {
      const channel = MethodChannel('tpod/native');
      tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(channel, (
        call,
      ) async {
        if (call.method == 'initialize') {
          return <String, Object?>{
            'type': 'snapshot',
            'language': 'en',
            'connected': false,
            'status': '>READY',
            'tasks': <Object?>[
              <String, Object?>{
                'id': 'T0001',
                'task': 'SUBMIT HOMEWORK',
                'deadline': '08/02 17:00',
                'scheduledAt': DateTime(2026, 8, 2, 17).millisecondsSinceEpoch,
                'scheduledHasTime': true,
              },
            ],
          };
        }
        return <String, Object?>{'accepted': true};
      });
      addTearDown(
        () => tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
          channel,
          null,
        ),
      );

      await tester.pumpWidget(const TpodApp());
      await tester.pump(const Duration(milliseconds: 100));

      expect(find.text('SUBMIT HOMEWORK'), findsOneWidget);
      expect(find.text('08/02/17:00'), findsOneWidget);
    },
  );

  testWidgets('charging badge states CHG explicitly', (tester) async {
    const channel = MethodChannel('tpod/native');
    tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(channel, (
      call,
    ) async {
      if (call.method == 'initialize') {
        return <String, Object?>{
          'type': 'snapshot',
          'language': 'en',
          'connected': false,
          'status': '>READY',
          'battery': <String, Object?>{
            'vbatMv': 4150,
            'fiveVoltMv': 5100,
            'mode': 'charging',
            'runtimePercent': 98,
          },
        };
      }
      return <String, Object?>{'accepted': true};
    });
    addTearDown(
      () => tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
        channel,
        null,
      ),
    );

    await tester.pumpWidget(const TpodApp());
    await tester.pump(const Duration(milliseconds: 100));

    expect(find.text('CHG 98%'), findsOneWidget);
  });
}
