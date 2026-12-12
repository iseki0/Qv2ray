#include "SubscriptionAdapter.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>
#include <QUrlQuery>
#include <algorithm>

static bool IsShareLink(const QString &line)
{
    static const QRegularExpression linkPattern(R"(^[a-z][a-z0-9+.-]*://)", QRegularExpression::CaseInsensitiveOption);
    return linkPattern.match(line.trimmed()).hasMatch();
}

QString SafeBase64Decode(QString string)
{
    QByteArray ba = string.replace(QChar('-'), QChar('+')).replace(QChar('_'), QChar('/')).toUtf8();
    ba.replace("\r", "").replace("\n", "").replace(" ", "").replace("\t", "");
    return QString::fromUtf8(QByteArray::fromBase64(ba, QByteArray::AbortOnBase64DecodingErrors));
}

QString SafeBase64Encode(const QString &string)
{
    QString base64 = string.toUtf8().toBase64();
    return base64.replace(QChar('+'), QChar('-')).replace(QChar('/'), QChar('_'));
}

// Simple Base64 Decoder
SubscriptionDecoder::SubscriptionDecodeResult SimpleBase64Decoder::DecodeData(const QByteArray &data) const
{
    auto source = QString::fromUtf8(data).trimmed();
    auto lines = SplitLines(source);
    if (std::none_of(lines.cbegin(), lines.cend(), IsShareLink))
        lines = SplitLines(SafeBase64Decode(source));
    //
    SubscriptionDecodeResult result;
    for (const auto &line : lines)
        if (IsShareLink(line))
            result.links.append(line);
    return result;
}

static SubscriptionDecoder::SubscriptionDecodeResult DecodeSIP008(const QJsonObject &root)
{
    const auto version = root["version"].toString();
    const auto username = root["username"].toString();
    const auto user_uuid = root["user_uuid"].toString();
    const auto servers = root["servers"].toArray();

    // ss://Y2hhY2hhMjAtaWV0Zi1wb2x5MTMwNTpwYXNzQGhvc3Q6MTIzNA/?plugin=plugin%3Bopt#sssip003

    SubscriptionDecoder::SubscriptionDecodeResult result;
#define GetVal(x) const auto x = serverObj[#x].toString()
    for (const auto &servVal : servers)
    {
        const auto serverObj = servVal.toObject();
        GetVal(server);
        GetVal(password);
        GetVal(method);
        GetVal(plugin);
        GetVal(plugin_opts);
        GetVal(remarks);
        GetVal(id);
        const auto server_port = serverObj["server_port"].toInt();
        bool isSIP003 = !plugin.isEmpty();
        const auto userInfo = SafeBase64Encode(method + ":" + password);
        //
        QUrl link;
        link.setScheme("ss");
        link.setUserInfo(userInfo);
        link.setHost(server);
        link.setPort(server_port);
        link.setFragment(remarks);
        if (isSIP003)
        {
            QUrlQuery q;
            q.addQueryItem("plugin", QUrl::toPercentEncoding(plugin + ";" + plugin_opts));
            link.setQuery(q);
        }
        result.links << link.toString(QUrl::FullyEncoded);
    }
#undef GetVal
    return result;
}

SubscriptionDecoder::SubscriptionDecodeResult SIP008Decoder::DecodeData(const QByteArray &data) const
{
    return DecodeSIP008(QJsonDocument::fromJson(data).object());
}

SubscriptionDecoder::SubscriptionDecodeResult AutomaticSubscriptionDecoder::DecodeData(const QByteArray &data) const
{
    const auto document = QJsonDocument::fromJson(data);
    if (document.isObject())
        return DecodeSIP008(document.object());
    return SimpleBase64Decoder{}.DecodeData(data);
}
