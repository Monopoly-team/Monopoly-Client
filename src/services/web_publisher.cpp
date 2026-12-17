#include "services/web_publisher.hpp"

#include <QDebug>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

WebPublisher::WebPublisher(const char* setting, const QString& defaultUrl, bool retry, QObject* parent)
    : QObject(parent), baseUrl_(qEnvironmentVariable(setting, defaultUrl)), retry_(retry)
{
}

void WebPublisher::put(const QString& path, const QJsonObject& payload)
{
    const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);
    if (!retry_ && !pending_.isEmpty() && pending_.back().path == path &&
        !pending_.back().remove)
    {
        pending_.back().body = body;
    }
    else
    {
        pending_.enqueue({path, body, false});
    }
    sendNext();
}

void WebPublisher::remove(const QString& path)
{
    if (!pending_.isEmpty() && pending_.back().path == path && !pending_.back().remove)
        pending_.removeLast();
    pending_.enqueue({path, {}, true});
    sendNext();
}

void WebPublisher::sendNext()
{
    if (busy_ || pending_.isEmpty() || baseUrl_.isEmpty())
        return;

    busy_ = true;
    const Operation operation = pending_.dequeue();
    QNetworkRequest request(baseUrl_.resolved(QUrl(operation.path)));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(4000);
    auto* reply = operation.remove ? network_.deleteResource(request) : network_.put(request, operation.body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, operation] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool failed = reply->error() != QNetworkReply::NoError;
        if (failed)
            qWarning() << "HTTP publication failed" << operation.path << status << reply->errorString();
        reply->deleteLater();

        if (retry_ && failed && (status == 0 || status >= 500 || status == 429))
        {
            pending_.prepend(operation);
            QTimer::singleShot(3000, this, [this] {
                busy_ = false;
                sendNext();
            });
            return;
        }

        busy_ = false;
        sendNext();
    });
}

