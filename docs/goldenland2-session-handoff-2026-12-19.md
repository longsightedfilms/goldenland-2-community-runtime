# GoldenLand 2 Community Patch — Session Handoff
## 2026-12-19 — Runtime UI Hook / Copyright Replacement

Этот документ фиксирует результаты текущей сессии. Он дополняет предыдущие handoff-файлы проекта, а не заменяет их. Продолжать работу следует с учётом уже существующих документов и контекста проекта.

## 1. Рабочий стиль и важные ограничения

- Общаться по-русски, дружески и непринуждённо.
- Пользователь предпочитает C (C11), не C++; код должен быть простым и понятным для сообщества.
- Давать ровно один следующий практический шаг за раз.
- Не просить повторно присылать уже показанные файлы/логи и не повторять уже выполненные проверки.
- При изменениях кода указывать точный файл и участок, что добавить/заменить.
- Отделять подтверждённые факты от гипотез. Не делать поспешных пугающих выводов.
- Не расширять scope без необходимости. Сейчас цель — минимальный Runtime на базе Original GoldenLand 2.
- Поддерживаемая база: Original EXE/DLL; Cold Heaven — донор отдельных фиксов, не отдельный adapter.
- Не использовать GitHub от имени пользователя и не создавать удалённый репозиторий.
- Не создавать дополнительные документы/файлы без явного запроса. В этой сессии пользователь явно попросил handoff Markdown.

## 2. Runtime project

Локальный проект:
`Z:\Github\goldenland-2-community-runtime`

Текущая структура (относящиеся к Runtime файлы):
```text
goldenland-2-community-runtime/
├── CMakeLists.txt
├── include/gl2runtime.h
├── src/
│   ├── dllmain.c
│   ├── runtime.c
│   ├── log.c
│   ├── gl2runtime_internal.h
│   └── hooks/
│       └── iat.c
└── tests/
    └── launcher.c
```

### CMake

В `add_library(gl2runtime SHARED ...)` добавлен исходник:
```cmake
src/hooks/iat.c
```

Остальные важные настройки:
- C11.
- x86 guard: `CMAKE_SIZEOF_VOID_P` должен быть 4.
- MSVC runtime статически `/MT` (и Launcher, и Runtime DLL).
- Runtime собирается как `gl2runtime.dll`.
- Сборка после добавления `iat.c` прошла успешно.

### Runtime initialization

`src/gl2runtime_internal.h` содержит:
```c
BOOL gl2_iat_hook_draw_text_a(void);
```

Текущий `src/runtime.c` по смыслу:
```c
#include <windows.h>

#include "gl2runtime.h"
#include "gl2runtime_internal.h"

static volatile LONG g_initialized = 0;

BOOL WINAPI GL2Runtime_Initialize(void)
{
    LONG previous = InterlockedCompareExchange(&g_initialized, 1, 0);

    if (previous != 0)
    {
        return TRUE;
    }

    gl2_log_write("Initialization started.");
    gl2_log_write("Runtime skeleton loaded successfully.");

    if (!gl2_iat_hook_draw_text_a())
    {
        gl2_log_write("DrawTextA hook installation failed.");
        return FALSE;
    }

    gl2_log_write("DrawTextA hook installation completed.");

    return TRUE;
}
```

Примечание: `g_initialized` устанавливается в 1 до установки хука. Если установка не удалась, повторный вызов `GL2Runtime_Initialize()` вернёт TRUE, не повторяя попытку. Это пока не мешало тестам, но стоит исправить state handling позже (например, состояния not started / initializing / initialized / failed), до более сложной инициализации.

## 3. IAT hook — подтверждённый результат

### Цель

Перехватить вызовы `USER32.dll!DrawTextA`, импортированные `Client.dll`, чтобы распознавать и в дальнейшем заменять строку копирайта главного меню.

Ghidra для Original `Client.dll` показывала:
```text
PTR_DrawTextA_120f5258
VA: 0x120F5258
USER32.DLL::DrawTextA
XREF:
  FUN_120303e4:1203046c
  FUN_120304b4:1203050e
  FUN_12030530:1203056d
```

Предпочтительный базовый адрес Client.dll — `0x12000000`, следовательно IAT RVA для этого слота `0xF5258`. Реализация текущего хука не использует жёстко заданный RVA: она ищет импорт по имени в import directory.

### Реализация `src/hooks/iat.c`

Текущий модуль содержит:
- typedef `DrawTextA_fn` с сигнатурой WINAPI;
- `g_original_draw_text_a`;
- `hook_draw_text_a`, который при совпадении строки может подменять аргумент `text`, а затем вызывает оригинальный `DrawTextA`;
- `gl2_iat_hook_draw_text_a()`, который:
  - получает `Client.dll` через `GetModuleHandleW`;
  - проверяет DOS/NT заголовки и PE32;
  - проходит Import Directory;
  - находит descriptor `USER32.dll`;
  - ищет импорт `DrawTextA` через `OriginalFirstThunk`;
  - меняет IAT slot с помощью `VirtualProtect`;
  - сохраняет оригинальный адрес;
  - пишет лог об установке.

Важная особенность текущей реализации: она возвращает FALSE, если `OriginalFirstThunk == 0`. Для текущей Original Client.dll это не оказалось проблемой. При дальнейшей генерализации можно добавить корректную обработку такого PE случая, но пока не требуется.

### Timing

Экспериментально подтверждено: к моменту вызова `GL2Runtime_Initialize()` `Client.dll` уже загружена. В лог попали:
```text
Client.dll is already loaded.
DrawTextA IAT hook installed.
DrawTextA hook intercepted its first call.
```

Значит, на текущей конфигурации не требуется ожидание загрузки Client.dll или отдельный module-load watcher.

### Подтверждённый лог

Один из запусков после включения IAT hook:
```text
[GL2Runtime] Initialization started.
[GL2Runtime] Runtime skeleton loaded successfully.
[GL2Runtime] No hooks or game modifications are active yet.
[GL2Runtime] Initialization started.
[GL2Runtime] Runtime skeleton loaded successfully.
[GL2Runtime] Client.dll is already loaded.
[GL2Runtime] DrawTextA IAT hook installed.
[GL2Runtime] DrawTextA hook intercepted its first call.
```

Первые три строки относятся к более раннему запуску/состоянию Runtime до установки хука; последующие строки подтверждают новый запуск с работающим хуком. В более поздних логах также встречались повторяющиеся группы Initialization — причину повторных вызовов/нескольких запусков Runtime отдельно не исследовали. Не делать вывод о проблеме без отдельной диагностики.

## 4. Copyright pipeline — подтверждённая цепочка

### SDB record

В `user_interface.sdb`:
- record ID: `0x134`;
- length: `0x2B` (43 bytes);
- bytes:
```text
47 6F 6C 64 65 6E 6C 61 6E 64 AE 20 76 25 64 2E
25 64 2E 20 43 6F 70 79 72 69 67 68 74 20 32 30
30 33 20 42 75 72 75 74 20 43 54 35
```
- текст в записи: `Goldenland® v%d.%d. Copyright 2003 Burut CT5`
- байт `35` (символ `5`) находится внутри длины записи; перед ним нет NUL. Однако в игре пользователь наблюдал отображение без финальной `5`: `Goldenland® v1.3. Copyright 2003 Burut CT`. Причина исчезновения `5` не установлена. Для Community Patch копирайт планируется создавать/заменять самостоятельно, поэтому расследование этого нюанса не блокирует Runtime.

### Client.dll path

В Client.dll, внутри `UndefinedFunction_12086f64` (не путать с внутренней меткой `FUN_120871e8`, которая не является отдельной функцией), подтверждена последовательность:
1. Получение строки через vtable +0x30 с ID `0x134`.
2. Вызов `FUN_120e692a` для форматирования шаблона.
3. Форматирование версии `1.3` (вызов фактически получает varargs 1 и 3; декомпилятор отображал аргументы неполно).
4. Передача сформированной строки в `FUN_120304b4`.
5. `FUN_120304b4` вызывает GDI `DrawTextA`.

`FUN_120304b4` — подтверждённый GDI text drawing helper. Он использует `SelectObject`, `SetBkMode(..., TRANSPARENT)`, `SetTextColor`, `DrawTextA`, затем восстанавливает выбранный GDI object и освобождает HDC через виртуальный метод контекста.

`FUN_120e692a` оборачивает printf-style formatter `FUN_120e96f0`.

### Actual interception

В `hook_draw_text_a()` сначала проверяли:
```c
text != NULL &&
count < 0 &&
strstr(text, "Copyright 2003 Burut CT") != NULL
```

При совпадении строка логировалась. Получен результат:
```text
[GL2Runtime] Copyright text intercepted:
[GL2Runtime] Goldenland� v1.3. Copyright 2003 Burut CT
```

Это экспериментально подтвердило, что наш IAT hook видит именно отформатированный copyright text, поступающий на DrawTextA.

Символ `�` вместо `®` в логе объясняется несовпадением кодировки: строка в игре — Windows-1251, а логгер, вероятно, выводит/интерпретирует её как UTF-8. Это не мешает ASCII-подстроке `Copyright 2003 Burut CT` и перехвату.

## 5. First working replacement — milestone

В `hook_draw_text_a()` условие распознавания было расширено до подмены:
```c
static const char replacement[] =
    "GoldenLand 2 Community Patch";

if (text != NULL &&
    count < 0 &&
    strstr(text, "Copyright 2003 Burut CT") != NULL)
{
    text = replacement;
    count = -1;
}
```

После этого вызывается оригинальная функция:
```c
return g_original_draw_text_a(
    hdc,
    text,
    count,
    rect,
    format
);
```

Исходная строка в памяти игры не изменяется. Меняется только указатель/длина аргумента, передаваемого оригинальному `DrawTextA`.

### Screenshot / visual confirmation

Пользователь прислал скриншот главного меню. В левом нижнем углу вместо оригинального копирайта отображается:
`GoldenLand 2 Community Patch`

Визуально:
- подмена сработала;
- остальной интерфейс главного меню выглядит нормально;
- текст отображается в исходной области копирайта;
- это подтверждённый end-to-end результат.

**Milestone:** `DrawTextA IAT Hook + Copyright Replacement PoC` успешно завершён.

Предложенное рабочее название milestone: `Runtime 0.3.0: First Working UI Hook` — это пока предложенная версия/метка, не обязательно уже записанная в проектные файлы или release metadata.

## 6. Flags and repeat visits to main menu

Пользователь правильно спросил, не помешает ли одноразовый флаг повторной подмене, если открыть меню, загрузить игру и затем вернуться в главное меню.

Различать два флага:
- `g_hook_log_written` — ограничивает запись сообщения `DrawTextA hook intercepted its first call.` одним разом.
- `g_copyright_log_written` — был добавлен для однократного логирования найденной строки копирайта.

Эти флаги управляют только диагностическим логом. Они не должны управлять заменой текста.

Текущая подмена stateless: на каждом вызове `DrawTextA`, где входной текст соответствует условию, `text` заменяется на `replacement`. Поэтому повторный показ главного меню должен снова вызвать подмену. Не вводить `already_replaced` для самой замены.

В последней версии кода пользователь заменил `hook_draw_text_a()` на вариант с подменой. `g_copyright_log_written` мог остаться объявленным, но больше не используется; можно убрать позднее после проверки актуального файла. Не утверждать, что он уже удалён.

## 7. Launcher error 740 — решено

Однажды после пересборки Launcher выводил:
```text
[Launcher] CreateProcess failed: 740
```
Пользователь вспомнил, что включал режим совместимости Windows XP у `GoldenLand.exe`. После отключения режима совместимости Launcher снова запускал игру. Ошибка не была связана с IAT hook или кодом Runtime.

## 8. Осторожность / дальнейшие шаги

На момент handoff:
- IAT hook установлен и реально перехватывает `DrawTextA`.
- Copyright string успешно распознаётся.
- Тестовый replacement визуально отображается.
- Оригинальный `DrawTextA` вызывается после замены аргумента.
- Client.dll уже загружена при инициализации Runtime.

Пока не делать:
- не переписывать весь IAT механизм;
- не добавлять второй engine adapter;
- не делать глобальные изменения SDB;
- не заменять другие строки без отдельного основания;
- не начинать большой GUI/SDB editor;
- не утверждать, что весь GUI реализован только в Client.dll — подтверждено, что значительная часть GUI логики/отрисовки находится там, но ресурсы и тексты приходят извне.

Возможные следующие технические задачи (не начинать автоматически; выбирать по запросу пользователя):
1. Проверить повторный возврат в главное меню и убедиться, что подмена повторяется.
2. Удалить неиспользуемый `g_copyright_log_written`, если он действительно остался.
3. Улучшить `g_initialized` state handling, чтобы failed hook installation не блокировала повторную инициализацию.
4. Добавить проверку целевой версии/хеша `Client.dll` перед патчингом IAT, чтобы Runtime не модифицировал неизвестную сборку.
5. Перейти от тестовой строки к согласованному community copyright text и аккуратно учесть CP1251/ANSI.

Для следующей сессии начать с фактического состояния файлов, не предполагать, что все предлагаемые cleanup changes уже сделаны.

## 9. Предыдущие handoff-документы проекта

В Project доступны отдельные документы:
- `zlatogorie2-community-patch-handoff.md`
- `variables-handoff.md`
- `crossgame-compat.md`
- `goldenland2-session-handoff-2026-12-17.md`

Они содержат более ранние исследования игры, PE/x86 сведения, SDB internals, cross-game compatibility, server/client startup, numeric CRT routines и прочие RE заметки. Этот handoff фиксирует прежде всего текущий прогресс Runtime/IAT/copyright replacement.
