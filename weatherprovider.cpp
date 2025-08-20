#include "weatherprovider.h"
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

WeatherProvider::WeatherProvider(QObject* parent) : QObject(parent) {
    // автообновление каждые 10 минут
    QTimer* t = new QTimer(this);
    t->setInterval(10*60*1000);
    connect(t, &QTimer::timeout, this, &WeatherProvider::refresh);
    t->start();

    QTimer::singleShot(1000, this, &WeatherProvider::refresh);
}

void WeatherProvider::refresh() {
    // Авто-гео по IP (без ключа)
    QNetworkRequest req(QUrl("http://wttr.in/?format=j1"));
    req.setHeader(QNetworkRequest::UserAgentHeader, "CyberUI/1.0");
    auto* rep = m_net.get(req);
    connect(rep, &QNetworkReply::finished, this, [this, rep]{
        WeatherInfo info;
        rep->deleteLater();
        if (rep->error() != QNetworkReply::NoError) {
            emit updated(info);
            return;
        }
        auto data = rep->readAll();
        auto doc = QJsonDocument::fromJson(data);
        if (!doc.isObject()) { emit updated(info); return; }
        auto obj = doc.object();

        // пробуем вытащить текущую погоду
        auto currentArr = obj.value("current_condition").toArray();
        if (!currentArr.isEmpty()) {
            auto cc = currentArr.first().toObject();
            info.tempC = cc.value("temp_C").toString().toDouble();
            auto wdescArr = cc.value("weatherDesc").toArray();
            if (!wdescArr.isEmpty())
                info.desc = wdescArr.first().toObject().value("value").toString();
        }
        // Локация
        auto nearest = obj.value("nearest_area").toArray();
        if (!nearest.isEmpty()) {
            auto n0 = nearest.first().toObject();
            auto area = n0.value("areaName").toArray();
            auto region = n0.value("region").toArray();
            auto country= n0.value("country").toArray();
            QString a = (!area.isEmpty()? area.first().toObject().value("value").toString() : "");
            QString r = (!region.isEmpty()? region.first().toObject().value("value").toString() : "");
            QString c = (!country.isEmpty()?country.first().toObject().value("value").toString() : "");
            info.location = QString("%1, %2, %3").arg(a, r, c).trimmed();
        }
        info.ok = true;
        m_last = info;
        emit updated(info);
    });
}
