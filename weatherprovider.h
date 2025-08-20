#ifndef WEATHERPROVIDER_H
#define WEATHERPROVIDER_H

#endif // WEATHERPROVIDER_H

#pragma once
#include <QObject>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QJsonObject>

struct WeatherInfo {
    bool ok = false;
    QString location;
    QString desc;
    double tempC = 0.0;
};

class WeatherProvider : public QObject {
    Q_OBJECT
public:
    explicit WeatherProvider(QObject* parent=nullptr);
    WeatherInfo last() const { return m_last; }
signals:
    void updated(const WeatherInfo& info);
public slots:
    void refresh(); // дергает wttr.in
private:
    QNetworkAccessManager m_net;
    WeatherInfo m_last;
};
