#pragma once

#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>

#include <optional>

namespace Qv2ray::core::connection::serialization
{
    inline std::optional<QJsonArray> ReadSHA256Pins(const QStringList &values)
    {
        static const QRegularExpression hexPin(QRegularExpression::anchoredPattern("[0-9a-fA-F]{64}"));
        QJsonArray pins;
        for (auto value : values)
        {
            if (value.startsWith("sha256/"))
                value.remove(0, 7);
            const auto digest = hexPin.match(value).hasMatch()
                                    ? QByteArray::fromHex(value.toLatin1())
                                    : QByteArray::fromBase64(value.replace('-', '+').replace('_', '/').toLatin1(),
                                                             QByteArray::AbortOnBase64DecodingErrors);
            if (digest.size() != 32)
                return std::nullopt;
            pins.append(QString::fromLatin1(digest.toBase64()));
        }
        return pins;
    }
}
