# Ревью 22 · спеки · first-playable-foundation

13 декабря 2026 года. Этап — уточнение спеков по [отзыву после №21](../execution.md#скорость-клауса-после-снимка-21). [Предыдущее ревью](claude-21.md). R1–R29 закрыты. Снимок SHA-256 `0bb2b52db636f54e407e75b485ede711df1d53f9707e1163ccc906f43252db21` [манифеста](manifest-22.sha256), 19 файлов. Git отсутствует, удалённых файлов нет. Журналы, обмен и execution.md вне снимка.

Проверь дельту RC-02 и связанных proposal, design, tasks, карточки. Задача 6.1 устраняет потерю скорости при смене точки ведения. Контроль по перемещению за равное игровое время на одной прямой при 30 и 60 кадрах/с. Баланс и общий ввод сохраняются. См. также [консультацию 07](question-07.md). Код ещё не изменён. Строгая валидация OpenSpec, 204 локальных ссылки, 32 требования и 152 сценария проверены.

Сверь ID и хеши до и после проверки, в Git Bash через sha256sum и sha256sum -c или в PowerShell из корня.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-22.sha256'
if ((Get-FileHash $manifest).Hash -ne '0bb2b52db636f54e407e75b485ede711df1d53f9707e1163ccc906f43252db21'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-22.md. Жди следующие пакеты той же сессии.