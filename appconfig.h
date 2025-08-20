#ifndef APPCONFIG_H
#define APPCONFIG_H

#endif // APPCONFIG_H
#pragma once
#include <QString>

struct AppConfig {
    QString userName;
    bool isValid = false;
};

class AppConfigIO {
public:
    static QString configDir();      // системный каталог AppData для приложения
    static QString configPath();     // путь к config.json
    static AppConfig load();
    static bool save(const AppConfig& cfg);
};
