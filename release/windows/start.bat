@echo off
setlocal
cd /d "%~dp0"

if not exist "currency_dashboard_backend.exe" (
    echo Backend executable was not found.
    pause
    exit /b 1
)

if not exist "web\index.html" (
    echo Frontend files were not found. Extract the complete ZIP archive first.
    pause
    exit /b 1
)

powershell -NoProfile -WindowStyle Hidden -Command "if (Test-NetConnection -ComputerName 127.0.0.1 -Port 8080 -InformationLevel Quiet) { exit 1 }"
if errorlevel 1 (
    echo Port 8080 is already in use. Close the other application and try again.
    pause
    exit /b 1
)

echo Starting Currency Dashboard...
start "Currency Dashboard Backend" "%~dp0currency_dashboard_backend.exe"

powershell -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -Command "$url = 'http://127.0.0.1:8080/'; $ready = $false; for ($i = 0; $i -lt 40; $i++) { try { $response = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 2; if ($response.StatusCode -eq 200) { $ready = $true; break } } catch { Start-Sleep -Milliseconds 500 } }; if ($ready) { Start-Process $url } else { exit 1 }"
if errorlevel 1 (
    echo Backend did not start. Check the Currency Dashboard Backend window.
    pause
    exit /b 1
)

echo The browser should open automatically.
echo Keep the backend console window open while using the application.
exit /b 0
