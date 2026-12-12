#include "Common.hpp"
#include "core/connection/Serialization.hpp"

#define CATCH_CONFIG_MAIN
#include "catch.hpp"

TEST_CASE("AnyTLS share links use the V2Fly outbound format")
{
    QvTestApplication app;
    QString alias;
    QString error;
    const auto pin = QString::fromLatin1(QByteArray(32, '\xff').toBase64());
    const auto link = "anytls://p%40ss%3Aword%2520@[2001:db8::1]/?sni=proxy.example&insecure=1&hpkp=sha256/" +
                      QUrl::toPercentEncoding(pin) + "#Test%20%25%20node";
    const auto connections = ConvertConfigFromString(link, &alias, &error);
    REQUIRE(error.isEmpty());
    REQUIRE(connections.size() == 1);
    REQUIRE(alias == "Test % node");

    const auto &config = connections.first().second;
    INFO("V2Fly config: " << QJsonDocument(config).toJson(QJsonDocument::Compact).toStdString());
    const auto outbound = config["outbounds"].toArray().first().toObject();
    REQUIRE(outbound["protocol"].toString() == "anytls");
    const auto settings = outbound["settings"].toObject();
    REQUIRE(settings["address"].toString() == "2001:db8::1");
    REQUIRE(settings["port"].toInt() == 443);
    REQUIRE(settings["password"].toString() == "p@ss:word%20");

    const auto stream = StreamSettingsObject::fromJson(outbound["streamSettings"].toObject());
    REQUIRE(stream.network == "tcp");
    REQUIRE(stream.security == "tls");
    REQUIRE(stream.tlsSettings.serverName == "proxy.example");
    REQUIRE_FALSE(stream.tlsSettings.allowInsecure);
    REQUIRE(stream.tlsSettings.allowInsecureIfPinnedPeerCertificate);
    REQUIRE(stream.tlsSettings.pinnedPeerCertificatePublicKeySha256 == QList<QString>{ pin });
    REQUIRE(StreamSettingsObject::fromJson(stream.toJson()) == stream);

    QString exportedAlias;
    const auto exported = ConvertConfigToString(alias, QString{}, config);
    const auto restored = ConvertConfigFromString(exported, &exportedAlias, &error);
    REQUIRE(error.isEmpty());
    REQUIRE(restored.size() == 1);
    REQUIRE(exportedAlias == alias);
    REQUIRE(restored.first().second == config);
}

TEST_CASE("Invalid AnyTLS links cannot silently discard a pin")
{
    QvTestApplication app;
    QString alias;
    QString error;
    for (const auto *link : { "anytls://password@example.org/?insecure=1&hpkp=invalid",
                              "anytls://password@example.org:0/",
                              "anytls://example.org/" })
    {
        REQUIRE(ConvertConfigFromString(link, &alias, &error).isEmpty());
        REQUIRE_FALSE(error.isEmpty());
    }
}

TEST_CASE("AnyTLS converts a hexadecimal public key pin to V2Fly Base64")
{
    QvTestApplication app;
    QString alias, error;
    const QByteArray digest(32, '\xaf');
    const auto link = QString("anytls://password@example.org/?sni=example.org&insecure=0&hpkp=%1#Node")
                          .arg(QString::fromLatin1(digest.toHex()));
    const auto connections = ConvertConfigFromString(link, &alias, &error);
    REQUIRE(error.isEmpty());
    REQUIRE(connections.size() == 1);
    const auto tls = QJsonIO::GetValue(connections.first().second, "outbounds", 0, "streamSettings", "tlsSettings").toObject();
    REQUIRE(tls["pinnedPeerCertificatePublicKeySha256"].toArray() == QJsonArray{ QString::fromLatin1(digest.toBase64()) });
    REQUIRE_FALSE(tls["allowInsecure"].toBool());
    REQUIRE_FALSE(tls["allowInsecureIfPinnedPeerCertificate"].toBool());
}

TEST_CASE("Shadowrocket AnyTLS uses the certificate fingerprint and preserves it through export")
{
    QvTestApplication app;
    QString alias, error;
    const QByteArray digest(32, '\x42');
    const auto link = QString("anytls://password@example.org/?insecure=0&hpkp=%1#Node").arg(QString::fromLatin1(digest.toHex()));
    const auto connections = ConvertConfigFromString(link, &alias, &error, nullptr, ShareLinkFormat::Shadowrocket);
    REQUIRE(error.isEmpty());
    REQUIRE(connections.size() == 1);
    const auto &config = connections.first().second;
    const auto stream = StreamSettingsObject::fromJson(QJsonIO::GetValue(config, "outbounds", 0, "streamSettings").toObject());
    REQUIRE_FALSE(stream.tlsSettings.allowInsecure);
    REQUIRE(stream.tlsSettings.allowInsecureIfPinnedPeerCertificate);
    REQUIRE(stream.tlsSettings.pinnedPeerCertificatePublicKeySha256.isEmpty());
    REQUIRE(stream.tlsSettings.pinnedPeerCertificateLeafSha256 == QList<QString>{ QString::fromLatin1(digest.toBase64()) });
    REQUIRE(StreamSettingsObject::fromJson(stream.toJson()) == stream);

    const auto exported = ConvertConfigToString(alias, QString{}, config);
    const auto restored = ConvertConfigFromString(exported, &alias, &error);
    REQUIRE(error.isEmpty());
    REQUIRE(restored.size() == 1);
    REQUIRE(restored.first().second == config);
}
