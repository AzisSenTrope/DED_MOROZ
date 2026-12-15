# ded-moroz-2. Развить базу жителей и Клауса в одном дворе

## Связи

Тип `feat`. Изменение [courtyard-base-and-hero](../openspec/changes/courtyard-base-and-hero/proposal.md), [пункты 1.1–1.11 и 2.1–2.8](../openspec/changes/courtyard-base-and-hero/tasks.md), [группа courtyard-progression](../openspec/changes/courtyard-base-and-hero/execution.md#группа-courtyard-progression). [Источники от 13 декабря 2026 года](../openspec/changes/courtyard-base-and-hero/proposal.md#источники-и-решения) и [референсы интерфейса](../docs/game-design/references/ui/README.md).

## Цель и описание

На одной карте игрок строит базу, переключается на Клауса, получает награды и проверяет, как экипировка и способности меняют штурм.

## Границы

Поверх фактической реализации [ded-moroz-1](ded-moroz-1.md) меняются Courtyard, HUD, ввод и проверки. Локальный прогон, без сети, ботов сторон и финальной графики. Прежний двор доступен для тестов.

## Приёмка и проверки

[Сценарии приёмки](../openspec/changes/courtyard-base-and-hero/proposal.md#приёмка) покрывают [BE](../openspec/changes/courtyard-base-and-hero/specs/base-economy/spec.md), [HE](../openspec/changes/courtyard-base-and-hero/specs/hero-encounters/spec.md), [HI](../openspec/changes/courtyard-base-and-hero/specs/hero-inventory/spec.md), [HS](../openspec/changes/courtyard-base-and-hero/specs/hero-skills/spec.md), [RP](../openspec/changes/courtyard-base-and-hero/specs/role-panels/spec.md) и [CO](../openspec/changes/courtyard-base-and-hero/specs/courtyard-objectives/spec.md). План для UE 5.9.0 Win64 Development — сборка DED_MOROZEditor, Automation по фильтру `DED_MOROZ.`, Play, [замеры и регрессии](../openspec/changes/courtyard-base-and-hero/design.md). [Проверки первого показа](../openspec/changes/courtyard-base-and-hero/verification.md) и [доработка после него](../openspec/changes/courtyard-base-and-hero/proposal.md#доработка-после-показа-04) включают расширение двора до 45 × 61, выпуск, сбор, обе мини-карты и панели, перенос мышью, десять мест на герое и сетку 10 × 6.

## Выполнение

Отдельный агент Codex, смешанные проверки, без Ralph loop. [Проход разработчика](../docs/development/workflow.md#проход-разработчика) с unreal-gameplay, unreal-ui, unreal-cpp-development, unreal-tdd и при работе в редакторе unreal-editor-mcp.

## Передача и изменения требований

[Решения, ограничения, проверки, снимки, ревью и связь с итоговым коммитом](../openspec/changes/courtyard-base-and-hero/execution.md).
