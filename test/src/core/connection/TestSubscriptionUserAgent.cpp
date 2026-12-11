#include "Common.hpp"
#include "base/models/QvConfigIdentifier.hpp"
#include "utils/HTTPRequestHelper.hpp"

#include <QEventLoop>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#define CATCH_CONFIG_MAIN
#include "catch.hpp"

TEST_CASE("Subscription User-Agent overrides persist and apply to HTTP requests")
{
    QvTestApplication app;
    GlobalConfig.networkConfig.proxyType = Qv2ray::base::config::Qv2rayConfig_Network::QVPROXY_NONE;
    GlobalConfig.networkConfig.userAgent = "Test global User-Agent";

    const auto legacy = SubscriptionConfigObject::fromJson(QJsonObject{ { "address", "http://example.org" } });
    REQUIRE_FALSE(legacy.overrideUserAgent);
    auto customized = legacy;
    customized.overrideUserAgent = true;
    customized.userAgent = "Shadowrocket";
    auto restored = SubscriptionConfigObject::fromJson(customized.toJson());
    REQUIRE(restored == customized);

    QTcpServer server;
    REQUIRE(server.listen(QHostAddress::LocalHost));
    QList<QByteArray> requests;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        auto *socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
            if (!socket->peek(socket->bytesAvailable()).contains("\r\n\r\n"))
                return;
            requests.append(socket->readAll().toLower());
            socket->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\nOK");
            socket->disconnectFromHost();
        });
    });

    const auto url = QString("http://127.0.0.1:%1/").arg(server.serverPort());
    REQUIRE(NetworkRequestHelper::HttpGet(QUrl(url)) == "OK");

    QByteArray result;
    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    NetworkRequestHelper::AsyncHttpGet(
        url,
        [&](const QByteArray &body) {
            result = body;
            loop.quit();
        },
        restored.userAgent);
    loop.exec();
    REQUIRE(result == "OK");
    REQUIRE(requests.size() == 2);
    REQUIRE(requests[0].contains("\r\nuser-agent: test global user-agent\r\n"));
    REQUIRE(requests[1].contains("\r\nuser-agent: shadowrocket\r\n"));
    REQUIRE(GlobalConfig.networkConfig.userAgent == "Test global User-Agent");
}
