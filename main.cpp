#include <QApplication>
#include "bootscreen.h"
#include "mainwindow.h"
#include "appconfig.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Загружаем конфиг
    auto cfg = AppConfigIO::load();

    // Показываем boot-экран
    BootScreen boot(cfg.userName);
    if (boot.exec() != QDialog::Accepted) {
        return 0;
    }

    // Если имени не было — сохраняем
    if (!cfg.isValid) {
        cfg.userName = boot.enteredName();
        cfg.isValid = !cfg.userName.isEmpty();
        if (cfg.isValid) AppConfigIO::save(cfg);
    }

    MainWindow w(cfg.userName.isEmpty()? boot.enteredName() : cfg.userName);
    w.show();

    return a.exec();
}
