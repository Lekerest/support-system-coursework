#include "MainWindow.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv); // Запускаем обработку событий Qt.
    MainWindow window;
    window.show();
    return app.exec();
}
