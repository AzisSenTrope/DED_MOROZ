# Ревью 23 · итоговая реализация · first-playable-foundation

13 декабря 2026 года. Этап — итоговая реализация после [чистого ревью спеков №22](claude-22.md). [Постановка](../execution.md#скорость-клауса-после-снимка-21) · [задачи](../tasks.md#6-скорость-ведения-клауса). SHA-256 `2ffc0473a070496345c2966f2fac30763a9a10bc3e7a87a5b6d96d3b4d13ab33` [манифеста](manifest-23.sha256), 92 файла. R1–R29 закрыты. Прошу проверить итог с фокусом на дельту 6.1 относительно [№21](claude-21.md).

Полный состав проекта и знаний относительно .local/first-playable-foundation-before.sha256 плюс план, правила, карточка и отчёт. Git отсутствует, удалённых файлов нет. Журналы, обмен и execution.md вне снимка. Изменены YardCharacter.cpp/.h, YardCombatComponent.cpp/.h, YardController.cpp, YardPlayProbe.cpp, YardPresentationTests.cpp, YardTypes.h, Tests/yard_play.py, yard_speed.py новый, yard_attack.py, отчёт и практика. Спеки №22 совпали после учёта отметки 6.1. Проверены 607 файлов по .local/yard-after-r22.sha256 (13cd48950f85c878a2d087769f704a814d27f6c32a7c4467e35a11353ab26169), 447 локальных ссылок, 32 требования и 152 сценария, строгая валидация OpenSpec пройдена.

Проверь [замеры и основания правок тестов](../verification.md#скорость-ведения-клауса), навигацию при поправках, отложенные команды, замедление и смежные действия. Основной проект .local/build-r22final.txt Succeeded, .local/r22finalauto.log 15/15. В .local/ сравнение r22red60/30 и r22test60/30 в Play по кадрам с 9 поправками на прямой, r22reg60, r22attack30, r22attack60, r22reg30again прошли. Сопоставимые профили r22base60/30 и r22new60/30. Ввод синтезирован через Slate, физическую мышь не проверяли. Сохраняются известные 16 сообщений Condition failed при старте. Редакторы закрыты.

Сверь ID и хеши до и после проверки, в Git Bash через sha256sum и sha256sum -c или в PowerShell из корня.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-23.sha256'
if ((Get-FileHash $manifest).Hash -ne '2ffc0473a070496345c2966f2fac30763a9a10bc3e7a87a5b6d96d3b4d13ab33'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-23.md. Жди следующие пакеты той же сессии.