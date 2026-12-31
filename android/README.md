# Confessionary для Android

Профиль FULL запускает шесть сцен из обычного архива игры. GCC 16.2.0 компилирует движок, игру и LuaJIT для armeabi-v7a и arm64-v8a. Android NDK r27c предоставляет Bionic, libc++, системные заголовки и линковщик. По умолчанию минимальный API равен 21, целевой — 36.

В AlphaEditor откройте **Build → Release Settings**. Для сборки одного APK снимите остальные платформы и оставьте **Android** с нужной архитектурой. Здесь же выбираются минимальный и целевой API, LuaJIT, оптимизация и подпись. **Apply & Build Releases** сохранит выбор в `game.releases.json` и поместит результат в `build/dist`. Команда `AlphaEditor --project . --build-releases` из корня игры повторяет сохранённую сборку.

Для своей подписи выберите **Custom keystore**, укажите путь к хранилищу и псевдоним ключа. Перед запуском редактора задайте `ALPHA_ANDROID_STORE_PASSWORD` в окружении, а при отдельном пароле ключа также `ALPHA_ANDROID_KEY_PASSWORD`. Храните ключ вне `build` и ресурсов игры. По умолчанию используется **Debug key** для локальной проверки.

Для сборки на Linux x86-64 нужны CMake 3.28+, Ninja, Android SDK 36 с Build Tools 36.0.0, JDK 17 и исходники GCC и binutils из AlphaEngine. Для сборки компиляторов нужны системные GCC, G++, GNU make, flex, bison и заголовки GMP, MPFR, MPC, zlib. Тесты используют qemu-arm и qemu-aarch64.

## Полная версия

По умолчанию полная сборка использует LuaJIT из подмодуля движка `external/submodules/cmakelibs/LuaJIT`. Для генератора ARMv7 нужна поддержка `cc -m32` с 32-битными libc и libm. В Release встроенный через `#embed` скрипт SceneMenu.lua запускается через `GameLua::openEmbedded`. Для внешних скриптов остаётся лимит инструкций. Для сборки с обычной Lua 5.1.5 передайте `-DALPHA_ANDROID_LUAJIT=OFF` перед `-P`.

Сначала настройте обычную сборку игры на Linux со всеми сценами в редакторе. Укажите её каталог в PREPARED. Запустите из корня игры

```sh
cmake -DFULL=ON -DENGINE=../AlphaEngine -DPREPARED=build/editor-game-release \
    -DNDK="$ANDROID_NDK_ROOT" -DSDK="$ANDROID_HOME" -DJDK="$JAVA_HOME" \
    -DTESTS=ON -P android/Build.cmake
```

В `build/android-full` появятся `Confessionary-universal.apk` для обеих архитектур, `Confessionary-arm64-v8a.apk` и `Confessionary-armeabi-v7a.apk`. Ключ для локальных обновлений лежит в `build/android-full/debug.keystore`. Для публикации потребуется релизная подпись. Если нужно обновить установленную облегчённую версию, используйте тот же ключ. Подготовленные компиляторы можно переиспользовать через `-DGCC_BUILD=<каталог с armv7 и aarch64>`. Для старых компиляторов без `--disable-tls` выберите новый каталог сборки.

Левый стик перемещает персонажа и выбирает ответы. Правый управляет направлением взгляда и камерой. В 2D обзор плавно возвращается к персонажу при отпускании, в 3D угол обзора сохраняется. Можно одновременно идти, смотреть и нажимать кнопки. Касание игрового поля выбирает цель или ответ. X открывает исповедальню рядом с ней и подтверждает выбор, O закрывает диалог, R1 включает осмотр, L1 переключает язык.

Стрелки вверху переключают Church, TestMole, TestEnem, TestAsuart, SampleScene и Scene 1 по кругу. SampleScene содержит только служебные объекты и синий фон. Порядок задаёт сборка игры, а переход обрабатывает встроенный скрипт SceneMenu.lua. Сцены переключаются без перезапуска процесса.

Игра использует программную графику 320 × 240 с выводом в двойном масштабе, сенсорный ввод и микшер OpenSL ES. Звуки подтверждения и отмены синтезируются при компиляции. Если аудиовыход недоступен, игра продолжает работать без звука. При потере фокуса игра и аудиовыход приостанавливаются. В QEMU вместо системной очереди OpenSL ES используется проверка стереосэмплов в памяти. Для проверки NativeActivity, системного вывода звука и частоты кадров нужен Android.

## Поставка игры

Все игровые каталоги находятся в `build` проекта Confessionary. При отдельной сборке полного профиля можно передать `-DPREPARED=build/luajit-linux-x86_64` вместо каталога редактора. Режим `-DBUILD_TESTS=ON` только собирает тесты для последующего запуска через CTest. Режим `-DTESTS=ON` также запускает их сразу.

Чтобы обновить общую поставку после сборки Android с LuaJIT и настройки двух настольных каталогов Release, выполните из корня Confessionary

```sh
cmake --build build/luajit-linux-x86_64 --target ConfessionaryPackage
cmake --build build/luajit-windows-x86_64 --target ConfessionaryPackage
cmake -P cmake/CollectRelease.cmake
```

В `build/dist` появятся три APK, архивы Linux и Windows с префиксом `Confessionary-luajit-` и файл `SHA256SUMS`. Для сборки отдельной платформы достаточно её обычной команды. Ключ подписи не входит в поставку.

## Облегчённая версия

Для одной сцены Church сохранена сборка с фиксированными пулами без Lua и звука. Она берёт данные из настроенного профиля PS1 и заново компилирует их для Android.

```sh
cmake -DENGINE=../AlphaEngine -DPREPARED=build/editor-game-ps1-release \
    -DNDK="$ANDROID_NDK_ROOT" -DSDK="$ANDROID_HOME" -DJDK="$JAVA_HOME" \
    -DTESTS=ON -P android/Build.cmake
```

Готовый APK находится в `build/android/Confessionary-universal.apk`.
