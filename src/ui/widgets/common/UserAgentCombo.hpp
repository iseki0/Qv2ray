#pragma once

#include <QComboBox>

inline void SetUserAgentComboText(QComboBox *combo, const QString &userAgent)
{
    combo->setEditText(userAgent);
    combo->setToolTip(userAgent);
}

inline void SetupUserAgentCombo(QComboBox *combo)
{
    combo->setEditable(true);
    combo->setInsertPolicy(QComboBox::NoInsert);
    combo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    combo->setMinimumContentsLength(24);
    combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    combo->addItems({ "Qv2ray/$VERSION WebRequestHelper",
                      "Mozilla/5.0 (X11; Linux x86_64; rv:77.0) Gecko/20100101 Firefox/77.0",
                      "Shadowrocket/3378 CFNetwork/3826.400.120 Darwin/24.3.0 iPhone16,1",
                      QString{} });
    QObject::connect(combo, &QComboBox::activated, combo, [combo](int index) { combo->setEditText(combo->itemText(index)); });
    QObject::connect(combo, &QComboBox::editTextChanged, combo, &QComboBox::setToolTip);
}
