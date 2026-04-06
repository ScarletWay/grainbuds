/**************************************************************************
**
** Copyright (C) 2026 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (licensedialog.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "licensedialog.h"
#include "ui_licensedialog.h"
#include "licensemanager.h"
#include "licensetimeguard.h"
#include <QCloseEvent>
#include <QMessageBox>
#include "libs/log4qt/inc.h"

LicenseDialog::LicenseDialog(LicenseManager *licenseManager,
                             LicenseTimeGuard *timeGuard,
                             QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LicenseDialog)
    , _licenseManager(licenseManager)
    , _timeGuard(timeGuard)
{
    ui->setupUi(this);

    // Non-closable, always on top, no close button
    setWindowFlags(Qt::Window | Qt::CustomizeWindowHint | Qt::WindowTitleHint
                   | Qt::WindowStaysOnTopHint);

    ui->lblMachineId->setText(QStringLiteral("机器码: %1")
                                  .arg(_licenseManager->machineIdShort()));

    connect(ui->btnActivate, &QPushButton::clicked, this, &LicenseDialog::onActivate);
    connect(ui->edtCode, &QLineEdit::returnPressed, this, &LicenseDialog::onActivate);
}

LicenseDialog::~LicenseDialog()
{
    delete ui;
}

void LicenseDialog::closeEvent(QCloseEvent *event)
{
    // Prevent closing the license window
    event->ignore();
}

void LicenseDialog::onActivate()
{
    QString code = ui->edtCode->text().trimmed();
    if (code.isEmpty())
        return;

    SP_LOG_INFO(QString("LicenseDialog::onActivate - attempting activation, machine [%1]")
                .arg(_licenseManager->machineIdShort()));

    if (_licenseManager->activate(code)) {
        if (!_timeGuard->recordActivationTime()) {
            SP_LOG_WARN("LicenseDialog::onActivate - time guard rejected activation");
            ui->lblError->setText(QStringLiteral(
                "系统环境异常，请联系供应商。"));
            return;
        }
        SP_LOG_INFO("LicenseDialog::onActivate - activation successful");
        _activated = true;
        emit activated();
    } else {
        SP_LOG_WARN("LicenseDialog::onActivate - invalid license code entered");
        ui->lblError->setText(QStringLiteral(
            "无效的授权码，请重新输入。"));
    }
}
