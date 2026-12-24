# Frontend

React-интерфейс для просмотра официальных курсов USD, EUR, CNY и GBP к рублю и графиков их изменения.

## Требования

- Windows 10/11 с установленным WSL2 и Ubuntu 24.04.
- Node.js 20.19 или новее, npm.
- Запущенный C++ backend на `127.0.0.1:8080`.

## Готовая Windows-версия

Для запуска без установки Node.js и сборки открой [GitHub Releases](https://github.com/Sandroz1/Exchange-rate/releases/latest), скачай `Currency-Dashboard-Windows-x64.zip`, распакуй архив и запусти `start.bat`. Подробности находятся в корневом [README.md](../README.md).

В готовой версии C++ backend раздаёт production-файлы React и API с одного адреса: `http://127.0.0.1:8080`.

## Локальная разработка через WSL2

Frontend запускается в Ubuntu внутри WSL2, а открывается в браузере Windows. Общая инструкция по установке WSL2, зависимостей и сборке backend находится в корневом [README.md](../README.md).

1. Запусти backend в первом терминале Ubuntu из корня репозитория:

   ```bash
   ./backend/build/currency_dashboard_backend
   ```

2. Открой второй терминал Ubuntu и перейди в папку frontend:

   ```bash
   cd ~/projects/Exchange-rate/frontend
   ```

3. Установи зависимости (при первом запуске или после изменения lock-файла) и запусти Vite:

   ```bash
   npm ci
   npm run dev
   ```

4. Открой в браузере Windows адрес [http://localhost:5173](http://localhost:5173).

Оба терминала Ubuntu должны оставаться открытыми, пока работаешь с приложением.

Vite перенаправляет запросы `/api` на `http://127.0.0.1:8080`, поэтому отдельная настройка CORS не нужна.

## Сборка frontend

Из папки `frontend/`:

```bash
npm run build
```

Готовые статические файлы появятся в `frontend/dist/`. Для локального просмотра production-сборки можно выполнить:

```bash
npm run preview
```

## Реализация

- `src/api/` — запросы к backend.
- `src/components/` — карточки валют, таблица и график.
- `src/utils/` — форматирование курсов и работа с календарными датами.
- `src/styles/` — общие SCSS-переменные и стили интерфейса.

История загружается при выборе валюты. Переключение периода 7/30/90 дней фильтрует уже загруженные 90 дней и не отправляет дополнительный запрос.
