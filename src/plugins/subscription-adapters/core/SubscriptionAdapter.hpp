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

class BuiltinSubscriptionAdapterInterface : public SubscriptionInterface
{
  public:
    explicit BuiltinSubscriptionAdapterInterface() : SubscriptionInterface()
    {
        simple_base64 = std::make_shared<SimpleBase64Decoder>();
        automatic = std::make_shared<AutomaticSubscriptionDecoder>();
    }

    QList<Qv2rayPlugin::ProtocolInfoObject> SupportedSubscriptionTypes() const override
    {
        // "simple_base64" = magic value in Qv2ray main application
        return {
            ProtocolInfoObject{ "sip008", "Automatic (SIP008 or Base64)" }, //
            ProtocolInfoObject{ "simple_base64", "Basic Base64" } //
        };
    }

    std::shared_ptr<Qv2rayPlugin::SubscriptionDecoder> GetSubscriptionDecoder(const QString &type) const override
    {
        if (type == "simple_base64")
            return simple_base64;
        if (type == "sip008")
            return automatic;
        return nullptr;
    }

    std::shared_ptr<SubscriptionDecoder> simple_base64;
    std::shared_ptr<SubscriptionDecoder> automatic;
};
