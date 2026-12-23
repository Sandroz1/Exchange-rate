# Currency Dashboard

Веб-приложение для просмотра официальных курсов иностранных валют к рублю и
графиков их изменения. Полное техническое задание — [TZ.md](TZ.md).

В этом репозитории реализуется распределённая по ролям часть backend
(Аревян Григор): HTTP-сервер, общий HTTPS-клиент Банка России и текущие курсы
`/api/rates`. Frontend, исторические курсы и тестирование ведутся другими
участниками в отдельных ветках.

## Состояние веток

- `main` — зафиксированные ТЗ и `.gitignore`.
- `setup/backend` (стартовый PR) — минимальный собираемый C++-сервер, CMake,
  общий `backend/api.h`, общий HTTPS-клиент `backend/cbrClient.cpp`, оба
  маршрута и временные реализации `rates.cpp` / `history.cpp` с условными
  тестовыми JSON-данными.
- `feature/backend-rates` — реальный `getRates()` в `backend/rates.cpp`:
  текущие курсы ЦБ, предыдущий действовавший курс и процент изменения.
  `backend/history.cpp` в этой ветке не изменяется.

## Структура backend

| Файл | Назначение | Владелец |
|---|---|---|
| `backend/api.h` | Общий C++-контракт: `getRates`, `getHistory`, `fetchCbrXml` | согласован в `setup/backend` |
| `backend/cbrClient.cpp` | HTTPS-клиент ЦБ: `fetchCbrXml(pathAndQuery)` | Григор |
| `backend/main.cpp` | HTTP-сервер `127.0.0.1:8080`, маршруты, валидация, JSON-ошибки | Григор |
| `backend/rates.cpp` | `getRates()` — текущие курсы USD, EUR, CNY, GBP к рублю | Григор |
| `backend/history.cpp` | `getHistory()` — история курсов (в `setup/backend` заглушка) | Слава |
| `backend/CMakeLists.txt` | Сборка и зафиксированные версии зависимостей | Григор |

Маршрут `/api/history` и проверка его параметров в `main.cpp` уже работают.
В ветках `setup/backend` и `feature/backend-rates` данные истории отдаёт
временная заглушка `history.cpp` с условными тестовыми значениями; её заменяет
Слава в ветке `feature/backend-history`, не меняя сервер, CMake и `api.h`.

Frontend (Александр, ветка `feature/frontend`) запускается отдельно; инструкция
по нему — [frontend/README.md](frontend/README.md).

## Требования

Целевая единая среда запуска команды — **Ubuntu 24.04 LTS** (нативно или через
WSL2 на Windows). Для локальной разработки на Windows 11 также поддерживается
**Visual Studio 2022 Community 17.6+ (MSVC 19.36+)** с vcpkg. Фактическая
сборка этого PR и проверка `/api/rates` выполнены на Windows 11 10.0.19045 с
MSVC 19.36.32537, CMake 3.26.0, vcpkg-пакетами OpenSSL 3.5.10 и libxml2
2.15.4; команды для Ubuntu 24.04 ниже приведены по версиям пакетов дистрибутива.

Зависимости и их версии:

| Зависимость | Версия | Откуда берётся |
|---|---|---|
| Компилятор C++20 | GCC 13.3 (Ubuntu 24.04) / фактически MSVC 19.36.32537 (VS 2022 17.6) | система / Visual Studio |
| CMake | не ниже 3.20; фактически 3.26.0 (VS 2022); в Ubuntu 24.04 — 3.28.3 | система |
| OpenSSL | не ниже 3.0; фактически 3.5.10 (vcpkg); в Ubuntu 24.04 — 3.0.13 | `libssl-dev` / vcpkg |
| libxml2 | не ниже 2.9.13; фактически 2.15.4 (vcpkg); в Ubuntu 24.04 — 2.9.14 | `libxml2-dev` / vcpkg |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | **v0.72.0** | `FetchContent` в `backend/CMakeLists.txt` (GitHub, только при первой конфигурации) |
| [nlohmann/json](https://github.com/nlohmann/json) | **v3.11.3** | `FetchContent` в `backend/CMakeLists.txt` (GitHub, только при первой конфигурации) |
| Git, `curl` | системные | нужны для первой конфигурации и ручной проверки API |

Версии OpenSSL, libxml2, cpp-httplib и nlohmann/json зафиксированы: системные
пакеты ставятся из Ubuntu 24.04, vcpkg — на коммит
`86ca3afa1af6ac43be1ecebd4245aa129a82b278` (2026-12-23), а версии header-only
библиотек заданы тегами `GIT_TAG` в CMake. CMake проверяет минимальные версии
OpenSSL и libxml2 через `find_package`.

Других зависимостей у backend нет: базы данных, Docker, CI и дополнительных
библиотек не требуется.

## Установка зависимостей

### Ubuntu 24.04 LTS (рекомендуемая среда; также WSL2)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git libssl-dev libxml2-dev ca-certificates curl
```

Версии пакетов Ubuntu 24.04: `g++` 13.3, `cmake` 3.28.3, `libssl-dev` 3.0.13,
`libxml2-dev` 2.9.14. Пакеты `nlohmann-json3-dev` и `libcpp-httplib-dev` не
нужны: нужные версии скачивает CMake.

### Windows 11 (MSVC 2022 + vcpkg)

Выполнять в PowerShell. vcpkg и зависимости ставятся вне репозитория:

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
git -C C:\vcpkg checkout 86ca3afa1af6ac43be1ecebd4245aa129a82b278
C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics
C:\vcpkg\vcpkg.exe install openssl:x64-windows libxml2:x64-windows --triplet x64-windows
```

Установленный на этом коммите vcpkg набор: `openssl` 3.5.10, `libxml2` 2.15.4
(вместе с её зависимостями `zlib`, `libiconv`). CMake и Ninja входят в Visual
Studio 2022 (компонент «C++ CMake tools for Windows»); для команд ниже
достаточно Developer PowerShell for VS 2022.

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

Из корня репозитория:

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
(`/api` → `http://127.0.0.1:8080`), поэтому CORS не настраивается. При запуске
frontend из `frontend/` нужны оба процесса: backend и Vite dev server.

## API

Оба маршрута — `GET` (cpp-httplib также автоматически отвечает на `HEAD`), они
отвечают `Content-Type: application/json; charset=utf-8` (включая ошибки) и
возвращают JSON.

### `GET /api/rates`

Последние опубликованные курсы USD, EUR, CNY, GBP к рублю:

```json
{
  "currencies": [
    { "change": -0.5205262293021984, "code": "USD", "rate": 82.3316 },
    { "change": -0.6784503976247414, "code": "EUR", "rate": 88.0125 },
    { "change": -0.35591526291411935, "code": "CNY", "rate": 12.2625 },
    { "change": -0.3959506551106218, "code": "GBP", "rate": 105.3268 }
  ],
  "date": "2026-12-24"
}
```

Порядок ключей в объекте JSON не имеет значения (nlohmann::json выводит их
отсортированными); порядок элементов `currencies` — USD, EUR, CNY, GBP.

- `date` — дата действия курса из XML ЦБ (`ValCurs/@Date`, формат `YYYY-MM-DD`),
  а не время запроса. ЦБ может опубликовать курс на следующую дату заранее.
- `rate` — стоимость одной единицы валюты в рублях: `Value / Nominal` после
  замены десятичной запятой XML на точку. Числа не округляются; округление
  для отображения делает frontend.
- `change` — процент к предыдущему действовавшему курсу:
  `(currentRate / previousRate - 1) * 100`. Для этого сервер запрашивает
  `XML_daily.asp?date_req=DD/MM/YYYY` на календарный день перед `date` и
  требует, чтобы дата предыдущего ответа была строго меньше текущей.
- Если запрос к ЦБ не удался, HTTP-статус не 200, XML некорректен, нет нужной
  валюты/поля, номинал не положителен или дата предыдущего ответа не старше
  текущей — ответ `502` с JSON `{"error": "..."}`, без подстановки тестовых
  курсов.

Пример выше — фактический ответ на 24.12.2026 (запрос выполнен 23.12.2026):
`date` взят из `ValCurs/@Date`, USD 82,3316 при предыдущем 82,7624 и т. д.

### `GET /api/history?currency=USD&endDate=YYYY-MM-DD`

- `currency` — строго `USD`, `EUR`, `CNY` или `GBP`.
- `endDate` — обязательная существующая календарная дата в формате
  `YYYY-MM-DD`, полученная frontend из поля `date` ответа `/api/rates`.
- `main.cpp` проверяет параметры **до** вызова `getHistory()`: отсутствие,
  дублирование или неизвестное значение параметра, неизвестная валюта,
  некорректная/невозможная дата (например, `2025-02-30`) дают `400` и JSON
  `{"error": "..."}`.
- Успешный ответ `200`: `{"currency": "USD", "history": [{"date": "...",
  "rate": 0.0}, ...]}` — 90 календарных дней `[endDate - 89; endDate]`,
  по возрастанию даты, без дубликатов и без выдуманных выходных.
- Ошибки получения/разбора данных ЦБ из `getHistory()` преобразуются в `502`,
  прочие непредвиденные исключения — в `500`.

В этой ветке `history.cpp` — временная заглушка стартового PR: она не ходит в
ЦБ и возвращает условные тестовые точки (по будням), помеченные комментарием
в коде. Реальные исторические данные и их проверка — задача Славы
(`feature/backend-history`).

### Ошибки и статусы

| HTTP | Причина |
|---|---|
| 200 | Успешный ответ |
| 400 | Неизвестная валюта, отсутствующая/некорректная дата или параметр `/api/history` |
| 502 | Ошибка запроса к ЦБ (сеть, TLS, тайм-аут, не-200), некорректный XML или отсутствие необходимых данных |
| 500 | Непредвиденная внутренняя ошибка |

Тело ошибки: `{"error": "..."}`. Для неизвестного пути или метода (кроме
поддерживаемого `GET`/`HEAD`) сервер также отвечает JSON-ошибкой `404` с тем же
`Content-Type`.

## Проверка `/api/rates` вручную

1. Запустить backend (см. «Запуск backend»).
2. Запросить текущие курсы:

   ```bash
   curl -i http://127.0.0.1:8080/api/rates
   ```

   Ожидается `HTTP/1.1 200 OK`, заголовок
   `Content-Type: application/json; charset=utf-8` и JSON с `date` и четырьмя
   элементами `currencies` в порядке USD, EUR, CNY, GBP. Каждый `rate > 0`,
   `change` — число (может быть отрицательным, положительным или нулём).
3. Сверить значения с источником:
   [XML_daily.asp](https://www.cbr.ru/scripts/XML_daily.asp) — взять
   `ValCurs/@Date` и `Value`/`Nominal` для `CharCode` USD, EUR, CNY, GBP;
   `rate = Value / Nominal`. Для предыдущего действовавшего курса запросить
   [XML_daily.asp?date_req=DD/MM/YYYY](https://www.cbr.ru/scripts/XML_daily.asp)
   на календарный день перед `date` и проверить
   `change = (rate / previousRate - 1) * 100`.
4. Проверить ошибки параметров истории (backend при этом в ЦБ не обращается):

   ```bash
   curl -i "http://127.0.0.1:8080/api/history?currency=USD"                 # 400
   curl -i "http://127.0.0.1:8080/api/history?currency=XYZ&endDate=2025-12-23" # 400
   curl -i "http://127.0.0.1:8080/api/history?currency=USD&endDate=2025-02-30" # 400
   curl -i "http://127.0.0.1:8080/api/history?currency=USD&endDate=2025-12-23" # 200, заглушка истории
   ```
5. Проверить недоступность ЦБ: отключить сеть (или заблокировать `www.cbr.ru`) и
   снова запросить `/api/rates` — ожидается `502` и JSON `{"error": "..."}`,
   процесс сервера не падает и тестовые курсы не подставляются. После
   восстановления сети повторный запрос снова возвращает `200`.

Фактическая проверка `/api/rates` на 24.12.2026 совпала с XML ЦБ:

| Валюта | Value | Nominal | rate | Предыдущий курс (23.12.2026) | change, % |
|---|---|---|---|---|---|
| USD | 82,3316 | 1 | 82.3316 | 82.7624 | −0.5205262293021984 |
| EUR | 88,0125 | 1 | 88.0125 | 88.6137 | −0.6784503976247414 |
| CNY | 12,2625 | 1 | 12.2625 | 12.3063 | −0.35591526291411935 |
| GBP | 105,3268 | 1 | 105.3268 | 105.7455 | −0.3959506551106218 |

## Особенности реализации HTTPS-клиента

- Хост зафиксирован: `https://www.cbr.ru`, порт 443. `fetchCbrXml()` принимает
  только путь с параметрами, начинающийся с `/`; переводы строк запрещены.
- Проверка сертификата и имени хоста включена
  (`enable_server_certificate_verification(true)`,
  `enable_server_hostname_verification(true)`), TLS-проверка не отключается.
  cpp-httplib использует системное хранилище сертификатов Windows, а на
  Linux/macOS — стандартные пути доверия OpenSSL.
- Конечные тайм-ауты: соединение — 5 с, чтение — 15 с, запись — 15 с.
- Перенаправления не выполняются. Любой HTTP-статус, кроме `200`, пустое тело,
  сетевая/TLS-ошибка или тайм-аут приводят к `std::runtime_error`; сервер
  преобразует его в `502`.
- XML разбирается libxml2 с учётом объявленной кодировки (`windows-1251`) и с
  `XML_PARSE_NONET`; регулярные выражения для разбора XML не используются.
  Значения `Value`/`Nominal` разбираются без локали (запятая заменяется на
  точку), проверяются на положительность и конечность.
- Для `/api/rates` выполняются два запроса к ЦБ: последние курсы и курсы на
  календарный день перед датой действия. Кэширования и обхода ЦБ нет.

## Ограничения текущей ветки

- Реальные исторические курсы и Recharts-фронтенд в эту ветку не входят:
  `frontend/` и `tests/` ведут другие участники.
- `GET /api/history` с корректными параметрами уже отвечает `200` по контракту,
  но до замены заглушки Славой значения в `history` — условные тестовые.
- Тестовый скрипт/CI не добавлялись: по ТЗ автоматизация тестирования не
  обязательна, а `tests/` — зона тестировщика.
