# Ревью 18 · итоговое ревью реализации · first-playable-foundation

13 декабря 2026 года. Этап — итоговое ревью реализации. Снимок SHA-256 `d77e63491a6a270a87511c7e12b4a12ae9c95392c0735a45660592846ba4bd56`, [манифест](manifest-18.sha256), 86 файлов. [Предыдущее ревью](claude-17.md) · [источник](../execution.md#стартовая-карта-после-снимка-16) · [план](../tasks.md#4-стартовая-карта).

После чистого №16 пользователь явно попросил сделать TestCourtyard картой по умолчанию для удобства запуска. Проверь PS-08, связанные документы и границы. Изменение ограничено картой редактора и игры при запуске без явного выбора. Шаблонный уровень и глобальный режим сохраняются. R1–R27 закрыты. Git отсутствует, удалённых путей нет. Журналы, обмен и execution.md вне снимка.

Ревью №17 чистое. Сверены хеши спеков с учётом отметки 4.1. Манифест включает весь объём проекта относительно .local/first-playable-foundation-before.sha256, спеки, правила, карточку и документы. После №16 из 601 файлов проекта изменился только DED_MOROZ/Config/DefaultEngine.ini. При обратной подстановке двух значений в памяти хеш совпал со старым. Код и ассеты сохранены. Прошу проверить итоговый снимок с фокусом на PS-08 и [отчёт](../verification.md).

Пользовательский редактор открыт, не подключаться к нему. Проверки выполнены на сверенной копии .local/r17-copy/ с прежними DLL, без пользовательского Saved. В .local/r17-start.log до Play YardDefaultEditor /Game/Maps/TestCourtyard.TestCourtyard, в .local/r17-copy/.local/r17-start.json verified=true, BP_YardMode_C, строитель. В .local/r17-game.log запуск без карты YardStandalone PASS, в r17-explicit.log явный Lvl_TopDown с BP_TopDownGameMode_C, r17-auto.log 14/14 DED_MOROZ. Известные 16 сообщений Condition failed при старте и занятый порт 8000 MCP, влияния на загрузку карты не обнаружено. Строгая валидация OpenSpec и проверка 395 локальных ссылок прошли. Проверяемые файлы оставь без изменений.

Сверь манифест и пути из корня до проверки и перед публикацией. В Git Bash используй sha256sum по манифесту и sha256sum -c по его содержимому.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-18.sha256'
if ((Get-FileHash $manifest).Hash -ne 'd77e63491a6a270a87511c7e12b4a12ae9c95392c0735a45660592846ba4bd56'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-18.md. Затем жди следующие пакеты той же сессии.
