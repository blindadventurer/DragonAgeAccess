# Dragon Age Access

Моды, которые делают Dragon Age: Origins и Dragon Age II доступными для незрячих игроков: игра говорит через экранный диктор.

English below.

## Что это

- Два мода с общим ядром: DAO Access для Dragon Age: Origins и DA2 Access для Dragon Age II. Обе игры сделаны на одном движке, поэтому сканер, ходьба, чтение меню и речь у них общие, а своё у каждой игры только то, что зависит от её файла exe.
- Мод подключается к игре и озвучивает её через ваш экранный диктор с помощью библиотеки Prism. Проверено с NVDA.
- Мод говорит по-русски. Тексты самой игры звучат на языке, выбранном в игре.
- Это ранние тестовые версии. Пожалуйста, сообщайте о проблемах во вкладке Issues и пишите, в какой игре.

## Что уже умеет

Dragon Age: Origins (пройдены пролог, Остагар, Дикие земли Коркари, Лотеринг):

- Читает меню: главное меню, настройки, создание персонажа целиком (раса, класс, внешность, характеристики, навыки, таланты, имя), диалоги с вариантами ответа.
- Инвентарь, лист персонажа, повышение уровня, умения, специализации, магазин: разделы переключаются стрелками влево и вправо, предметы читаются с описанием, покупка и продажа работают.
- Подарки спутникам, одобрение спутников, травмы, выбор отряда в лагере.
- Кодекс: разделы, записи по названиям и их текст по абзацам.

Dragon Age II (пройдены создание персонажа и пролог):

- Читает меню: стартовый экран, вход в учётную запись EA, список дополнений, главное меню, создание персонажа (выбор героя, внешность, предыстория, сложность), паузу, сохранение, инвентарь, лист персонажа, распределение очков характеристик при повышении уровня, обучающие подсказки, реплики в диалогах.

В обеих играх:

- Сканер: список того, что вокруг, с расстоянием и направлением, по категориям: персонажи, статисты, добыча, объекты, выходы, места, задания, отряд, враги.
- Автоходьба к выбранному объекту, отмена клавишами движения. Enter на дальнем объекте сначала ведёт к нему, а потом выполняет действие.
- Поля ввода (имя персонажа, название сохранения): мод проговаривает набранное, пароли не произносит.
- Сообщения о полученных деньгах и предметах, о паузе.
- Текст текущего задания.
- Бой: список ближайших врагов, атака клавишей Enter, здоровье врагов и отряда, сообщения об убитых.
- Панель быстрого доступа: названия умений, перезарядка, включённые режимы.

## Что нужно

- Windows, экранный диктор (NVDA рекомендуется).
- Dragon Age: Origins - Ultimate Edition. Мод проверен на DAOrigins.exe версии 1.05.13263.0 в GOG и в Steam.
- Dragon Age II версии 1.04 (дополнения поддерживаются). Мод проверен на DragonAge2.exe версии 1.04.8524.0, в том числе в Steam.
- На других сборках игры (например EA app) мод может не заработать. Установщик предупредит об этом. Если всё же попробуете, приложите журнал мода к сообщению об ошибке.

## Если игра из Steam

Dragon Age: Origins:

- Steam запускает сначала окно запуска игры (лаунчер), а в нём кнопка «Играть» не видна экранному диктору. Установщик (с версии 1.4) спросит, запускать ли игру сразу, без лаунчера. Если согласиться, он впишет в свойства игры в Steam параметры запуска, при которых Steam запускает саму игру. Если Steam открыт, установщик закроет его на время и потом откроет снова. Копия файла настроек Steam сохраняется как localconfig.vdf.before-access, а при удалении мода установщик предложит вернуть прежние параметры.
- То же можно сделать вручную: откройте в Steam свойства игры и в поле «Параметры запуска» впишите строку ниже, заменив путь на папку вашей игры, если она стоит в другом месте:

```
"C:\Program Files (x86)\Steam\steamapps\common\Dragon Age Ultimate Edition\bin_ship\DAOrigins.exe" %command%
```

- В Steam-версии нет русского текста. Русский перевод делает команда ENPY: https://enpy.net/projects/localizations/games/dragon_age_origins/
  - Установите перевод по инструкции ENPY: его файлы ложатся в папку Документы\BioWare\Dragon Age\packages\core\override.
  - Потом запустите наш установщик. Он найдёт перевод и спросит, включить ли русский текст. Если согласиться, он скопирует шесть файлов текста в папку игры, без которых игра не показывает русский язык, и выберет в настройках игры русский язык текста. Озвучка останется английской.
  - Если перевода ещё нет, установщик предложит открыть страницу ENPY в браузере.
  - При удалении мода установщик предложит вернуть прежний язык.
- Доступ к 4 ГБ памяти: файл игры в Steam защищён, и если просто включить в нём 4 ГБ, игра перестаёт запускаться. Поэтому установщик спросит, скачать ли программу Steamless 3.1.0.5 (автор atom0s) с её страницы на GitHub. Если согласиться, он снимет ею защиту с копии файла игры, включит в копии 4 ГБ и поставит её вместо исходного файла, а исходный сохранит рядом как DAOrigins.exe.before-laa. Каждый шаг проверяется по контрольным суммам, и в игру попадает только проверенный файл. Если Steam обновит игру или проверит её файлы, он вернёт защищённый файл: тогда запустите установщик ещё раз.

Dragon Age II:

- Игра запускается через EA app. Чтобы работали дополнения, войдите в учётную запись EA на экране входа в игре: мод его читает. Пароль мод не произносит и не пишет в журнал.

## Установка

Один установщик для обеих игр. Он сам скачивает последнюю версию мода из интернета, поэтому нужен интернет.

1. В разделе Releases справа на странице скачайте файл DragonAgeAccess-Setup.exe.
2. Запустите его. Windows может предупредить, что издатель неизвестен: у установщика нет платной цифровой подписи. Тогда нажмите «Подробнее», затем «Выполнить в любом случае». Потом Windows спросит разрешение на изменения: нажмите «Да». Установщику нужны права администратора, потому что игры часто стоят в Program Files.
3. Установщик сам найдёт игры (GOG, Steam, EA app, обычная установка) и спросит, для какой ставить мод. Можно выбрать одну игру, обе сразу или указать папку игры вручную.
4. Дальше установщик задаёт вопросы в обычных окнах с кнопками. Везде можно отвечать «Да». Он:
   - скачивает последнюю версию мода для выбранной игры;
   - копирует файлы мода в папку игры и в папку override в Документах, а потом проверяет, что они на месте;
   - включает игре доступ к 4 ГБ памяти, иначе игра может вылетать в больших локациях (копия исходного exe сохраняется). Для Origins из Steam это делается через Steamless, см. выше; для Dragon Age II из Steam и EA app 4 ГБ не включаются;
   - для Origins из Steam вписывает параметры запуска, чтобы Steam запускал игру без лаунчера, см. выше;
   - снимает с камеры клавиши Page Up и Page Down, они нужны сканеру; колесо мыши продолжит управлять камерой (копия файла настроек сохраняется). Если игра ещё ни разу не запускалась, мод сделает это сам после её первого запуска;
   - предупреждает, если ваша версия игры ещё не проверялась с модом.
5. Запустите игру как обычно. При запуске вы услышите «Dragon Age Access загружен» в Origins или «Dragon Age 2 Access загружен» в Dragon Age II.

Обновление: просто запустите тот же установщик ещё раз. Он сравнит установленную версию с последней и предложит кнопку «Обновить до версии…». Скачивать установщик заново не нужно.

Если установщик сообщит, что файлы мода пропали сразу после установки, их удалил антивирус: загрузчик модов dinput8.dll часто ошибочно считают угрозой. Добавьте папку игры в исключения антивируса и запустите установщик ещё раз.

Установка вручную, без установщика: в архиве DAOAccess или DA2Access с номером версии есть папки bin_ship и override. Содержимое bin_ship скопируйте в папку bin_ship игры. Файл из override скопируйте в Документы\BioWare\Dragon Age\packages\core\override для Origins или в Документы\BioWare\Dragon Age 2\packages\core\override для Dragon Age II. Если этой папки нет, создайте её.

Что изменилось в каждой версии, написано в файле [CHANGELOG.md](CHANGELOG.md) (он есть и в архиве мода) и на странице релиза на GitHub.

## Удаление

Запустите установщик ещё раз, выберите игру и нажмите «Удалить мод». Он удалит мод и предложит вернуть исходный exe игры, клавиши камеры, прежний язык текста и прежние параметры запуска в Steam.

Вручную: из папки bin_ship игры удалите файл dinput8.dll, файл scripts\DAOAccess.asi или scripts\DA2Access.asi и папку scripts\DAOAccess или scripts\DA2Access. Из папки override в Документах удалите daoaccess.gfx или da2access.gfx.

## Основные клавиши

В меню:

- Стрелки вверх и вниз: двигаться по пунктам.
- Enter: нажать.
- Tab и Shift+Tab: следующая и предыдущая группа пунктов.
- Стрелки влево и вправо: менять значение (списки выбора, ползунки, очки характеристик). В инвентаре, листе персонажа, повышении уровня и магазине: переключать разделы.
- Home и End в списке: первый и последний пункт раздела.
- Пробел: описание предмета или умения. В диалоге: повторить реплику собеседника.
- Shift+Enter на оружии в рюкзаке: надеть во вторую руку.
- Delete на предмете в рюкзаке (инвентарь или магазин): уничтожить его. Игра спросит «Уничтожить предмет?», подтвердите кнопкой «Уничтожить» или откажитесь. Сюжетные предметы игра уничтожить не даёт.
- Окно тактики (Origins): стрелки вверх и вниз ходят по правилам, влево и вправо по частям правила (условие, действие, включено или выключено). Enter на условии или действии открывает выбор: стрелки вверх и вниз по списку, Enter выбирает и переходит к следующему столбцу (цель, категория, условие; действие, вариант), влево и вправо между столбцами, Backspace закрывает выбор без изменений. Enter на «Правило включено» включает или выключает правило. Ctrl со стрелками вверх и вниз переставляет правило.
- Dragon Age II, выбор героя: пункт «Выбор героя», стрелки влево и вправо переключают героев, Enter выбирает.

В мире:

- Page Down и Page Up: следующий и предыдущий объект в сканере.
- Ctrl+Page Down и Ctrl+Page Up: категория сканера.
- Home: повторить текущий объект. В бою: состояние боя.
- Shift+Home: здоровье, травмы и расстояние до каждого в отряде.
- End: идти к выбранному объекту. Клавиши движения отменяют ходьбу.
- Shift+End: позвать отставших спутников к себе.
- Enter: действие с выбранным объектом: поговорить, открыть, взять, атаковать.
- Бой, Origins: у врага мод говорит, кого он атакует («атакует: Мердок», «атакует вас»); у союзника и спутника здоровье и сколько врагов его атакует («здоровье 35%, атакующих: 3»). Ctrl+Enter на союзнике или спутнике: все спутники идут на врагов, которые его атакуют, распределяясь между ними; Ctrl+Shift+Enter посылает и вас. Приказ, отданный на паузе, выполняется после неё. Когда союзник с собственным именем (Мердок, сэр Перт) ранен наполовину, тяжело ранен или погиб, мод говорит об этом, где он и сколько врагов его атакует; Ctrl+Enter без выбранного союзника защищает последнего названного.
- Правая и левая квадратная скобка (Ъ и Х): следующий и предыдущий ближайший враг.
- Категория «Задания»: только задание, которое вы сделали активным в журнале (кнопка «Сделать активным»; она работает, когда в настройках игры включены «Сюжетные подсказки»), и его подзадания, каждое со следующим шагом на этой карте (человек, предмет, отметка или выход); End ведёт к шагу, Enter действует, Home читает текст задания из журнала. Без активного задания категория подскажет, как его выбрать. В обеих играх в списке есть и метки, которые сама игра ставит по заданиям (человек, предмет или невидимая точка, куда ведёт задание): «Метка задания «...»: отметка, 94 м»; без активного задания они идут первыми, иначе после него. End ведёт туда. Отметки других открытых заданий, которые игра ставит на этой карте, идут следом («Метка задания «...»: ...»). В Тени при активном задании Круга магов первым пунктом идёт гид Тени (End: идти по его пути), за ним эссенции, которые сейчас не взять, с причиной. В Origins гид следит за флагами сюжета самой игры: он называет того, чей разговор двигает задание сейчас, пропускает сделанные шаги, а человека в доме ведёт через дверь этого дома. Когда шаг выполнен, мод говорит «Шаг задания выполнен. Дальше: ...».
- Остагар с Дикими землями Коркари, Лотеринг и Редклиф (Origins): здесь «Задания» ведёт свой, вручную составленный и сверенный с прохождением проводник по флагам сюжета игры. Он не зависит от активного задания: первыми идут открытые сейчас шаги основного сюжета Редклифа, за ними отметки заданий, которые ставит на карте сама игра, если ни один шаг к ним не ведёт («Метка задания «...»: ...»), потом попутные задания, которые уже в журнале. Подсказки говорят только, куда идти и что сделать сейчас, без того, что будет дальше. Каждый пункт говорит, что сделать, и к кому идти: «Расскажите Мердоку, как дела с кузнецом Оуэном: Мердок, 20 м, впереди». Человек в доме идёт через дверь этого дома. End ведёт, Enter действует, Home читает шаг и текст задания. «Новые задания» в Редклифе — только задания Редклифа, которых ещё нет в журнале (Кайтлин, масло в лавке, выпивка ополченцев). Когда шаг сделан, мод говорит «Шаг выполнен. Дальше: ...».
- Категория «Новые задания» (Origins): задания, которых ещё нет в журнале. Сначала те, кто даёт задание на этой карте, с расстоянием (End ведёт, Enter заговорить). Потом другие места этой же местности (в Редклифе: деревня, её дома, замок): «в местности «...», имя». Задания Денерима или Орзаммара появятся, когда вы туда придёте.
- Shift+Delete: одобрение спутников (Origins).
- Backspace: панель быстрого доступа.
- Клавиши 1-0: умения игры, мод называет умение или его состояние.
- F1-F4: выбор персонажа отряда, мод называет его и здоровье.

## Журнал

Мод пишет журнал в папку bin_ship\scripts игры: DAOAccess.log для Origins, DA2Access.log для Dragon Age II. Если что-то не так, приложите этот файл к сообщению об ошибке.

## Устройство проекта и сборка

- core: общее ядро обеих игр.
  - core\src: речь, журнал, чтение меню, сканер, автоходьба, бой.
  - core\agent: Flash-агент, который работает внутри меню игры.
  - core\installer: установщик.
- games\dao и games\da2: то, что у каждой игры своё.
  - game.h: названия, папки и проверенные версии игры.
  - src: работа с Flash-движком меню своей версии, объекты мира и ходьба по адресам своего exe.
  - NOTEBOOK.md: рабочий журнал этой игры: что доказано, что нет, история тестов.
  - tools: скрипты на Python для изучения exe и файлов этой игры.
- NOTEBOOK.md в корне: общие решения и правила проекта.
- Для сборки нужны Visual Studio с инструментами C++ для x86, Java, Python 3 и FFDec 26.5.0 (https://github.com/jindrapetrik/jpexs-decompiler), распакованный в папку vendor\ffdec-26.5.0.
- build.ps1 собирает обе игры в папку build, по одной: build.ps1 -Game dao или -Game da2.
- deploy.ps1 собирает и копирует мод в игру. Пути к играм записаны в начале файла.
- make_release.ps1 -Version X собирает архивы обеих игр DAOAccess-X.zip и DA2Access-X.zip и установщик DragonAgeAccess-Setup.exe в папку release. Релиз на GitHub публикуется как обычный (не «пререлиз») с тегом vX: установщик находит последнюю версию по странице последнего релиза и скачивает архив по имени.

## Лицензия

MIT, см. LICENSE. Prism распространяется по лицензии MPL-2.0, Ultimate ASI Loader по лицензии MIT.

Dragon Age: Origins и Dragon Age II принадлежат Electronic Arts и BioWare. Этот проект с ними не связан.

---

# Dragon Age Access (English)

Mods that make Dragon Age: Origins and Dragon Age II playable for blind players: the game speaks through your screen reader.

## What it is

- Two mods with one shared core: DAO Access for Dragon Age: Origins and DA2 Access for Dragon Age II. Both games run on the same engine, so the scanner, walking, menu reading and speech are shared; only what depends on each game's exe is separate.
- The mod hooks into the game and speaks it through your screen reader with the Prism library. Tested with NVDA.
- The mod's own messages are in Russian for now; the game's texts are spoken in the game's language. Translations are welcome.
- These are early test versions. Please report problems in Issues and say which game.

## Features

Dragon Age: Origins (the prologue, Ostagar, the Korcari Wilds and Lothering have been played): menus, the whole character creation, conversations with their replies; inventory, character record, level-up, abilities, specialisations and the store with sections on Left and Right, item descriptions, buying and selling; gifts, approval, injuries, party selection at camp; the codex (groups, entries by title, their text paragraph by paragraph).

Dragon Age II (character creation and the prologue have been played): start screens, EA sign-in, the DLC list, main menu, attribute points at level-up, character creation (hero, appearance, background, difficulty), pause menu, saving, inventory, character record, tutorial popups, conversation lines.

Both games: an object scanner with distance and direction by category (characters, extras, loot, objects, exits, places, quests, party, enemies); walking to the selected object (movement keys cancel; Enter on a far object walks there, then acts); text fields echo what is typed, passwords are never spoken; money, item and pause reports; the current quest text; combat with the nearest enemies, attack with Enter, enemy and party health, kill reports; the quickbar with ability names, cooldowns and sustained modes.

## Requirements

- Windows and a screen reader (NVDA recommended).
- Dragon Age: Origins - Ultimate Edition, proven on DAOrigins.exe 1.05.13263.0 (GOG and Steam).
- Dragon Age II 1.04 (DLC supported), proven on DragonAge2.exe 1.04.8524.0, Steam included.
- Other builds (for example the EA app) may not work; the installer warns about it. Please attach the mod's log to a report.

## Steam copies

- Origins: Steam starts the game's launcher, whose Play button a screen reader cannot see. The installer (since 1.4) offers to set Steam launch options that start the game exe directly; if Steam is open it closes it for a moment and opens it again (Steam's localconfig.vdf is backed up as localconfig.vdf.before-access, and removing the mod offers to put the old options back). By hand: in Steam, game properties, set the launch options to the game exe followed by %command% (adjust the path to your library):

```
"C:\Program Files (x86)\Steam\steamapps\common\Dragon Age Ultimate Edition\bin_ship\DAOrigins.exe" %command%
```

- Origins on Steam has no Russian text; the ENPY team makes the Russian translation: https://enpy.net/projects/localizations/games/dragon_age_origins/ . Install it as ENPY describes (its files go into Documents\BioWare\Dragon Age\packages\core\override), then run our installer: it finds the translation and offers to turn Russian text on (it copies the six talk tables the game needs into the game folder and sets Locale=ru-ru; the voice stays English). Removing the mod offers to put the former language back.
- 4 GB of memory: the Steam exe is protected, and setting the flag on it alone stops the game from starting. For Origins from Steam the installer offers to download Steamless 3.1.0.5 (by atom0s) from its GitHub release, unwrap a copy of the exe, set the flag in the copy and put it in place, keeping the original as DAOrigins.exe.before-laa; every step is checked by SHA-256 and only the proven file reaches the game. If Steam updates or verifies the game, it brings the protected file back: run the installer again. Dragon Age II from Steam or the EA app gets no 4 GB flag.
- Dragon Age II runs through the EA app; sign in to your EA account on the in-game sign-in screen (the mod reads it, and never speaks or logs the password) to enable the DLC.

## Install

One installer for both games; it downloads the newest mod itself, so it needs the internet.

1. From Releases, download DragonAgeAccess-Setup.exe.
2. Run it. Windows may warn about an unknown publisher (the installer has no paid code signature): choose "More info", then "Run anyway", then allow the changes (the games often sit in Program Files, so the installer needs administrator rights).
3. It finds the games (GOG, Steam, EA app, plain installs) and asks which one: one game, both, or a game folder chosen by hand.
4. It asks its questions in standard dialogs with named buttons; Yes everywhere is fine. It downloads the newest mod for that game, copies it into the game and into the override folder in Documents and checks the files are there, gives the game access to 4 GB of memory (Large Address Aware; the original exe is backed up), for Origins from Steam sets the launch options that skip the launcher, frees Page Up and Page Down from the camera for the scanner (ZoomIn_1 / ZoomOut_1 in KeyBindings.ini; backed up, the mouse wheel still zooms; if the game was never started, the mod does it itself after the first start), and warns when your game version has not been tested.
5. Start the game as usual. You hear "Dragon Age Access загружен" (Origins) or "Dragon Age 2 Access загружен" (Dragon Age II) at start.

To update, run the same installer again: it compares the installed version with the newest and offers "Update to version ...". If it reports that mod files vanished right after installing, an antivirus removed them (the mod loader dinput8.dll is often taken for a threat by mistake): add the game folder to the antivirus exclusions and run the installer again.

Manual install: the DAOAccess-<version>.zip and DA2Access-<version>.zip archives hold bin_ship and override. Copy the contents of bin_ship into the game's bin_ship, and the .gfx file from override into Documents\BioWare\Dragon Age\packages\core\override (Origins) or Documents\BioWare\Dragon Age 2\packages\core\override (Dragon Age II).

What changed in each version: [CHANGELOG.md](CHANGELOG.md) (in Russian, also inside the mod archive) and the release page on GitHub.

## Uninstall

Run the installer again, pick the game and choose "Remove the mod": it removes the mod and offers to put back the original exe, the camera keys, the former text language and the former Steam launch options. By hand: delete dinput8.dll, scripts\<Mod>.asi and the scripts\<Mod> folder from the game's bin_ship (<Mod> is DAOAccess or DA2Access), and the .gfx file from the override folder.

## Keys

Menus: Up and Down move, Enter presses, Tab and Shift+Tab jump between groups, Left and Right change values (pickers, sliders, attribute points) and switch sections on the inventory, record, level-up and store screens, Home and End first and last item of a section, Space item or ability description (in a conversation: repeat the other person's line), Shift+Enter on a backpack weapon equips it in the off hand. Delete on a backpack item destroys it through the game's own confirmation. Origins tactics screen: Up and Down move between rules, Left and Right between a rule's condition, action and on/off switch, Enter on the condition or action opens the game's picker (Up and Down in a column, Enter chooses and goes to the next column, Left and Right between columns, Backspace cancels), Ctrl+Up and Ctrl+Down move a rule. Dragon Age II hero choice: the "Выбор героя" item, Left and Right switch heroes, Enter picks.

World: Page Down / Page Up next and previous object, Ctrl+Page Down / Page Up category, Home repeat (in a fight: combat status), Shift+Home party health, injuries and distance, End walk to the object (movement keys cancel), Shift+End call lagging companions, category Задания: the quest made active in the journal ("Сделать активным", needs the game's plot hints on) and its sub-quests, each with its next step on this map (End walks, Enter acts, Home reads the journal text; in the Fade the Fade guide first), in Origins following the game's own plot flags (who moves the quest on now, done steps skipped, "Шаг задания выполнен. Дальше: ..."), category Новые задания (Origins): quests not in the journal yet, givers on this map first, then other places of the same location, Enter act on the object (talk, open, take, attack), Origins fights: enemies say whom they attack, allies and companions their health and attacker count, Ctrl+Enter on an ally sends the companions at its attackers (Ctrl+Shift+Enter you too; with no ally selected, the last ally the mod warned about), named allies' wounds and deaths are spoken, ] and [ next and previous nearest enemy, Shift+Delete companion approval (Origins), Backspace quickbar, 1-0 the game's abilities (named by the mod), F1-F4 select a party member.

Redcliffe (Origins): Задания follow a hand-made walkthrough driven by the game's own plot flags, not the active quest: the open steps of the Redcliffe story first, then the game's own quest markers no step leads to, then side quests already in the journal; hints say only where to go and what to do now; each item says what to do and where (a person in a house through that house's door); Новые задания there list only Redcliffe quests not taken yet. When a step is done the mod says the next one.

## Log

The mod writes bin_ship\scripts\DAOAccess.log (Origins) or bin_ship\scripts\DA2Access.log (Dragon Age II). Attach it to bug reports.

## Layout and building

core holds the shared code (core\src: speech, log, menu reader, scanner, walking, combat; core\agent: the Flash agent that runs inside the game's menus; core\installer: the installer). games\dao and games\da2 hold what differs per game: game.h (names, folders, proven builds), src (the GFx layer of that game's Scaleform version, world objects and walking at that exe's addresses), NOTEBOOK.md (that game's working log) and tools (Python scripts that study that game's exe and files). The root NOTEBOOK.md holds the shared decisions.

Building needs Visual Studio with the x86 C++ tools, Java, Python 3 and FFDec 26.5.0 extracted to vendor\ffdec-26.5.0. build.ps1 builds both games into build (or one: -Game dao / -Game da2), deploy.ps1 builds and copies into the games (paths at the top), make_release.ps1 -Version X makes DAOAccess-X.zip, DA2Access-X.zip and DragonAgeAccess-Setup.exe in release. Publish the GitHub release as a normal release (not a prerelease) tagged vX: the installer finds the newest version through the latest-release page and downloads the zip by name.

## Licence

MIT, see LICENSE. Prism is MPL-2.0, Ultimate ASI Loader is MIT. Dragon Age: Origins and Dragon Age II belong to Electronic Arts and BioWare; this project is not affiliated with them.
