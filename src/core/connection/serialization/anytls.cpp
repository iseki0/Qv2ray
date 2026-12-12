#include "../Serialization.hpp"

#include "../Generation.hpp"

#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

namespace Qv2ray::core::connection::serialization::anytls
{
    CONFIGROOT Deserialize(const QString &link, QString *alias, QString *errMessage)
    {
        errMessage->clear();
        const QUrl url(link, QUrl::StrictMode);
        const auto address = url.host();
        const auto port = url.port(443);
        const auto password = url.userName(QUrl::FullyDecoded);
        if (!url.isValid() || url.scheme() != "anytls" || address.isEmpty() || port < 1 || port > 65535 ||
            password.isEmpty() || !url.password().isEmpty())
        {
            *errMessage = QObject::tr("Invalid AnyTLS link. A server address, valid port and password are required.");
            return CONFIGROOT{};
        }

        const QUrlQuery query(url);
        const auto insecure = query.queryItemValue("insecure");
        if (!insecure.isEmpty() && insecure != "0" && insecure != "1")
        {
            *errMessage = QObject::tr("Invalid AnyTLS link. The insecure option must be 0 or 1.");
            return CONFIGROOT{};
        }

        QJsonArray pins;
        const static QRegularExpression hexPin(QRegularExpression::anchoredPattern("[0-9a-fA-F]{64}"));
        for (auto pin : query.allQueryItemValues("hpkp", QUrl::FullyDecoded))
        {
            if (pin.startsWith("sha256/"))
                pin.remove(0, 7);
            QByteArray digest;
            if (hexPin.match(pin).hasMatch())
            {
                digest = QByteArray::fromHex(pin.toLatin1());
            }
            else
            {
                const auto base64 = pin.replace('-', '+').replace('_', '/').toLatin1();
                digest = QByteArray::fromBase64(base64, QByteArray::AbortOnBase64DecodingErrors);
            }
            if (digest.size() != 32)
            {
                *errMessage = QObject::tr("Invalid AnyTLS link. The server public key pin must be a SHA-256 digest in hex or Base64.");
                return CONFIGROOT{};
            }
            pins.append(QString::fromLatin1(digest.toBase64()));
        }

        QJsonObject tls{ { "allowInsecure", insecure == "1" && pins.isEmpty() } };
        const auto serverName = query.queryItemValue("sni", QUrl::FullyDecoded);
        if (!serverName.isEmpty())
            tls["serverName"] = serverName;
        if (!pins.isEmpty())
        {
            tls["pinnedPeerCertificatePublicKeySha256"] = pins;
            tls["allowInsecureIfPinnedPeerCertificate"] = insecure == "1";
        }

        const OUTBOUNDSETTING settings{ QJsonObject{ { "address", address }, { "port", port }, { "password", password } } };
        const QJsonObject stream{ { "network", "tcp" }, { "security", "tls" }, { "tlsSettings", tls } };
        const auto outbound = GenerateOutboundEntry(OUTBOUND_TAG_PROXY, "anytls", settings, stream);
        const auto name = url.fragment(QUrl::FullyDecoded);
        if (!name.isEmpty())
            *alias = name;
        else if (alias->isEmpty())
            *alias = address;
        CONFIGROOT root;
        root["outbounds"] = QJsonArray{ outbound };
        return root;
    }

    QString Serialize(const QJsonObject &stream, const QJsonObject &settings, const QString &alias)
    {
        QUrl url;
        url.setScheme("anytls");
        url.setHost(settings["address"].toString());
        url.setPort(settings["port"].toInt(443));
        url.setUserName(settings["password"].toString(), QUrl::DecodedMode);
        url.setPath("/");
        url.setFragment(alias, QUrl::DecodedMode);

        const auto tls = stream["tlsSettings"].toObject();
        QUrlQuery query;
        const auto serverName = tls["serverName"].toString();
        if (!serverName.isEmpty())
            query.addQueryItem("sni", QUrl::toPercentEncoding(serverName));
        const auto pins = tls["pinnedPeerCertificatePublicKeySha256"].toArray();
        if (tls["allowInsecure"].toBool() || (!pins.isEmpty() && tls["allowInsecureIfPinnedPeerCertificate"].toBool()))
            query.addQueryItem("insecure", "1");
        for (const auto &pin : pins)
            query.addQueryItem("hpkp", QUrl::toPercentEncoding(pin.toString()));
        url.setQuery(query);
        return url.toString(QUrl::FullyEncoded);
    }
} // namespace Qv2ray::core::connection::serialization::anytls
