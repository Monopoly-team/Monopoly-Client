#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QQueue>
#include <QUrl>

class WebPublisher : public QObject
{
public:
    WebPublisher(const char* setting, const QString& defaultUrl, bool retry, QObject* parent);
    void put(const QString& path, const QJsonObject& payload);
    void remove(const QString& path);

private:
    struct Operation
    {
        QString path;
        QByteArray body;
        bool remove = false;
    };

    void sendNext();

    QNetworkAccessManager network_;
    QUrl baseUrl_;
    QQueue<Operation> pending_;
    bool retry_;
    bool busy_ = false;
};

