# Сборка Kumir 2 (Qt 6) под Windows

Архив содержит только исходники и этот файл. Все инструменты ставятся через
`winget` и официальный установщик Qt. Цель — собрать `kumir2-ide`, проверить и
удалить, не устанавливая Кумир в систему.

Проверено чтением кода и сборкой на Linux; эта инструкция — для Windows
10/11 x64 с MSVC 2022. Сборка MinGW не тестировалась.

## 1. Что понадобится

- Windows 10/11 x64.
- Около 8 ГБ свободного места (Qt ~2–3 ГБ, сборка ~2–3 ГБ).
- Интернет для установки инструментов и Qt.

## 2. Установка инструментов

Откройте `cmd` или PowerShell и выполните:

```bat
winget install -e --id Git.Git
winget install -e --id Kitware.CMake
winget install -e --id Ninja-build.Ninja
winget install -e --id Python.Python.3.12
winget install -e --id Microsoft.VisualStudio.2022.BuildTools --override "--quiet --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

После установки **закройте и снова откройте терминал**, чтобы обновился `PATH`.

Git не обязателен для сборки: в архиве уже есть `version_info.cmake`, поэтому
версия не запрашивается у git. Git удобен, только если будете обновлять код.

Проверка:

```bat
cmake --version
ninja --version
py -3 --version
```

## 3. Установка Qt 6

Скачайте официальный онлайн-установщик:

- <https://download.qt.io/official_releases/online_installers/qt-online-installer-windows-x64-online.exe>
- страница загрузки: <https://www.qt.io/download-qt-installer>

В установщике выберите:

- **Qt 6.8.x** (LTS) → **MSVC 2022 64-bit**. Минимум для проекта — Qt 6.2, но
  берите 6.8 LTS или новее.
- Дополнительно отметьте модули:
  - **Qt 5 Compatibility Module** (`Core5Compat`, обязателен);
  - **Qt SVG** (`SvgWidgets`, обязателен для исполнителей).
- Qt Creator и примеры ставить не нужно.

Запомните путь, например `C:\Qt\6.8.3\msvc2022_64`. Ниже он используется в
командах — подставьте свою версию.

## 4. Сборка

Запустите **x64 Native Tools Command Prompt for VS 2022** из меню «Пуск».
Если такого ярлыка нет, выполните в обычном `cmd`:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
```

Перейдите в распакованный архив и настройте сборку:

```bat
cd C:\kumir2-qt6-windows-src

cmake -S . -B build -G Ninja ^
  -DUSE_QT=6 ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 ^
  -DKUMIR2_WITH_KTEXTEDITOR=OFF
```

> `^` — перенос строки в `cmd`. Можно записать всё одной строкой.

Соберите:

```bat
cmake --build build -j %NUMBER_OF_PROCESSORS%
```

Первая сборка занимает 10–30 минут.

## 5. Запуск без установки

Самый простой способ — добавить `bin` Qt в `PATH` и запустить exe:

```bat
set PATH=C:\Qt\6.8.3\msvc2022_64\bin;%PATH%
build\bin\kumir2-ide.exe
```

Либо скопировать DLL рядом с программой:

```bat
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe --release build\bin\kumir2-ide.exe
build\bin\kumir2-ide.exe
```

`windeployqt` нужен, если хотите перенести папку `build` на другой компьютер.

## 6. Где лежит результат

- `build\bin\kumir2-ide.exe` — IDE.
- `build\lib\kumir2\plugins\*.dll` — плагины (исполнители, анализатор и т.д.).
- `build\share\kumir2` — ресурсы, курсы, переводы.

Что проверить:

- Открыть пример `.kum` и запустить программу.
- Пульты Робота, Чертёжника, Черепахи, Кузнечика, Водолея.
- Настройки → вкладки исполнителей: ненулевые размеры и цвета.
- F11 (режим презентации) и настройки шрифта.

## 7. Удаление

```bat
rmdir /s /q build
```

Затем удалите папку с исходниками. Инструменты можно оставить или удалить:

```bat
winget uninstall Kitware.CMake
winget uninstall Ninja-build.Ninja
winget uninstall Python.Python.3.12
winget uninstall Microsoft.VisualStudio.2022.BuildTools
```

Qt удаляется через **Qt Maintenance Tool** в папке `C:\Qt`.

## 8. Ограничения сборки под Windows

- Бэкенд KTextEditor (KF6) не собирается: используется штатный редактор.
  Опция `KUMIR2_WITH_KTEXTEDITOR` по умолчанию `OFF` на Windows.
- `pictomir2course` отключён для MSVC 2022, поэтому Boost не нужен и удалён
  из архива для компактности.
- Сборка на MinGW не проверялась; используйте MSVC 2022.

## 9. Частые ошибки

- `Could not find a package configuration file provided by "Qt6"` — неверный
  `CMAKE_PREFIX_PATH` или не установлены **Qt 5 Compatibility Module** и
  **Qt SVG**.
- `Python3 not found` — перезапустите терминал; проверьте `py -3 --version`.
- `ninja: command not found` — перезапустите терминал после `winget`.
- `No CMAKE_CXX_COMPILER could be found` — запускайте из x64 Native Tools
  Command Prompt или вызовите `vcvars64.bat`.
- Кракозябры в выводе компилятора — выполните `chcp 65001`.
- Ошибка про `/std:c++17` — установлен старый компилятор; нужен VS 2022 Build
  Tools.
- `Re-running CMake...` повторяется бесконечно — Ninja считает файлы сборки
  устаревшими (часто из-за OneDrive, антивируса или виртуальной машины).
  Пересоздайте папку `build` и добавьте при настройке
  `-DCMAKE_SUPPRESS_REGENERATION=ON`. Для разовой сборки это безопасно.
