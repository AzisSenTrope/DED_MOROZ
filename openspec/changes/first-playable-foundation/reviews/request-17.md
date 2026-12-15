# Ревью 17 · спеки · first-playable-foundation

13 декабря 2026 года. Этап — спеки. Снимок SHA-256 `99f11244e52b6771df26daed3af6e15c93c7614f71142e675f23f46ecbbfcfd6`, [манифест](manifest-17.sha256), 19 файлов. [Предыдущее ревью](claude-16.md) · [источник](../execution.md#стартовая-карта-после-снимка-16) · [план](../tasks.md#4-стартовая-карта).

После чистого №16 пользователь явно попросил сделать TestCourtyard картой по умолчанию для удобства запуска. Проверь PS-08, связанные документы и границы. Изменение ограничено картой редактора и игры при запуске без явного выбора. Шаблонный уровень и глобальный режим сохраняются. R1–R27 закрыты. Git отсутствует, удалённых путей нет. Журналы, обмен и execution.md вне снимка.

Проверены существование обеих карт, текущие значения в DefaultEngine.ini, 390 локальных ссылок, 32 требования и 137 сценариев, openspec validate first-playable-foundation --strict. Пересмотрены proposal, design, play-sessions, tasks и карточка. Приёмка перенесена в 4.3. Конфигурация и код ещё не менялись. Прошу проверить эту небольшую дельту согласованной постановки.

Сверь манифест и пути из корня до проверки и перед публикацией. В Git Bash используй sha256sum по манифесту и sha256sum -c по его содержимому.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-17.sha256'
if ((Get-FileHash $manifest).Hash -ne '99f11244e52b6771df26daed3af6e15c93c7614f71142e675f23f46ecbbfcfd6'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-17.md. Затем жди следующие пакеты той же сессии.
