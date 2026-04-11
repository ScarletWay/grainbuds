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
#include <QHBoxLayout>

static const QString levelLabels[] = {
    QStringLiteral("-4 光灭"),
    QStringLiteral("-3 残留"),
    QStringLiteral("-2 空"),
    QStringLiteral("-1 未知"),
    QStringLiteral("0 最优"),
    QStringLiteral("1 良"),
    QStringLiteral("2 中"),
    QStringLiteral("3 差")
};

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

    // Create level checkboxes for each camera
    createLevelCheckboxes(_levelsLeft,  ui->imageSaveLeftLayout,
                          &SettingsDialog::imageSaveLevelsLeftChanged);
    createLevelCheckboxes(_levelsRight, ui->imageSaveRightLayout,
                          &SettingsDialog::imageSaveLevelsRightChanged);

    // Radio-button presets — left camera
    connect(ui->radioNoSaveLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsLeft, LevelMask_None);
            emit imageSaveLevelsLeftChanged(LevelMask_None);
        }
    });
    connect(ui->radioSaveDefectLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsLeft, LevelMask_Defect);
            emit imageSaveLevelsLeftChanged(LevelMask_Defect);
        }
    });
    connect(ui->radioSaveAllLeft, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsLeft, LevelMask_All);
            emit imageSaveLevelsLeftChanged(LevelMask_All);
        }
    });

    // Radio-button presets — right camera
    connect(ui->radioNoSaveRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsRight, LevelMask_None);
            emit imageSaveLevelsRightChanged(LevelMask_None);
        }
    });
    connect(ui->radioSaveDefectRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsRight, LevelMask_Defect);
            emit imageSaveLevelsRightChanged(LevelMask_Defect);
        }
    });
    connect(ui->radioSaveAllRight, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            applyPreset(_levelsRight, LevelMask_All);
            emit imageSaveLevelsRightChanged(LevelMask_All);
        }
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

int SettingsDialog::imageSaveLevelMaskLeft() const
{
    return currentMask(_levelsLeft);
}

int SettingsDialog::imageSaveLevelMaskRight() const
{
    return currentMask(_levelsRight);
}

void SettingsDialog::createLevelCheckboxes(QCheckBox *boxes[], QLayout *insertAfter,
                                           void (SettingsDialog::*sig)(int))
{
    QHBoxLayout *row = new QHBoxLayout();
    row->addSpacing(20);  // indent to align under radio buttons

    for (int i = 0; i < LEVEL_COUNT; ++i) {
        boxes[i] = new QCheckBox(levelLabels[i], this);
        boxes[i]->setFont(QFont(QString(), 10));
        row->addWidget(boxes[i]);

        connect(boxes[i], &QCheckBox::toggled, this, [this, boxes, sig](bool) {
            emit (this->*sig)(currentMask(boxes));
        });
    }
    row->addStretch();

    // Insert the checkbox row right after the radio-button row in the main vertical layout
    QVBoxLayout *vbox = qobject_cast<QVBoxLayout*>(layout());
    if (vbox) {
        int idx = vbox->indexOf(insertAfter);
        if (idx >= 0)
            vbox->insertLayout(idx + 1, row);
        else
            vbox->addLayout(row);
    }
}

void SettingsDialog::applyPreset(QCheckBox *boxes[], int mask)
{
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        bool on = (mask & levelToBit(LEVEL_MIN + i)) != 0;
        boxes[i]->blockSignals(true);
        boxes[i]->setChecked(on);
        boxes[i]->blockSignals(false);
    }
}

int SettingsDialog::currentMask(QCheckBox * const boxes[]) const
{
    int mask = 0;
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        if (boxes[i]->isChecked())
            mask |= levelToBit(LEVEL_MIN + i);
    }
    return mask;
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
