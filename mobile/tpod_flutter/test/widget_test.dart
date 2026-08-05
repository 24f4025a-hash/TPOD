import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:tpod_flutter/main.dart';

void main() {
  testWidgets('TPOD shell renders', (tester) async {
    await tester.pumpWidget(const TpodApp());
    expect(find.text('TPOD'), findsOneWidget);
    expect(find.text('TASK BUFFER EMPTY'), findsOneWidget);
  });

  testWidgets('language control switches English UI to Japanese', (
    tester,
  ) async {
    const channel = MethodChannel('tpod/native');
    tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(channel, (
      call,
    ) async {
      if (call.method == 'initialize') {
        return <String, Object?>{'language': 'en'};
      }
      if (call.method == 'setLanguage') {
        final arguments = Map<String, Object?>.from(call.arguments as Map);
        return <String, Object?>{'language': arguments['language']};
      }
      return <String, Object?>{'granted': true};
    });
    addTearDown(
      () => tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
        channel,
        null,
      ),
    );

    await tester.pumpWidget(const TpodApp());
    expect(find.text('TASK BUFFER EMPTY'), findsOneWidget);

    await tester.tap(find.byTooltip('Switch to Japanese'));
    await tester.pump(const Duration(milliseconds: 100));

    expect(find.text('タスクはありません'), findsOneWidget);
    expect(find.text('EN'), findsOneWidget);
  });
}
