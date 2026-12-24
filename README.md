# Currency Dashboard

Веб-приложение для просмотра официальных курсов USD, EUR, CNY и GBP к рублю и графиков их изменения. Данные берутся из API Банка России через C++ backend.

## Стек

- Frontend: React, JavaScript, Vite, SCSS, Recharts, Lucide React.
- Backend: C++20, cpp-httplib, OpenSSL, nlohmann/json, libxml2.
- Сборка: npm и CMake.

## Структура

- `backend/` — HTTP API и работа с XML Банка России.
- `frontend/` — React-приложение.
- `tests/` — чек-лист и отчёт ручного тестирования.
- `.github/workflows/` — автоматическая сборка backend и frontend.
- `TZ.md` — техническое задание и контракт API.

## Готовая версия для Windows (без сборки)

Для демонстрации или защиты не нужно устанавливать Visual Studio, WSL2, CMake или Node.js.

1. Открой [GitHub Releases](https://github.com/Sandroz1/Exchange-rate/releases/latest).
2. Скачай архив `Currency-Dashboard-Windows-x64.zip`.
3. Распакуй архив целиком в отдельную папку.
4. Запусти `start.bat`.
5. Дождись автоматического открытия браузера по адресу [http://127.0.0.1:8080](http://127.0.0.1:8080).

В архив входят готовый Windows x64 backend и собранный React frontend. Backend сам отдаёт интерфейс и API с одного адреса. Окно консоли backend должно оставаться открытым всё время работы приложения. Чтобы остановить сервер, закрой это окно.

Нужны Windows 10/11 x64 и подключение к интернету для получения актуальных данных Банка России. Установка дополнительных библиотек и инструментов разработки не требуется.

## Разработка на Windows через WSL2

Backend и frontend запускаются внутри Ubuntu в WSL2. Браузер остаётся в Windows. Не нужно собирать backend через Visual Studio или устанавливать C++ библиотеки отдельно в Windows.

### 1. Установить WSL2 и Ubuntu 24.04

Открой PowerShell **от имени администратора** и выполни:

```powershell
wsl --set-default-version 2
wsl --install -d Ubuntu-24.04
```

Перезагрузи компьютер, если Windows попросит. Открой Ubuntu 24.04 через меню «Пуск» и создай имя пользователя и пароль Linux.

Если WSL2 и Ubuntu уже установлены, проверь версию из PowerShell:

```powershell
wsl --update
wsl --list --verbose
```

У Ubuntu в столбце `VERSION` должно быть значение `2`. Если указано `1`, переведи дистрибутив на WSL2 (имя должно совпадать с выводом предыдущей команды):

```powershell
wsl --set-version Ubuntu-24.04 2
```

### 2. Установить системные зависимости

Все следующие команды выполняются **в терминале Ubuntu**, не в PowerShell:

```bash
sudo apt update
sudo apt install -y build-essential cmake git libssl-dev libxml2-dev ca-certificates curl
```

CMake при первой сборке скачает cpp-httplib и nlohmann/json с GitHub, поэтому нужен доступ к интернету.

### 3. Скачать проект в файловую систему WSL2

Рекомендуется хранить проект внутри Linux-файловой системы WSL2, например в `~/projects`, а не в `/mnt/c`. Так сборка C++ и работа npm обычно быстрее.

```bash
mkdir -p ~/projects
cd ~/projects
git clone https://github.com/Sandroz1/Exchange-rate.git
cd Exchange-rate
git switch main
git pull --ff-only origin main
```

Если проект уже клонирован в WSL2, повторно клонировать его не нужно: перейди в его папку и выполни `git pull --ff-only origin main`.

### 4. Установить Node.js для frontend

Frontend требует Node.js 20.19 или новее. Установим Node.js 22 через nvm. Команды выполняются в Ubuntu:

```bash
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash
source ~/.bashrc
nvm install 22
nvm alias default 22
```

Проверь версии:

```bash
node --version
npm --version
```

### 5. Собрать backend

Находясь в корне репозитория `~/projects/Exchange-rate`, выполни:

```bash
cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release
cmake --build backend/build --parallel
```

Исполняемый файл будет создан здесь:

```text
backend/build/currency_dashboard_backend
```

### 6. Запустить backend

В первом терминале Ubuntu, из корня репозитория:

```bash
./backend/build/currency_dashboard_backend
```

Сервер должен вывести сообщение:

```text
Currency Dashboard backend listening on http://127.0.0.1:8080
```

Не закрывай этот терминал, пока пользуешься приложением.

Проверить API можно во втором терминале Ubuntu:

```bash
curl http://127.0.0.1:8080/api/rates
```

### 7. Запустить frontend

Открой **второй терминал Ubuntu** (через меню «Пуск» или новую вкладку Windows Terminal). Backend должен продолжать работать в первом терминале.

Во втором терминале выполни:

```bash
cd ~/projects/Exchange-rate/frontend
npm ci
npm run dev
```

Vite запустится на `http://127.0.0.1:5173`. Открой в браузере Windows:

[http://localhost:5173](http://localhost:5173)

Vite автоматически перенаправляет запросы `/api` на backend по адресу `http://127.0.0.1:8080`. Отдельная настройка CORS не нужна. WSL2 перенаправляет localhost-порты в Windows.

### 8. Остановить и повторно запустить

- Чтобы остановить backend или frontend, нажми `Ctrl+C` в соответствующем терминале.
- Чтобы повторно запустить backend, перейди в корень репозитория и выполни `./backend/build/currency_dashboard_backend`.
- После изменений в C++ останови backend, пересобери его командой `cmake --build backend/build --parallel` и запусти снова.
- `npm ci` нужен при первой установке frontend или после изменения `package-lock.json`. Для обычного запуска достаточно `npm run dev`.

## API

- `GET /api/rates` — дата действия курса и значения USD, EUR, CNY, GBP.
- `GET /api/history?currency=USD&endDate=YYYY-MM-DD` — история выбранной валюты за 90 календарных дней.

Frontend загружает историю при выборе валюты. Переключение периода 7/30/90 дней фильтрует уже загруженные данные и не отправляет новый запрос.

## Проверки

GitHub Actions автоматически собирает C++ backend, проверяет основные API-запросы и собирает React frontend при изменениях в соответствующих папках.

Приложение показывает официальные курсы Банка России, а не биржевые котировки в реальном времени. База данных, регистрация, конвертер и прогнозирование в проект не входят.
