/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (settingsdialog.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QButtonGroup>

class LicenseManager;

namespace Ui {
class SettingsDialog;
}

// Image save mode — runtime only, not persisted to ini
enum ImageSaveMode {
    ImageSave_None = 0,     // don't save
    ImageSave_DefectOnly,   // only save defect images
    ImageSave_All           // save all images
};

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(LicenseManager *licenseManager, QWidget *parent = nullptr);
    ~SettingsDialog();

    ImageSaveMode imageSaveModeLeft() const;
    ImageSaveMode imageSaveModeRight() const;

signals:
    void imageSaveModeLeftChanged(ImageSaveMode mode);
    void imageSaveModeRightChanged(ImageSaveMode mode);

public slots:
    void refreshLicenseInfo();

private:
    Ui::SettingsDialog *ui;
    LicenseManager *_licenseManager;
    QButtonGroup *_groupLeft;
    QButtonGroup *_groupRight;
};

#endif // SETTINGSDIALOG_H
