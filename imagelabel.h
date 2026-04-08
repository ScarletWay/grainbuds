/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (imagelabel.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef IMAGELABEL_H
#define IMAGELABEL_H
#include "QtGui"
#include "QLabel"
#include "stable.h"
#include "QEvent"
#include "QRgb"
#include "QFont"
#include "QFontMetrics"

class ImageLabel : public QLabel
{
    Q_OBJECT

public:
    ImageLabel(QWidget *parent=Q_NULLPTR);

protected:
    //bool event(QEvent *event);
    void enterEvent(QEvent *event);
    void leaveEvent(QEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void paintEvent(QPaintEvent *event);

private:
    bool _isMouseEnter = false;
    QPoint currPos;
    QRgb curCol = 0;
};

#endif // IMAGELABEL_H
