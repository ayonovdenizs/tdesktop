# MyGram — личные фичи поверх Telegram Desktop

Небольшой набор собственных дополнений к клиенту, вдохновлённый идеями
AyuGram, но написанный с нуля и изолированный в одном каталоге
`Telegram/SourceFiles/mygram/`. Никакого кода AyuGram здесь нет.

База: `telegramdesktop/tdesktop@dev` (7.5.2), ветка `arena/ad87cc68-tdesktop`.

## Что реализовано

### 1. Ghost mode

Три независимых переключателя, все по умолчанию включены (обычное поведение):

| Настройка | Где перехвачено | Эффект при выключении |
|---|---|---|
| `Send read receipts` | `data/data_histories.cpp` → `Histories::sendReadRequests()` | Ни один `messages.readHistory` / `channels.readHistory` не уходит; очередь прочтений сбрасывается |
| `Show me as online` | `api/api_updates.cpp` → `Updates::updateOnline()` | Аккаунт навсегда офлайн для сервера, окно при этом активно локально |
| `Send typing and upload progress` | `api/api_send_progress.cpp` → `SendProgressManager::update()` | Не отправляются `sendMessageTypingAction` / `uploadProgress`, кроме `Speaking` |

Read-квитанции глушатся на уровне очереди `Histories::_states`, поэтому
не важно, откуда пришёл запрос (скролл, клик по чату, переход по ссылке).

### 2. Локальный архив (анти-recall / анти-редакт)

`mygram/mygram_archive.{h,cpp}` — `MyGram::Archive`, по одному экземпляру на
`Main::Session` (`session->mygramArchive()`), доступ через
`Main::Session::mygramArchive()`.

- Хранит до 500 последних записей об удалённых и изменённых сообщениях.
- Файл: `<working dir>/mygram/archive_<userId>.json`, пишется атомарно
  через `QSaveFile`.
- Точки захвата:
  - `Data::Session::processMessagesDeleted()` (каналы/супергруппы)
  - `Data::Session::processNonChannelMessagesDeleted()` (личка/группы)
  - `Data::Session::updateEditedMessage()` — сохраняет предыдущий текст
    до применения правки.
- Собственные (исходящие) сообщения тоже сохраняются: важно для
  «что я написал до удаления».
- Сообщения остаются в чате только если сервер их не удалил; локально
  архив — отдельный список, восстанавливать в чат намеренно не стал.

### 3. Фильтр уведомлений по стоп-словам

- Список слов хранится как pref (по одному на строку).
- Перехват в `HistoryItem::showNotification()`: если текст совпал —
  уведомление не создаётся, сообщение остаётся в чате.
- Работает только для входящих, не влияет на счётчики непрочитанного.

### 4. UI

Настройки → «MyGram» (пункт меню рядом с Devices), иконка `menuIconStealth`:

- Ghost mode: три чекбокса + пояснение.
- Local archive: два чекбокса + кнопка «Open archive»,
  открывающая `Ui::Box` со списком сохранённого.
- Notification filter: многострочное поле стоп-слов.

Пункт зарегистрирован в `BuildHelper` с `parentId = MainId()`, поэтому
попадает и в поиск по настройкам.

## Файлы

Новые:

```
Telegram/SourceFiles/mygram/mygram_settings.h/.cpp   — prefs + стоп-слова
Telegram/SourceFiles/mygram/mygram_archive.h/.cpp    — JSON-архив
Telegram/SourceFiles/mygram/mygram_section.h/.cpp    — секция настроек
```

Изменённые (минимальные хуки, ~85 строк):

```
Telegram/CMakeLists.txt                                +6   список исходников
Telegram/Resources/langs/lang.strings                  +1   lng_settings_mygram
Telegram/SourceFiles/api/api_send_progress.cpp         +5   typing guard
Telegram/SourceFiles/api/api_updates.cpp               +6   online guard
Telegram/SourceFiles/data/data_histories.cpp           +20  read receipts guard
Telegram/SourceFiles/data/data_session.cpp             +13  archive hooks
Telegram/SourceFiles/history/history_item.cpp          +9   notification filter
Telegram/SourceFiles/main/main_session.h/.cpp          +11  Archive member
Telegram/SourceFiles/settings/sections/settings_main.cpp +14 пункт меню
```

Инфраструктура:

```
.github/workflows/mygram-windows.yml                   сборка под форк
docs/mygram.md                                         эта документация
```

## Сборка (Windows)

Песочница собирать не умеет (нет Qt/MSVC), код сверялся статически по
заголовкам `lib_ui`/`lib_base`/`lib_rpl`.

Собирается в репозитории одним из двух способов.

### Обычный `win.yml`

Он уже есть в апстриме и запускается на каждый пуш: шесть джоб
(архитектуры x64/x64_x86/arm64 × обычный/Ninja), Debug,
`CMAKE_COMPILE_WARNING_AS_ERROR=ON`, то есть любое предупреждение ломает
сборку. Артефакт `Telegram <arch>` живёт один день и собирается с
`TDESKTOP_API_TEST=ON` (общие тестовые `api_id=17349` /
`api_hash=344583e4…`).

Это основной способ проверить, что код компилируется: смотреть
Actions → «Windows.» → нужная джоба → «Telegram Desktop build».

### Свой `mygram-windows.yml`

Добавлен, потому что у `win.yml` есть два неудобства для личной сборки:
однодневный артефакт и отсутствие своих `api_id`/`api_hash`.

- одна джоба вместо шести: `Telegram.exe`, x64, Debug;
- берёт `MYGRAM_API_ID` / `MYGRAM_API_HASH` из секретов, если они заданы,
  иначе подставляет `TDESKTOP_API_TEST=ON`;
- автообновление и отправка крэшей выключены;
- артефакт `MyGram-Windows-x64-Debug` хранится 30 дней;
- запускается на пуш, который трогает `Telegram/**` или сам файл, а также
  вручную из Actions.

Секреты (Settings → Secrets and variables → Actions):

| Secret | Значение |
|---|---|
| `MYGRAM_API_ID` | твой `api_id` с <https://my.telegram.org> |
| `MYGRAM_API_HASH` | твой `api_hash` |

Для постоянного использования лучше свои ключи: тестовые общие, и
Telegram может ограничивать такой логин. Свой `api_id` также снимает
риск претензий за «неофициальный клиент».

Сборка вручную (MSVC + Qt из `docs/building-win.md`):

```bat
cd Telegram
configure.bat x64 -D TDESKTOP_API_TEST=ON
cmake --build ..\out --config Debug --parallel
```

## Что намеренно не сделано

- Восстановление удалённых сообщений обратно в чат (требует подделки
  локальных `HistoryItem`, рискованно).
- Полноценная SQLite-база как в AyuGram — стоимость (vendored sqlite
  ~9 МБ) не оправдана для «чисто для себя».
- Shadow-копия сообщений на диск для защиты от полной очистки истории.

## Правовая заметка

Это форк под GPLv3. Для собственного использования достаточно
`sources`; для распространения сборки нужно опубликовать изменённые
исходники и указать, что клиент неофициальный.
