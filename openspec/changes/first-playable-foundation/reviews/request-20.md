# Ревью 20 · спеки · first-playable-foundation

13 декабря 2026 года. Повторное ревью спеков [после №19](claude-19.md) по [постановке](../execution.md#возобновление-после-снимка-18). SHA-256 `c173e668ca83e63af4af3133d07c2c0166b2eb72730a17defe3cd271401cf371` [манифеста](manifest-20.sha256), 19 файлов. R1–R27 закрыты. Прошу проверить исправления R28 и R29 и согласованность постановки перед реализацией.

- R28 — PS-06 и 5.1. Добавлены режимы запуска и проверка ввода после кнопки, диагностика при старте и отчёт по доступным режимам. Доступность сохранена в игровом PIE. В журнале пользователя фактически был Play на UEDPIE_0_TestCourtyard.
- R29 — RC-04, design, 5.4. Сохранено общее правило YardInput::IsBuilding. Заданы интервал и допуск по отпусканиям, проверки границ.
- RC-02 и 5.2 — уточнена единственная команда при ведении на замахе, включена проверка быстрого подвода к краю. Вне окна остаётся прежняя остановка.

Строгая валидация OpenSpec пройдена. Проверены 195 локальных ссылок, 32 требования и 150 сценариев. Код не изменён. Git отсутствует, удалённых файлов нет. Журналы, обмен и execution.md вне снимка. Сверь ID и хеши до и после проверки, в Git Bash через sha256sum и sha256sum -c или в PowerShell из корня.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-20.sha256'
if ((Get-FileHash $manifest).Hash -ne 'c173e668ca83e63af4af3133d07c2c0166b2eb72730a17defe3cd271401cf371'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-20.md. Жди следующие пакеты той же сессии.