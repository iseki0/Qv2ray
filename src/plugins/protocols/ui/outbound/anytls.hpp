#pragma once

#include "QvGUIPluginInterface.hpp"
#include "ui_anytls.h"

class AnyTLSOutboundEditor
    : public Qv2rayPlugin::QvPluginEditor
    , private Ui::AnyTLSOutboundEditor
{
    Q_OBJECT

  public:
    explicit AnyTLSOutboundEditor(QWidget *parent = nullptr);
    void SetHostAddress(const QString &address, int port) override;
    QPair<QString, int> GetHostAddress() const override;
    void SetContent(const QJsonObject &source) override;
    const QJsonObject GetContent() const override;

  protected:
    void changeEvent(QEvent *event) override;
};
