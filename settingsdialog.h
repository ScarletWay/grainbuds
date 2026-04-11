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
#include <QCheckBox>

class LicenseManager;

namespace Ui {
class SettingsDialog;
}

// Image-save level bitmask helpers.
// Algo levels -4..3 are mapped to bits 0..7: bit = level + 4.
inline int levelToBit(int level) { return 1 << (level + 4); }

// Preset masks
static const int LevelMask_None   = 0x00;
static const int LevelMask_Defect = levelToBit(-3) | levelToBit(-1)
                                  | levelToBit(1)  | levelToBit(2) | levelToBit(3); // 0xEA
static const int LevelMask_All    = 0xFF;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    static constexpr int LEVEL_MIN = -4;
    static constexpr int LEVEL_MAX =  3;
    static constexpr int LEVEL_COUNT = LEVEL_MAX - LEVEL_MIN + 1; // 8

    explicit SettingsDialog(LicenseManager *licenseManager, QWidget *parent = nullptr);
    ~SettingsDialog();

    int imageSaveLevelMaskLeft() const;
    int imageSaveLevelMaskRight() const;

signals:
    void imageSaveLevelsLeftChanged(int levelMask);
    void imageSaveLevelsRightChanged(int levelMask);

public slots:
    void refreshLicenseInfo();

private:
    void createLevelCheckboxes(QCheckBox *boxes[], QLayout *insertAfter,
                               void (SettingsDialog::*sig)(int));
    void applyPreset(QCheckBox *boxes[], int mask);
    int  currentMask(QCheckBox * const boxes[]) const;

    Ui::SettingsDialog *ui;
    LicenseManager *_licenseManager;
    QButtonGroup *_groupLeft;
    QButtonGroup *_groupRight;
    QCheckBox *_levelsLeft[LEVEL_COUNT];
    QCheckBox *_levelsRight[LEVEL_COUNT];
};

#endif // SETTINGSDIALOG_H
