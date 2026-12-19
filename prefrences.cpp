#include "prefrences.h"
#include "ui_prefrences.h"

#include<QApplication>
#include<QSettings>
#include<QDebug>
#include<QColorDialog>

prefrences::prefrences(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::prefrences)
{
    ui->setupUi(this);

    loadSettings();

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &prefrences::onAccepted);
    connect(ui->colorSelect, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &prefrences::colorChanged);
    connect(ui->fontComboBox, &QFontComboBox::currentFontChanged, this, &prefrences::fontChanged);
    connect(ui->fontSizeSpinBox,static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &prefrences::fontValueChanged);
    connect(ui->opacitySlider, &QSlider::valueChanged, this, &prefrences::opacityValueChanged);
}

prefrences::~prefrences()
{
    delete ui;
}

void prefrences::loadSettings()
{
    QSettings settings;
    ui->colorSelect->setCurrentIndex(settings.value(QStringLiteral("Colour"), 7).toInt());
    ui->timeFormatSelect->setCurrentIndex(settings.value(QStringLiteral("TimeFormat"), 1).toInt());
    ui->showSecondsCheckBox->setChecked(settings.value(QStringLiteral("ShowSeconds"), false).toBool());
    ui->showTrayIconCheckBox->setChecked(settings.value(QStringLiteral("ShowTrayIcon"), false).toBool());
    QFont font(settings.value(QStringLiteral("Font"), QApplication::font().family()).toString());
    ui->fontComboBox->setCurrentFont(font);
    ui->fontSizeSpinBox->setValue(settings.value(QStringLiteral("FontSize"), 32).toInt());
    int opacity = qRound(settings.value(QStringLiteral("Opacity"), 1.0).toReal() * 100);
    ui->opacitySlider->setValue(opacity);
}

void prefrences::onAccepted()
{
    QSettings settings;
    settings.setValue("Colour", ui->colorSelect->currentIndex());
    settings.setValue("TimeFormat", ui->timeFormatSelect->currentIndex());
    settings.setValue("ShowSeconds", ui->showSecondsCheckBox->isChecked());
    settings.setValue("ShowTrayIcon", ui->showTrayIconCheckBox->isChecked());
    settings.setValue("Font", ui->fontComboBox->currentFont().toString());
    settings.setValue("FontSize", ui->fontSizeSpinBox->value());
    qreal opacity = static_cast<qreal>(ui->opacitySlider->value());
    opacity /= 100;
    settings.setValue("Opacity", opacity);
}
