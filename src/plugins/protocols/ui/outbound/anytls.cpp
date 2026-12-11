#include "anytls.hpp"

AnyTLSOutboundEditor::AnyTLSOutboundEditor(QWidget *parent) : Qv2rayPlugin::QvPluginEditor(parent)
{
    setupUi(this);
    setProperty("QV2RAY_INTERNAL_HAS_STREAMSETTINGS", true);
}

void AnyTLSOutboundEditor::SetHostAddress(const QString &address, int port)
{
    content["address"] = address;
    content["port"] = port;
}

QPair<QString, int> AnyTLSOutboundEditor::GetHostAddress() const
{
    return { content["address"].toString(), content["port"].toInt(443) };
}

void AnyTLSOutboundEditor::SetContent(const QJsonObject &source)
{
    content = source;
    passwordEdit->setText(source["password"].toString());
}

const QJsonObject AnyTLSOutboundEditor::GetContent() const
{
    auto settings = content;
    settings["password"] = passwordEdit->text();
    return settings;
}

void AnyTLSOutboundEditor::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslateUi(this);
}
