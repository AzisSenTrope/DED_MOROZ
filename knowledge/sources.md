# Каталог источников

Ниже — справочные материалы из базы GriefWake. Книги и главы не обработаны. Все перечисленные источники доступны онлайн, язык — английский; оригиналы в репозиторий не копировались. Изучены отдельные страницы и выдержки для обсуждения, не вся документация. Рекомендации ещё не приняты как обязательные правила.

## Источники Unreal и C++

| Идентификатор | Название и организация | Тип, версия | Расположение оригинала | Темы и статус обработки |
|---|---|---|---|---|
| epic-cpp-standard | Epic C++ Coding Standard, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine) | Соглашения C++; изучены вводная часть и отдельные положения, не весь стандарт |
| cpp-core-guidelines | C++ Core Guidelines, редакторы Bjarne Stroustrup и Herb Sutter | Развивающееся руководство; отображаемая дата 2026-06-14 | [Оригинал](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) | Управление ресурсами, безопасность и производительность; ознакомление и выбор направления R, без полного конспекта |
| epic-object-pointers | Object Pointers, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/object-pointers-in-unreal-engine) | Типы ссылок UObject, GC и отложенная загрузка; изучена таблица свойств и оговорки |
| epic-performance | Introduction to Performance Profiling and Configuration, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/introduction-to-performance-profiling-and-configuration-in-unreal-engine) | Профилирование; предварительное ознакомление по найденным выдержкам, подробное изучение впереди |
| epic-automation | Automation Test Framework, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/automation-test-framework-in-unreal-engine) | Уровни автоматических проверок, зависимость от движка; предварительное ознакомление по выдержкам |
| epic-macos | macOS Development Requirements, Epic Games | Документация UE 5.8 с историей версий | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) | Изучены требования окружения и таблица графических возможностей |
| epic-editor-hardware | Hardware and Software Specifications, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine) | Требования разработки; просмотрены выдержки о RAM/VRAM, не требования нашей игры |
| epic-lumen-performance | Lumen Performance Guide, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine) | Изучены бюджеты 30/60 FPS, масштабирование качества и разрешения; не гарантия скорости на ПК/Mac |
| epic-unreal-mcp | Unreal MCP, Epic Games | Документация UE 5.8, Experimental | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor) | Изучены подключение, локальные ограничения, последовательность вызовов, поиск и проектирование инструментов |
| epic-editor-python | Scripting the Unreal Editor Using Python, Epic Games | Документация UE 5.8 | [Оригинал](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python) | Изучены назначение и ограничение Python редактором; не язык игровой логики runtime |
| apple-metal-performance | Analyzing the performance of your Metal app, Apple | Развивающаяся документация Xcode; конкретная версия не зафиксирована | [Оригинал](https://developer.apple.com/documentation/Xcode/Analyzing-the-performance-of-your-Metal-app) | Ознакомление с выдержками о времени кадра, памяти, тепловом состоянии; применимость к нашему окружению не проверена |
| apple-metal-tools-2021 | Discover Metal debugging, profiling, and asset creation tools, Apple | Доклад WWDC21, 2021 | [Оригинал](https://developer.apple.com/videos/play/wwdc2021/10157/) | Найдены сведения об управлении состоянием GPU; доклад целиком не просмотрен, поддержку M5/текущего Xcode проверить отдельно |
| valve-hardware-survey | Steam Hardware & Software Survey, Valve | Опрос, отображаемый период October 2026 | [Оригинал](https://store.steampowered.com/hwsurvey/) | Ознакомление с текущей страницей |

Дата проверки ссылок и ознакомления: 2026-11-04. Перед применением API и платформенных ограничений сверь документацию для версии DED MOROZ. См. [кандидатов практик](practices/unreal-cpp.md).

## Источники по TDD

Оригиналы доступны онлайн на английском. Проверено 2026-11-17. Версию API перед реализацией сверять с версией проекта.

| Идентификатор | Источник | Изученные материалы |
|---|---|---|
| beck-tdd | Kent Beck, *Test-Driven Development: By Example*, Addison-Wesley, ISBN 9780321146533. [Отрывок издателя](https://ptgmedia.pearsoncmg.com/images/9780321146533/samplepages/0321146530.pdf) | Предисловие, цикл Red → Green → Refactor. |
| epic-low-level-tests | Epic Games, [Low-Level Tests](https://dev.epicgames.com/documentation/unreal-engine/lowlevel-tests-in-unreal-engine?lang=en-US) | Обзор Catch2 и отдельных тестовых целей UE 5.8. |
| epic-automation-spec | Epic Games, [Automation Spec](https://dev.epicgames.com/documentation/unreal-engine/automation-spec-in-unreal-engine) | Подготовка сценариев и завершение latent-операций. |
| epic-functional-testing | Epic Games, [Functional Testing](https://dev.epicgames.com/documentation/en-us/unreal-engine/functional-testing-in-unreal-engine) | Тестовая карта, подготовка и ожидание готовности. |
| epic-run-automation-tests | Epic Games, [Run Automation Tests](https://dev.epicgames.com/documentation/unreal-engine/run-automation-tests-in-unreal-engine) | Выбор тестов и экспорт результатов из командной строки. |

Применение к проекту — в [практиках TDD](practices/unreal-tdd.md).

## Источники механик и UI

Проверено 2026-11-18. Все записи относятся к онлайн-документации Epic Games на английском. В исходных заметках использовалась документация UE 5.9. Перед использованием API сверь его с версией проекта. Применение и ограничения описаны в [практиках механик и UI](practices/gameplay-ui.md).

| Идентификатор | Оригинал | Изученное содержание |
|---|---|---|
| epic-gameplay-framework | [Gameplay Framework](https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-framework-in-unreal-engine) | Назначение классов игрового каркаса и выбор владельца состояния. |
| epic-enhanced-input | [Enhanced Input](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine) | Действия, контексты и состояния триггеров ввода. |
| epic-umg-optimization | [UMG Optimization Guidelines](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine) | Событийное обновление, стоимость дерева виджетов и Invalidation. |
| epic-umg-practices | [UMG Best Practices](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-best-practices-in-unreal-engine) | Размеры, масштаб и повторное использование виджетов. |

## Добавление записей

При добавлении источника создай запись с уникальным английским идентификатором и полями:

- тип: книга, документация, статья или разобранный пример;
- название, автор/организация;
- издание или версия, язык;
- официальный URL либо расположение оригинала и статус доступности;
- дата проверки для изменяемых источников;
- темы и подходящие задачи;
- ссылки на существующие заметки и статус обработки.

Для книги используй тот же идентификатор в `books/<book-id>/`. Сведения об оригинале не дают разрешения читать его за пределами рабочей области или добавлять в Git. Порядок работы — в [общих правилах базы](../rules/knowledge.md).
