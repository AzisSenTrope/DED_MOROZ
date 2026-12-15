# Ревью 21 · итоговая реализация · first-playable-foundation

13 декабря 2026 года. Этап — итоговая реализация после [чистого ревью спеков №20](claude-20.md), [постановка](../execution.md#возобновление-после-снимка-18), [задачи](../tasks.md#5-проверка-отряда-и-управление-мышью). SHA-256 `25aec71fbd888b533a827b5b7d691ac38a6b31754b02e832dd519d7d96c6676b` [манифеста](manifest-21.sha256), 91 файл. Проверь актуальный итог целиком с фокусом на новые пункты 5.1–5.5 по отношению к [№18](claude-18.md). R1–R29 закрыты.

Полное изменение проекта и знаний относительно .local/first-playable-foundation-before.sha256 плюс план, правила, карточка и отчёт. Git отсутствует, удалённых файлов нет. Изменены 18 файлов C++ в Courtyard и 13 Tests, включая 5 новых. Артефакты OpenSpec соответствуют №20 после учёта отметок 5.1–5.5. Обмен, execution.md и локальные диагностические файлы отдельно. Сверены 606 файлов проекта и копии по .local/yard-after-r20.sha256 (dc69a9e8a83edde9d1f6c6255d3b8d62e6a1c5c78ba15cf57930bef214593fcd). 408 локальных ссылок, 32 требования и 150 сценариев, строгая валидация OpenSpec пройдена.

Проверь [отчёт, сценарии, замеры, кадры и основания обновления тестов](../verification.md#управление-мышью-по-спекам-20). Пользовательский редактор закрыт. В основном проекте .local/build-r20-main.txt Succeeded, .local/r20automain.log 15/15, .local/r20main.json verified=true (team+edges+follow+buildings+rows). 11 сцен в .local/r20-copy/.local/ — regression1–3, big1, row1, ref60/ref30 и new60/new30, simfinal, gamefinal. Проверены обе роли, 1280 × 720 и 1920 × 1080, события Slate. Физическая мышь и запуск Standalone из меню не проверены, автономная игра через -game -NullRHI. Ограничения — 16 штатно воспроизводившихся сообщений Condition failed на старте и перехват указателя уведомлением редактора в одной точке встроенного окна, та же точка в отдельном окне прошла.

Сверь ID и хеши до и после проверки, в Git Bash через sha256sum и sha256sum -c или в PowerShell из корня.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-21.sha256'
if ((Get-FileHash $manifest).Hash -ne '25aec71fbd888b533a827b5b7d691ac38a6b31754b02e832dd519d7d96c6676b'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-21.md. Жди следующие пакеты той же сессии.