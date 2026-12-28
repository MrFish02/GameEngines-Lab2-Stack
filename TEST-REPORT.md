# Проверка сборки

- UE 5.9.0, MSVC 14.52, SDK 10.0.26100.0.
- BuildCookRun: BUILD SUCCESSFUL, exit 0.
- Windows executable: обычный запуск, графический backend PCD3D_SM5, окно отвечало.
- Пакетный автоматический тест: -StackTest, launcher exit 0.
- Результат: PASS: perfect, cut, falling chip, pause, miss, restart, 30-block win.
- Скриншот теста получен из реального приложения; в чистый исходный репозиторий не добавлялся.
Автотест проверяет код игрового состояния, не заменяет ручное прохождение.
