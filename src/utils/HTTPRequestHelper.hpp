#pragma once

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <functional>
#include <optional>

namespace Qv2ray::common::network
{
    class NetworkRequestHelper : QObject
    {
        Q_OBJECT
        explicit NetworkRequestHelper(QObject *parent) : QObject(parent){};
        ~NetworkRequestHelper(){};

      public:
        static void AsyncHttpGet(const QString &url, std::function<void(const QByteArray &)> funcPtr,
                                 const std::optional<QString> &userAgent = std::nullopt);
        static QByteArray HttpGet(const QUrl &url, const std::optional<QString> &userAgent = std::nullopt);

      private:
        static void setAccessManagerAttributes(QNetworkRequest &request, QNetworkAccessManager &accessManager,
                                               const std::optional<QString> &userAgent);
        static void setHeader(QNetworkRequest &request, const QByteArray &key, const QByteArray &value);
    };
} // namespace Qv2ray::common::network

using namespace Qv2ray::common::network;
