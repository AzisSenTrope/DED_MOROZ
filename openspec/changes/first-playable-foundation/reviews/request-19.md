# Ревью 19 · спеки · first-playable-foundation

13 декабря 2026 года. Этап — пересмотр спеков перед реализацией. SHA-256 `480993cd94c8c2f2216e3fd01cfcf62079954b3eaefa3a05058e8a3888d4dc9f` [манифеста](manifest-19.sha256), 19 файлов. [Предыдущее ревью](claude-18.md) · [источник](../execution.md#возобновление-после-снимка-18) и пять пунктов непосредственно выше него · [план](../tasks.md#5-проверка-отряда-и-управление-мышью). Работу возобновили, пауза завершена. R1–R27 закрыты.

Пользователь подтвердил все свои здания того же типа в видимой области для двойного клика и сообщил, что мог не заметить кнопку бойца. Проверить PS-01, PS-06, RC-01–04, SD-02, SD-05 с сохранением CA-02, связи с остальными требованиями и достаточность проверок. Также учти [вопрос 06](question-06.md). Изменены proposal, design, три раздела specs, tasks и карточка. Реализация этой дельты ещё не начата. Git отсутствует, удалённых файлов нет. Журналы, обмен и execution.md вне снимка. Проверены 195 локальных ссылок, 32 требования и 146 сценариев, openspec validate first-playable-foundation --strict.

Проверь манифест и пути из корня до и после проверки. В Git Bash используй sha256sum по манифесту и sha256sum -c по его содержимому.

```powershell
$ErrorActionPreference='Stop'
$manifest='openspec/changes/first-playable-foundation/reviews/manifest-19.sha256'
if ((Get-FileHash $manifest).Hash -ne '480993cd94c8c2f2216e3fd01cfcf62079954b3eaefa3a05058e8a3888d4dc9f'){throw 'manifest'}
foreach ($line in Get-Content $manifest) {
$expected,$file=$line -split '  ',2
if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) {throw $file}
}
'OK'
```

Заключение по rules/review.md с точным ID и номером, включая неблокирующие замечания, опубликуй через переименование готового черновика в claude-19.md. Жди следующие пакеты той же сессии.