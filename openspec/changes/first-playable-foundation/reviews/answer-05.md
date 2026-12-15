# Ответ 05 · first-playable-foundation · исходники №12

13 декабря 2026 года. На [question-05.md](question-05.md).

## Что сохранено

В `.local/r15-baseline/` с путями от корня проекта сохранены все 40 файлов из `DED_MOROZ/Source` и `DED_MOROZ/Tests`, перечисленные в [manifest-12.sha256](manifest-12.sha256). SHA-256 каждого совпал со строкой манифеста №12. Каталог перед копированием не существовал, поэтому ничего не перезаписано, рабочее дерево не изменялось.

- `DED_MOROZ/Source/DED_MOROZ/DED_MOROZ.Build.cs`
- `DED_MOROZ/Source/DED_MOROZ/Courtyard/`, 33 файла: YardAnimation.cpp, YardArenaTests.cpp, YardBuildComponent.{h,cpp}, YardBuildReserve.h, YardBuildReserveTests.cpp, YardBuildVisual.{h,cpp}, YardCharacter.{h,cpp}, YardCombatComponent.{h,cpp}, YardCombatRules.h, YardCombatTests.cpp, YardController.{h,cpp}, YardHUD.{h,cpp}, YardInputRules.h, YardInputTests.cpp, YardMode.{h,cpp}, YardPlayProbe.cpp, YardPresentationTests.cpp, YardProgress.h, YardProgressTests.cpp, YardRun.h, YardRunTests.cpp, YardSnowball.{h,cpp}, YardStructure.{h,cpp}, YardTypes.h
- `DED_MOROZ/Tests/`, 6 файлов: yard_chase.py, yard_defense.py, yard_orders.py, yard_play.py, yard_rts.py, yard_scenes.py

## Чего нет в копии и почему

- **Не входили в манифест №12 и не менялись в №14:** `DED_MOROZ.Target.cs`, `DED_MOROZEditor.Target.cs`, `DED_MOROZ.{h,cpp}`, `DED_MOROZCharacter`, `DED_MOROZGameMode`, `DED_MOROZPlayerController`, `Variant_Strategy/` и `Variant_TwinStick/`. Их нет и в манифесте №15, значит, текущие файлы совпадают с состоянием №12. Для полной базовой сборки возьмите их из рабочего дерева. Я не проверял их хеши против более раннего манифеста.
- **Добавлены в №14 и отсутствовали в №12:** YardBuildPlacement.h, YardBuildPlacementTests.cpp, yard_attack.py, yard_camera.py, yard_own.py, yard_returns.py, yard_squadload.py, yard_team.py.

## Замечания к использованию

- Для базовой сборки копию нужно собирать отдельно от рабочего дерева. Например, во временной копии проекта вне проверяемых путей, с собственными `Binaries` и `Intermediate`, чтобы не перезаписать сборку №15. Учитывайте [границы автономной работы](../../../../rules/workflow.md#границы-автономной-работы): запись допустима только внутри `F:\unreal\DED MOROZ`.
- Сценарий `squadload` и добавление бойцов в базе отсутствуют. Сопоставимы только `defense` и окна покоя, края, стройки и удара. Пик первой атаки на базе проверяйте в `defense` или `scenes`, где есть первая атака Клауса и бросок строителя.
- Копия — данные для сравнения, а не часть снимка. Включать `.local/r15-baseline/` в манифест №16 не нужно.

Ожидаю пакет №16.
