# Currency Dashboard

Веб-приложение для просмотра официальных курсов USD, EUR, CNY и GBP к рублю и графиков их изменения. Данные берутся из API Банка России через C++ backend.

## Стек

- Frontend: React, JavaScript, Vite, SCSS, Recharts, Lucide React.
- Backend: C++20, cpp-httplib, OpenSSL, nlohmann/json, libxml2.
- Сборка: npm и CMake.

## Структура

- \`backend/\` — HTTP API и работа с XML Банка России.
- \`frontend/\` — React-приложение.
- \`tests/\` — чек-лист и отчёт ручного тестирования.
- \`.github/workflows/\` — автоматическая сборка backend и frontend.
- \`TZ.md\` — полное техническое задание и контракт API.

## Запуск

Нужны Node.js 20.19+ и npm. Backend собирается на Ubuntu 24.04 или в WSL2.

### 1. Собрать и запустить backend

Установить системные зависимости:

\`\`\`bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git libssl-dev libxml2-dev ca-certificates curl
\`\`\`

Из корня репозитория:

\`\`\`bash
cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release
cmake --build backend/build --parallel
./backend/build/currency_dashboard_backend
\`\`\`

Сервер слушает \`http://127.0.0.1:8080\`.

### 2. Запустить frontend

В другом терминале:

\`\`\`bash
cd frontend
npm ci
npm run dev
```

Версии npm-зависимостей зафиксированы в `frontend/package-lock.json`.

```
\`\`\`

Открыть \`http://127.0.0.1:5173\`.

Vite автоматически перенаправляет запросы \`/api\` на backend. Отдельная настройка CORS не нужна. Для работы приложения должны быть запущены оба процесса.

Подробные требования к backend и контракт API описаны в [TZ.md](TZ.md), frontend — в [frontend/README.md](frontend/README.md).

## API

- \`GET /api/rates\` — дата действия курса и значения USD, EUR, CNY, GBP.
- \`GET /api/history?currency=USD&endDate=YYYY-MM-DD\` — история выбранной валюты за 90 календарных дней.

Frontend загружает историю при выборе валюты. Переключение периода 7/30/90 дней фильтрует уже загруженные данные и не отправляет новый запрос.

## Проверки

GitHub Actions автоматически собирает C++ backend, проверяет основные API-запросы и собирает React frontend при изменениях в соответствующих папках.

Приложение показывает официальные курсы Банка России, а не биржевые котировки в реальном времени. База данных, регистрация, конвертер и прогнозирование в проект не входят.
