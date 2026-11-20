#include "MainWindow.h"
#include <QApplication>

int main(int argc, char* argv[]) // Точка входа оконной версии.
{
    QApplication app(argc, argv); // Создаём приложение Qt до создания окна.
    MainWindow window;
    window.show(); // Показываем главное окно.
    return app.exec(); // Обрабатываем события до закрытия окна.
}
