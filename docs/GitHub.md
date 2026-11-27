# Создание репозитория и загрузка AziBox

## Создание на сайте

1. Войдите в аккаунт GitHub и откройте https://github.com/new?name=AziBox_App&visibility=private.
2. В поле Owner выберите свой аккаунт. В Repository name укажите `AziBox_App`.
3. Выберите Private. Не включайте добавление README, .gitignore и лицензии: файлы проекта подготовлены локально.
4. Нажмите Create repository и скопируйте адрес созданной страницы.

## Отправка подготовленного проекта

В каталоге AziBox уже должен находиться локальный Git-репозиторий с проверенным первым коммитом. Для аккаунта NikitaPut и названия AziBox_App команды следующие:

```bash
git remote add origin git@github.com:NikitaPut/AziBox_App.git
git push -u origin main
```

Если origin уже настроен на этот адрес, повторно добавлять его не нужно — выполните только push. Не используйте принудительный push. Если в удалённом репозитории уже появились файлы, сначала сравните его историю с локальным коммитом.

После отправки откройте GitHub и проверьте каталоги firmware, mobile и releases. Установщик Android и готовые прошивки находятся в releases; исходники — в firmware и mobile.

## Что исключено из загрузки

Индивидуальные pairing.json и pairing.png, резервные копии flash, ключи подписи, локальные SDK, зависимости node_modules, кэши сборки и закупочные материалы. Обычный `.gitignore` не удаляет уже опубликованные секреты из истории, поэтому перед первым коммитом нужно проверить именно подготовленный список файлов.

APK имеет размер около 59 МиБ и передаётся через Git. Веб-загрузка отдельного файла ограничена 25 МиБ, поэтому для этого APK кнопка Upload files не подходит. Для дальнейшего распространения бинарных файлов можно использовать GitHub Releases.

Официальные справки GitHub: [создание репозитория](https://docs.github.com/en/repositories/creating-and-managing-repositories/creating-a-new-repository), [ограничения файлов и бинарные выпуски](https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-large-files-on-github).
