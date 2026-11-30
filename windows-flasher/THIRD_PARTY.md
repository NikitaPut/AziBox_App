# Компоненты комплекта

Инструмент прошивки AziBox использует официальные Windows-сборки:

- **Python 3.12.10, embeddable package, AMD64.** [Загрузка Python](https://www.python.org/ftp/python/3.12.10/python-3.12.10-embed-amd64.zip). Лицензия находится в `runtime/LICENSE.txt`. В `python312._pth` добавлен путь к папке app; установка и pip не используются.
- **esptool 4.8.1, Windows x64, Espressif.** [Выпуск и исходники](https://github.com/espressif/esptool/releases/tag/v4.8.1). В комплект включены `vendor/esptool.exe`, исходный архив `vendor/esptool-source-4.8.1.zip`, лицензия `vendor/esptool-LICENSE.txt` и оригинальный `vendor/esptool-README.md`. Сам esptool не изменён.

Адреса и SHA-256 скачанных архивов записаны в components.json. Контрольные суммы распакованных файлов находятся в CHECKSUMS.txt. Из инструментов Espressif в программу входит только esptool; утилиты работы с eFuse не включены.

Интерфейс, управление очередью и резервными копиями находятся в app. Исходники прошивки AziBox расположены в firmware основного репозитория.
