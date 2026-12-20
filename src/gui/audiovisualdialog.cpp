#include "audiovisualdialog.h"
#include "localization.h"

#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

namespace battleships::visual {

std::optional<preferences::AudioVisual> editPreferences(
    QWidget *parent, const preferences::AudioVisual &current)
{
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("audiovisualDialog"));
    dialog.setWindowTitle(i18n::text("av.title"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *sound = new QCheckBox(i18n::text("av.sound"), &dialog);
    sound->setObjectName(QStringLiteral("soundEnabled"));
    sound->setChecked(current.sound);
    layout->addWidget(sound);
    auto *volumeLabel = new QLabel(i18n::text("av.volume"), &dialog);
    auto *volume = new QSlider(Qt::Horizontal, &dialog);
    volume->setObjectName(QStringLiteral("masterVolume"));
    volume->setAccessibleName(i18n::text("av.volume"));
    volume->setRange(0,100);
    volume->setValue(current.volume);
    volume->setSingleStep(5);
    auto *percentage = new QLabel(&dialog);
    percentage->setMinimumWidth(42);
    const auto showVolume = [percentage](int value) {
        percentage->setText(QString::number(value) + QStringLiteral("%"));
    };
    showVolume(volume->value());
    QObject::connect(volume, &QSlider::valueChanged, &dialog, showVolume);
    volumeLabel->setBuddy(volume);
    auto *row = new QHBoxLayout;
    row->addWidget(volumeLabel);
    row->addWidget(volume,1);
    row->addWidget(percentage);
    layout->addLayout(row);
    auto *ambient = new QCheckBox(i18n::text("av.ambient"), &dialog);
    ambient->setObjectName(QStringLiteral("ambientEnabled"));
    ambient->setChecked(current.ambient);
    layout->addWidget(ambient);
    auto *animations = new QCheckBox(i18n::text("av.animations"), &dialog);
    animations->setObjectName(QStringLiteral("animationsEnabled"));
    animations->setChecked(current.animations);
    layout->addWidget(animations);
    const auto updateControls = [volume, ambient](bool enabled) {
        volume->setEnabled(enabled);
        ambient->setEnabled(enabled);
    };
    updateControls(sound->isChecked());
    QObject::connect(sound, &QCheckBox::toggled, &dialog, updateControls);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(i18n::text("common.ok"));
    buttons->button(QDialogButtonBox::Cancel)->setText(i18n::text("av.cancel"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.setMinimumWidth(400);
    if (dialog.exec() != QDialog::Accepted) return std::nullopt;
    return preferences::AudioVisual{sound->isChecked(), volume->value(),
        ambient->isChecked(), animations->isChecked()};
}

} // namespace battleships::visual
