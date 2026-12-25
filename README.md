# DirectXFix10

DirectXFix10 — экспериментальный compatibility shim для Windows-приложений,
которые ищут `d3d11.dll`. Репозиторий содержит proxy/stub DLL для x86 и x64,
а также Inno Setup installer `dxfix-setup.exe`.

**Важно:** это не software renderer и не замена DirectX, встроенного в Windows.
В `proxy`/`auto` shim загружает настоящий системный `d3d11.dll`. Stub-режим
предназначен только для detection/no-op проверок: он не создаёт текстуры,
шейдеры или swap chain и не выводит кадры. Подмена `GetFeatureLevel()` меняет
только сообщаемое значение, но не добавляет GPU-возможности.

## Что делает shim

- загружает genuine DLL только по абсолютному пути из системного каталога
  (`System32` или `SysWOW64` в зависимости от разрядности процесса);
- forwarding для двух публичных функций создания устройства и внутренних
  экспортов, используемых некоторыми runtimes;
- необязательную обёртку `ID3D11Device` и `ID3D11DeviceContext` для сообщаемого
  feature level; device и context обёртываются согласованно;
- stub device/context в `emu`/`auto`-fallback, когда системной DLL нет;
- диагностику в `%TEMP%\dxfix11.log` (если `log=true`).

Экспортируются девять канонических имён из `src/dxfix11/dxfix11.def`. Для x86
дополнительно публикуются stdcall aliases (`@40`, `@48`, `@20`, `@8`, `@4`), чтобы
работали и `GetProcAddress`, и старыми x86 import library. `D3D11CoreCreateDevice`
использует Windows 10/11 Gallium ABI с десятью аргументами (`@40` на x86); старый
шестипараметрический ABI `@24` имеют несовместимый stdcall layout и не алиасится.
Другие экспорты `d3d11.dll`, включая `D3DKMT*` и `D3DPerformance*`, не реализованы.

При включённом spoof unsupported derived `QueryInterface` возвращает
`E_NOINTERFACE`, а не raw device/context, чтобы приложение не обходило обёртку.

## Configuration

Файл `dxfix11.ini` ищется рядом с прокси DLL:

```ini
[dxfix]
mode=auto
spoof_feature_level=false
require_feature_level=0
log=true
```

Режимы:

- `auto` — использовать системную DLL, а при её отсутствии включать stub;
- `proxy` — только системная DLL, без stub fallback;
- `emu` — никогда не загружать системную DLL и использовать stub.

Переменные окружения `DXFIX_MODE`, `DXFIX_SPOOF_FL`, `DXFIX_REQUIRE_FL` и
`DXFIX_LOG` имеют приоритет над INI. Feature level задаётся как `11.0`, `10.1`,
`9.3` или `0xb000`. Неверные значения игнорируются; `0`/`0.0` снимает require.

## Deployment и installer

Скопируйте **только DLL нужной архитектуры** рядом с `.exe` приложения. x64 и
x86 DLL нельзя смешивать в одном каталоге. Не копируйте shim в `System32` или
`SysWOW64`.

Установщик создаёт `dxfix-setup.exe` и кладёт оба варианта в
`%ProgramFiles%\DirectXFix10\x64` и `...\x86`. Для конкретного приложения
выполните от администратора:

```bat
"%ProgramFiles%\DirectXFix10\deploy-shim.cmd" "C:\Games\Example\game.exe"
```

Скрипт читает PE-header целевого `.exe`, выбирает x86/x64 DLL, проверяет её
machine type, сначала копирует DLL во временный файл, делает уникальный backup
существующего `d3d11.dll` и только затем заменяет цель. INI копируется только
если его ещё нет. Можно указать второй аргумент — каталог с установленным shim.

В установщике есть отдельные задачи:

- официальный офлайн-пакет Microsoft `directx_Jun2010_redist.exe` для legacy
  End-User components. Установщик проверяет SHA-256, извлекает пакет и запускает
  `DXSETUP.exe /silent`, поэтому не зависит от повторной загрузки компонентов
  `dxwebsetup.exe`; запуск выполняется с правами setup до копирования файлов,
  а ошибка DirectX останавливает установку; ядро Direct3D 11 Windows 10/11 не
  заменяется;
- opt-in резервное копирование `HKLM\SOFTWARE\Microsoft\DirectX` для обеих
  registry views. Задача **не изменяет** `Version`/`InstalledVersion`: подмена
  legacy values не исправляет встроенный Direct3D 11;
- перезагрузку компьютера после установки. Task `reboot` включён по умолчанию и
  использует нативный Inno Setup restart prompt («now/later»); его можно снять.
  Для полностью silent-процессов используйте `/NORESTART`.

## Build and test

Нужны Windows 10/11, CMake 3.20+, MSVC и Windows SDK. Из корня репозитория:

```bat
cmake -S . -B build-x64 -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build-x64 --config Release
ctest --test-dir build-x64 -C Release --output-on-failure

cmake -S . -B build-x86 -A Win32 -DCMAKE_BUILD_TYPE=Release
cmake --build build-x86 --config Release
ctest --test-dir build-x86 -C Release --output-on-failure
```

DLL появятся в `build-x64\Release\d3d11.dll` и `build-x86\Release\d3d11.dll`.
CTest включает config tests, COM lifetime/output tests и proxy integration tests.
Proxy real test использует WARP device; emu test не требует GPU.

Для сборки только нативных configurационных тестов на не-Windows host:

```sh
cmake -S . -B build-tests -DDXFIX_BUILD_DLL=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

`tests/check_exports.py` проверяет канонические экспорты, x86 aliases и их адреса
без сторонних Python-зависимостей, а также отсутствие import `d3d11.dll`.

## Installer build

Сначала соберите обе архитектуры, затем положите DLL в
`installer\package\x64\d3d11.dll` и `installer\package\x86\d3d11.dll` и запустите:

```bat
"%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" installer\dxfix-setup.iss
```

Готовый установщик будет в `release\dxfix-setup.exe`. CI собирает обе версии,
запускает Windows tests и PowerShell deployment tests, проверяет экспорты и
собирает installer. При push тега `v*` workflow публикует installer и обе DLL
в GitHub Release.
