#include "Common.hpp"
#include "base/models/QvConfigIdentifier.hpp"
#include "plugins/subscription-adapters/core/SubscriptionAdapter.hpp"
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
    customized.userAgent = "Shadowrocket/3378 CFNetwork/3826.400.120 Darwin/24.3.0 iPhone16,1";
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
    REQUIRE(requests[1].contains("\r\nuser-agent: shadowrocket/3378 cfnetwork/3826.400.120 darwin/24.3.0 iphone16,1\r\n"));
    REQUIRE(GlobalConfig.networkConfig.userAgent == "Test global User-Agent");
}

TEST_CASE("The default subscription parser accepts link lists and SIP008")
{
    const auto legacy = SubscriptionConfigObject::fromJson(QJsonObject{ { "address", "https://example.org" } });
    REQUIRE(legacy.type == "auto");
    const BuiltinSubscriptionAdapterInterface adapter;
    const auto decoder = adapter.GetSubscriptionDecoder(legacy.type);
    REQUIRE(decoder);

    const QStringList links{ "anytls://password@example.org:443/#node", "vless://user@example.org:443/#node2" };
    const auto plaintext = ("# Nodes\r\n" + links.join("\r\n")).toUtf8();
    const auto base64 = plaintext.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    REQUIRE(decoder->DecodeData(base64).links == links);
    REQUIRE(decoder->DecodeData(plaintext).links == links);
    REQUIRE(decoder->DecodeData("<html>Unauthorized</html>").links.isEmpty());

    const auto sip008 = R"({"version":1,"servers":[{"server":"example.org","server_port":443,"password":"test",
                                                   "method":"chacha20-ietf-poly1305","remarks":"node"}]})";
    const auto sip008Links = decoder->DecodeData(sip008).links;
    REQUIRE(sip008Links.size() == 1);
    REQUIRE(sip008Links.first().startsWith("ss://"));

    const auto explicitSIP008 = SubscriptionConfigObject::fromJson(QJsonObject{ { "type", "sip008" } });
    const auto sip008Decoder = adapter.GetSubscriptionDecoder(explicitSIP008.type);
    REQUIRE(sip008Decoder);
    REQUIRE(sip008Decoder->DecodeData(base64).links.isEmpty());
    REQUIRE(sip008Decoder->DecodeData(sip008).links == sip008Links);

    const auto base64Decoder = adapter.GetSubscriptionDecoder("simple_base64");
    REQUIRE(base64Decoder);
    REQUIRE(base64Decoder->DecodeData(base64).links == links);
    REQUIRE(base64Decoder->DecodeData(sip008).links.isEmpty());

    const auto shadowrocketDecoder = adapter.GetSubscriptionDecoder("shadowrocket");
    REQUIRE(shadowrocketDecoder);
    REQUIRE(shadowrocketDecoder->DecodeData(base64).links == links);
    REQUIRE(shadowrocketDecoder->DecodeData(plaintext).links == links);
}
