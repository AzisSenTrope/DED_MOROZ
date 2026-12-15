# ded-moroz-1. Собрать первый играбельный двор

## Связи

- Тип изменения — `feat`.
- Изменение OpenSpec — [`first-playable-foundation`](../openspec/changes/first-playable-foundation/proposal.md).
- Пункты задач — [1.1–1.7](../openspec/changes/first-playable-foundation/tasks.md#1-первый-играбельный-двор), [2.1–2.6](../openspec/changes/first-playable-foundation/tasks.md#2-доработка-после-показа-двора), [3.1–3.5](../openspec/changes/first-playable-foundation/tasks.md#3-ручная-проверка-отряда-и-управления) и [4.1–4.2](../openspec/changes/first-playable-foundation/tasks.md#4-стартовая-карта), [5.1–5.6](../openspec/changes/first-playable-foundation/tasks.md#5-проверка-отряда-и-управление-мышью), [6.1–6.3](../openspec/changes/first-playable-foundation/tasks.md#6-скорость-ведения-клауса).
- Группа выполнения — [`courtyard`](../openspec/changes/first-playable-foundation/execution.md#группа-courtyard).
- Источник и версия геймдизайна указаны в [состоянии изменения](../openspec/changes/first-playable-foundation/execution.md#исходные-требования).
- Требования — [управление](../openspec/changes/first-playable-foundation/specs/role-controls/spec.md), [оборона](../openspec/changes/first-playable-foundation/specs/settlement-defense/spec.md), [бой](../openspec/changes/first-playable-foundation/specs/combat-and-abilities/spec.md), [прогрессия](../openspec/changes/first-playable-foundation/specs/santa-progression/spec.md) и [прогон](../openspec/changes/first-playable-foundation/specs/play-sessions/spec.md).

## Цель и описание

Дать игроку локальную сцену, в которой один выживающий укрепляет проход, Клаус атакует и проходит арену, а игрок переключает роли и повторяет сценарий после сброса.

## Границы

- Один квартал, одна штурмовая арена, один громкоговоритель, две роли, оборонительные постройки и HUD для проверки. [Постановка](../openspec/changes/first-playable-foundation/proposal.md#what-changes)
- Мультиплеер, боты, работники, кампания и сохранения входят в дальнейшую работу.
- Зависимости от других карточек отсутствуют. Для разработки используется [проект Top Down](../DED_MOROZ/DED_MOROZ.uproject) на UE 5.9.0. [Технический план](../openspec/changes/first-playable-foundation/design.md)

## Приёмка и проверки

Для снимка №07 на UE 5.9.0 собран `DED_MOROZEditor` для Win64 Development. Пройдены пять тестов Automation, пять исходных сцен приёмки в Play на `/Game/Maps/TestCourtyard` и проверка запуска исходной карты `Lvl_TopDown`. [Отчёт разработчика](../openspec/changes/first-playable-foundation/verification.md) содержит команды запуска, результаты проверок, замеры и ограничения. [Ход независимого ревью и приёмки](../openspec/changes/first-playable-foundation/execution.md#проверка-реализации)

В редакции после показа двора проверяются выделение и групповые команды, прокрутка камеры, автоматическая атака и ремонт по ПКМ, прогресс работ, анимации и тестовый возврат Клауса. После показа №12 добавились проверка отряда с тремя тестовыми бойцами, управление обеими камерами, отложенный приказ Клауса до проверки урона и стройка на клетке строителя после его отхода. [Актуальные сцены приёмки](../openspec/changes/first-playable-foundation/proposal.md#сцены-приёмки) После №18 проверяем видимость кнопки и путь к приказу отряда, все края экрана, ведение и автоматические удары Клауса, группы зданий и протяжку всех типов. После №21 сравниваем скорость ведения Клауса с одиночным кликом. [Уточнение пользователя](../openspec/changes/first-playable-foundation/execution.md#возобновление-после-снимка-18)

## Выполнение

Режим — отдельный агент Codex. Проверки смешанные. Для вычислимых правил применяется [`unreal-tdd`](../.agents/skills/unreal-tdd/SKILL.md), для механик и HUD — [`unreal-gameplay`](../.agents/skills/unreal-gameplay/SKILL.md) и [`unreal-ui`](../.agents/skills/unreal-ui/SKILL.md). [Порядок разработки](../docs/development/workflow.md)

## Передача и изменения требований

Статус, решения, снимки и согласованная постановка ведутся в [`execution.md`](../openspec/changes/first-playable-foundation/execution.md). Результат связывается с итоговым коммитом после приёмки.
