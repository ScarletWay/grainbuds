/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (settingsdialog.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "settingsdialog.h"
#include "ui_settingsdialog.h"
#include "licensemanager.h"

SettingsDialog::SettingsDialog(LicenseManager *licenseManager, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog)
    , _licenseManager(licenseManager)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    // Button groups to keep left/right radio buttons independent
    _groupLeft = new QButtonGroup(this);
    _groupLeft->addButton(ui->radioNoSaveLeft);
    _groupLeft->addButton(ui->radioSaveDefectLeft);
    _groupLeft->addButton(ui->radioSaveAllLeft);

    _groupRight = new QButtonGroup(this);
    _groupRight->addButton(ui->radioNoSaveRight);
    _groupRight->addButton(ui->radioSaveDefectRight);
    _groupRight->addButton(ui->radioSaveAllRight);

    // Left camera radio button connections
    connect(ui->radioNoSaveLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeLeftChanged(ImageSave_None);
    });
    connect(ui->radioSaveDefectLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeLeftChanged(ImageSave_DefectOnly);
    });
    connect(ui->radioSaveAllLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeLeftChanged(ImageSave_All);
    });

    // Right camera radio button connections
    connect(ui->radioNoSaveRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeRightChanged(ImageSave_None);
    });
    connect(ui->radioSaveDefectRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeRightChanged(ImageSave_DefectOnly);
    });
    connect(ui->radioSaveAllRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) emit imageSaveModeRightChanged(ImageSave_All);
    });

    // Default: don't save for both cameras
    ui->radioNoSaveLeft->setChecked(true);
    ui->radioNoSaveRight->setChecked(true);

    refreshLicenseInfo();
}

SettingsDialog::~SettingsDialog()
{
    delete ui;
}

ImageSaveMode SettingsDialog::imageSaveModeLeft() const
{
    if (ui->radioSaveAllLeft->isChecked())
        return ImageSave_All;
    if (ui->radioSaveDefectLeft->isChecked())
        return ImageSave_DefectOnly;
    return ImageSave_None;
}

ImageSaveMode SettingsDialog::imageSaveModeRight() const
{
    if (ui->radioSaveAllRight->isChecked())
        return ImageSave_All;
    if (ui->radioSaveDefectRight->isChecked())
        return ImageSave_DefectOnly;
    return ImageSave_None;
}

void SettingsDialog::refreshLicenseInfo()
{
    if (!_licenseManager) {
        ui->lblLicenseStatus->setText(QStringLiteral("状态: 未知"));
        ui->lblLicenseExpire->setText(QStringLiteral("到期日: --"));
        ui->lblLicenseDays->setText(QStringLiteral("剩余天数: --"));
        return;
    }

    LicenseManager::LicenseStatus st = _licenseManager->checkLicense();
    switch (st) {
    case LicenseManager::Forever:
        ui->lblLicenseStatus->setStyleSheet("color: green; font-weight: bold;");
        ui->lblLicenseStatus->setText(QStringLiteral("状态: 永久授权"));
        ui->lblLicenseExpire->setText(QStringLiteral("到期日: 无"));
        ui->lblLicenseDays->setText(QStringLiteral("剩余天数: 永久"));
        break;
    case LicenseManager::Valid: {
        QDate exp = _licenseManager->expireDate();
        int days = exp.isValid() ? QDate::currentDate().daysTo(exp) : 0;

        QString color = (days < 30) ? "red" : (days < 90) ? "orange" : "green";
        ui->lblLicenseStatus->setStyleSheet(QString("color: %1; font-weight: bold;").arg(color));
        ui->lblLicenseStatus->setText(QStringLiteral("状态: 有效"));
        ui->lblLicenseExpire->setText(QStringLiteral("到期日: %1").arg(exp.toString("yyyy-MM-dd")));
        ui->lblLicenseDays->setText(QStringLiteral("剩余天数: %1 天").arg(days));
        break;
    }
    case LicenseManager::Expired:
        ui->lblLicenseStatus->setStyleSheet("color: red; font-weight: bold;");
        ui->lblLicenseStatus->setText(QStringLiteral("状态: 已过期"));
        ui->lblLicenseExpire->setText(QStringLiteral("到期日: %1").arg(
            _licenseManager->expireDate().toString("yyyy-MM-dd")));
        ui->lblLicenseDays->setText(QStringLiteral("剩余天数: 0"));
        break;
    case LicenseManager::Invalid:
    default:
        ui->lblLicenseStatus->setStyleSheet("color: red; font-weight: bold;");
        ui->lblLicenseStatus->setText(QStringLiteral("状态: 无效"));
        ui->lblLicenseExpire->setText(QStringLiteral("到期日: --"));
        ui->lblLicenseDays->setText(QStringLiteral("剩余天数: --"));
        break;
    }
}
