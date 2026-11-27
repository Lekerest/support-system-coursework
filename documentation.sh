#!/bin/sh
set -eu
cd "$(dirname "$0")" # Запускаем Doxygen из каталога проекта.

doxygen Doxyfile # Создаём страницы и диаграммы по исходному коду.

# Переводим служебные подписи, оставшиеся в русском выводе Doxygen.
find reports/documentation -type f -name '*.html' -exec sed -i '' \
    -e 's/This browser is not able to show SVG: try Firefox, Chrome, Safari, or Opera instead\./Браузер не поддерживает SVG. Откройте отчёт в Firefox, Chrome, Safari или Opera./g' \
    -e 's/Validator \/ crawler helper/Служебная страница для проверки ссылок/g' \
    {} +
printf 'Документация: reports/documentation/index.html\n'
