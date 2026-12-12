#pragma once
#include "QvPluginProcessor.hpp"

#include <QRegularExpression>
#include <memory>

using namespace Qv2rayPlugin;

const inline QStringList SplitLines(const QString &_string)
{
    return _string.split(QRegularExpression("[\r\n]"), Qt::SplitBehaviorFlags::SkipEmptyParts);
}

class SimpleBase64Decoder : public Qv2rayPlugin::SubscriptionDecoder
{
  public:
    explicit SimpleBase64Decoder() : SubscriptionDecoder(){};
    SubscriptionDecodeResult DecodeData(const QByteArray &data) const override;
};

class AutomaticSubscriptionDecoder : public Qv2rayPlugin::SubscriptionDecoder
{
  public:
    SubscriptionDecodeResult DecodeData(const QByteArray &data) const override;
};

class SIP008Decoder : public Qv2rayPlugin::SubscriptionDecoder
{
  public:
    SubscriptionDecodeResult DecodeData(const QByteArray &data) const override;
};

class BuiltinSubscriptionAdapterInterface : public SubscriptionInterface
{
  public:
    explicit BuiltinSubscriptionAdapterInterface() : SubscriptionInterface()
    {
        automatic = std::make_shared<AutomaticSubscriptionDecoder>();
        sip008 = std::make_shared<SIP008Decoder>();
        simple_base64 = std::make_shared<SimpleBase64Decoder>();
    }

    QList<Qv2rayPlugin::ProtocolInfoObject> SupportedSubscriptionTypes() const override
    {
        // "simple_base64" = magic value in Qv2ray main application
        return {
            ProtocolInfoObject{ "auto", "Automatic" },             //
            ProtocolInfoObject{ "shadowrocket", "Shadowrocket" },  //
            ProtocolInfoObject{ "sip008", "SIP008" },               //
            ProtocolInfoObject{ "simple_base64", "Basic Base64" } //
        };
    }

    std::shared_ptr<Qv2rayPlugin::SubscriptionDecoder> GetSubscriptionDecoder(const QString &type) const override
    {
        if (type == "auto")
            return automatic;
        if (type == "sip008")
            return sip008;
        if (type == "simple_base64" || type == "shadowrocket")
            return simple_base64;
        return nullptr;
    }

    std::shared_ptr<SubscriptionDecoder> automatic;
    std::shared_ptr<SubscriptionDecoder> sip008;
    std::shared_ptr<SubscriptionDecoder> simple_base64;
};
