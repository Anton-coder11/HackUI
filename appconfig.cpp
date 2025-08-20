#include "appconfig.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

QString AppConfigIO::configDir() {
    auto base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(base);
    return base;
}

QString AppConfigIO::configPath() {
    return configDir() + "/config.json";
}

AppConfig AppConfigIO::load() {
    AppConfig cfg;
    QFile f(configPath());
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return cfg;
    auto doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return cfg;
    auto obj = doc.object();
    cfg.userName = obj.value("userName").toString();
    cfg.isValid = !cfg.userName.isEmpty();
    return cfg;
}

bool AppConfigIO::save(const AppConfig& cfg) {
    QJsonObject obj;
    obj["userName"] = cfg.userName;
    QJsonDocument doc(obj);
    QFile f(configPath());
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(doc.toJson(QJsonDocument::Indented));
    return true;
}
