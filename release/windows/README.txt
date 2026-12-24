CURRENCY DASHBOARD — WINDOWS x64

REQUIREMENTS
- Windows 10 or Windows 11, 64-bit.
- Internet connection to receive current exchange rates from the Bank of Russia.

START
1. Extract the complete ZIP archive to a normal folder.
2. Double-click start.bat.
3. Wait for the browser to open at http://127.0.0.1:8080.
4. Keep the "Currency Dashboard Backend" console window open.

STOP
Close the "Currency Dashboard Backend" console window.

NOTES
- Visual Studio, WSL2, CMake, Node.js and manual dependency installation are not required.
- The backend serves both the React interface and the API.
- If port 8080 is already in use, close the application using that port and run start.bat again.
- An internet connection is required because the application requests official rates from https://www.cbr.ru/.
- The application displays official Bank of Russia rates, not live exchange-market quotes.
