/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensedialog.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef LICENSEDIALOG_H
#define LICENSEDIALOG_H

#include <QWidget>

namespace Ui {
class LicenseDialog;
}

class LicenseManager;
class LicenseTimeGuard;

class LicenseDialog : public QWidget
{
    Q_OBJECT

public:
    explicit LicenseDialog(LicenseManager *licenseManager,
                           LicenseTimeGuard *timeGuard,
                           QWidget *parent = nullptr);
    ~LicenseDialog();

    bool isActivated() const { return _activated; }

signals:
    void activated();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void onActivate();

    Ui::LicenseDialog *ui;
    LicenseManager *_licenseManager;
    LicenseTimeGuard *_timeGuard;
    bool _activated = false;
};

#endif // LICENSEDIALOG_H
