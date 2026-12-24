# Currency Dashboard

Веб-приложение для просмотра официальных курсов иностранных валют к рублю и
графиков их изменения. Полное техническое задание — [TZ.md](TZ.md).

Это стартовый PR `setup/backend` (Аревян Григор): минимальный собираемый
C++-сервер, CMake, общий `backend/api.h`, общий HTTPS-клиент ЦБ, оба маршрута и
временные реализации `rates.cpp` / `history.cpp` с условными тестовыми JSON
данными. Реальный `getRates()` и проверка `/api/rates` добавляются следующим PR
в ветке `feature/backend-rates`.

## Структура backend

| Файл | Назначение | Владелец |
|---|---|---|
| `backend/api.h` | Общий C++-контракт: `getRates`, `getHistory`, `fetchCbrXml` | согласован в `setup/backend` |
| `backend/cbrClient.cpp` | HTTPS-клиент ЦБ: `fetchCbrXml(pathAndQuery)` | Григор |
| `backend/main.cpp` | HTTP-сервер `127.0.0.1:8080`, маршруты, валидация, JSON-ошибки | Григор |
| `backend/rates.cpp` | `getRates()` — пока временная заглушка (условные тестовые данные) | Григор |
| `backend/history.cpp` | `getHistory()` — временная заглушка (условные тестовые данные) | Слава |
| `backend/CMakeLists.txt` | Сборка и зафиксированные версии зависимостей | Григор |

`history.cpp` Слава заменяет в ветке `feature/backend-history`, не меняя
сервер, CMake и `api.h`. Frontend (Александр, ветка `feature/frontend`)
запускается отдельно; инструкция — [frontend/README.md](frontend/README.md).

## Требования

Единая среда запуска команды — **Ubuntu 24.04 LTS** (нативно или через WSL2 на
Windows). Для локальной разработки на Windows 11 также поддерживается
**Visual Studio 2022 Community 17.6+ (MSVC 19.36+)** с vcpkg.

| Зависимость | Версия | Откуда берётся |
|---|---|---|
| Компилятор C++20 | GCC 13.3 (Ubuntu 24.04) / MSVC 19.36+ | система / Visual Studio |
| CMake | не ниже 3.20; проверено на 3.26.0 (VS) и 3.28.3 (Ubuntu 24.04) | система |
| OpenSSL | не ниже 3.0; проверено 3.0.13 (Ubuntu 24.04) и 3.5.10 (vcpkg) | `libssl-dev` / vcpkg |
| libxml2 | не ниже 2.9.13; проверено 2.9.14 (Ubuntu 24.04) и 2.15.4 (vcpkg) | `libxml2-dev` / vcpkg |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | **v0.72.0** | `FetchContent` в `backend/CMakeLists.txt` |
| [nlohmann/json](https://github.com/nlohmann/json) | **v3.11.3** | `FetchContent` в `backend/CMakeLists.txt` |
| Git, `curl` | системные | первая конфигурация и ручная проверка API |

Версии header-only библиотек заданы тегами `GIT_TAG` в CMake. vcpkg
фиксируется коммитом `86ca3afa1af6ac43be1ecebd4245aa129a82b278` (2026-12-23).
Базы данных, Docker, CI и других библиотек не требуется.

## Установка зависимостей

### Ubuntu 24.04 LTS (рекомендуемая среда; также WSL2)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git libssl-dev libxml2-dev ca-certificates curl
```

`nlohmann-json3-dev` и `libcpp-httplib-dev` не нужны: нужные версии скачивает
CMake при первой конфигурации.

### Windows 11 (MSVC 2022 + vcpkg)

Выполнять в PowerShell. vcpkg ставится вне репозитория:

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
git -C C:\vcpkg checkout 86ca3afa1af6ac43be1ecebd4245aa129a82b278
C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics
C:\vcpkg\vcpkg.exe install openssl:x64-windows libxml2:x64-windows --triplet x64-windows
```

На этом коммите vcpkg ставятся `openssl` 3.5.10 и `libxml2` 2.15.4 (с её
зависимостями `zlib`, `libiconv`). CMake и Ninja входят в Visual Studio 2022;
для команд ниже достаточно Developer PowerShell for VS 2022.

## Сборка backend

Команды выполняются из корня репозитория. При первой конфигурации CMake
скачивает cpp-httplib и nlohmann/json с GitHub, поэтому нужен доступ в интернет.

### Ubuntu 24.04

```bash
cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release
cmake --build backend/build --parallel
```

Результат: `backend/build/currency_dashboard_backend`.

### Windows 11 (PowerShell)

```powershell
cmake -S backend -B backend/build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake -A x64
cmake --build backend/build --config Release
```

Результат: `backend\build\Release\currency_dashboard_backend.exe`.

Каталог `backend/build/` и скачанные зависимости (`_deps`) находятся в
`.gitignore` и не коммитятся.

## Запуск backend

```bash
# Ubuntu 24.04
./backend/build/currency_dashboard_backend
```

```powershell
# Windows 11
.\backend\build\Release\currency_dashboard_backend.exe
```

Сервер слушает только `127.0.0.1:8080` и печатает:

```text
Currency Dashboard backend listening on http://127.0.0.1:8080
```

Остановка — `Ctrl+C`. С frontend сервер работает через Vite proxy
(`/api` → `http://127.0.0.1:8080`); CORS не настраивается. Нужны оба процесса:
backend и Vite dev server из `frontend/`.

## API стартового PR

Оба маршрута принимают `GET`, отвечают `Content-Type:
application/json; charset=utf-8` (включая ошибки) и возвращают JSON.

### `GET /api/rates`

В стартовом PR — заглушка `backend/rates.cpp` с условными тестовыми данными по
контракту раздела 5 ТЗ (2025-12-23, USD/EUR/CNY/GBP); это не курсы ЦБ:

```json
{
  "currencies": [
    { "change": 2, "code": "USD", "rate": 91.8 },
    { "change": -1, "code": "EUR", "rate": 99.0 },
    { "change": 2, "code": "CNY", "rate": 12.75 },
    { "change": 0, "code": "GBP", "rate": 120.0 }
  ],
  "date": "2025-12-23"
}
```

(Порядок ключей в объекте JSON не имеет значения; элементы `currencies` идут в
порядке USD, EUR, CNY, GBP.) В ветке `feature/backend-rates` заглушка
заменяется запросами к ЦБ и реальным расчётом курсов и процентов изменения.

### `GET /api/history?currency=USD&endDate=YYYY-MM-DD`

- `currency` — строго `USD`, `EUR`, `CNY` или `GBP`;
- `endDate` — обязательная существующая календарная дата ISO `YYYY-MM-DD`;
- `main.cpp` проверяет параметры **до** вызова `getHistory()`: отсутствие,
  дублирование или неизвестное имя параметра, неизвестная валюта,
  некорректная/невозможная дата (например, `2025-02-30`) дают `400` и JSON
  `{"error": "..."}`.

Успешный ответ `200`: `{"currency": "USD", "history": [{"date": "...",
"rate": 0.0}, ...]}`. В стартовом PR `getHistory()` — заглушка: она не ходит в
ЦБ и возвращает условные тестовые точки по будням за 90 календарных дней.
Реализация Славы заменит только `history.cpp`, сохранив контракт.

### Ошибки и статусы

| HTTP | Причина |
|---|---|
| 200 | Успешный ответ |
| 400 | Неизвестная валюта, отсутствующая/некорректная дата или параметр `/api/history` |
| 502 | `std::runtime_error` из `getRates()`/`getHistory()`: ошибка запроса к ЦБ, некорректный XML, отсутствие необходимых данных |
| 500 | Непредвиденная внутренняя ошибка |

Тело ошибки: `{"error": "..."}`. Для неизвестного пути/метода сервер также
отвечает JSON-ошибкой `404`/`405` с тем же `Content-Type`.

## Проверка стартового PR

```bash
curl -i http://127.0.0.1:8080/api/rates
curl -i "http://127.0.0.1:8080/api/history?currency=USD&endDate=2025-12-23"
curl -i "http://127.0.0.1:8080/api/history?currency=XYZ&endDate=2025-12-23"     # 400
curl -i "http://127.0.0.1:8080/api/history?currency=USD"                         # 400
curl -i "http://127.0.0.1:8080/api/history?currency=USD&endDate=2025-02-30"     # 400
```

`/api/rates` отвечает `200`, четырьмя валютами и датой `2025-12-23` (тестовые
данные заглушки). Проверка реальных курсов ЦБ, процентов изменения и описание
работы HTTPS-клиента — в `README.md` ветки `feature/backend-rates`.

## Особенности HTTPS-клиента (`backend/cbrClient.cpp`)

- Хост зафиксирован: `https://www.cbr.ru`, порт 443. `fetchCbrXml()` принимает
  только путь с параметрами, начинающийся с `/`; переводы строк запрещены.
- Проверка сертификата и имени хоста включена
  (`enable_server_certificate_verification(true)`,
  `enable_server_hostname_verification(true)`); TLS-проверка не отключается.
- Конечные тайм-ауты: соединение — 5 с, чтение — 15 с, запись — 15 с.
- Перенаправления не выполняются. Любой HTTP-статус, кроме `200`, пустое тело,
  сетевая/TLS-ошибка или тайм-аут приводят к `std::runtime_error`; сервер
  преобразует его в `502`.
