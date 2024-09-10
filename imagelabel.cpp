/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (imagelabel.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "imagelabel.h"

ImageLabel::ImageLabel(QWidget *parent):QLabel(parent)
{
    // set it to false
    setMouseTracking(false);
}

void ImageLabel::enterEvent(QEvent *event)
{
    _isMouseEnter = true;
}

void ImageLabel::leaveEvent(QEvent *event)
{
    _isMouseEnter = false;
    emit repaint();
}

void ImageLabel::mouseMoveEvent(QMouseEvent * event)
{
    if(_isMouseEnter)
    {
        //_isMouseEnter = true;
        currPos = event->pos();
        if(this->pixmap() != nullptr)
        {
            QImage img = this->pixmap()->toImage();
            curCol = img.pixel(currPos);
            emit repaint();
        }
    }
}

void ImageLabel::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    if( _isMouseEnter)
    {
        QPainter painter(this);

        QPoint loc = currPos;
        if(currPos.x() > 1100)
            loc.setX(currPos.x() - 150);
        else
            loc.setX(currPos.x() + 10);


        if(loc.y() < 20)
            loc.setY(currPos.y() + 25);
        else if(loc.y() > 940)
            loc.setY(currPos.y() - 25);
        else
            loc.setY(currPos.y() + 10);

        QString rgbText = QString("%1,%2:%3,%4,%5").arg(currPos.x())
                .arg(currPos.y()).arg(qRed(curCol)).arg(qGreen(curCol))
                .arg(qBlue(curCol));

        QFontMetrics fm(this->font());
        QSize sizeText = fm.size(Qt::TextSingleLine, rgbText);
        QImage imgText(sizeText,QImage::Format_Grayscale8);
        imgText.fill(0);
        QPainter textPainter(&imgText);
        QPen rectPen(Qt::white);
        textPainter.setPen(rectPen);
        QRect textRect = textPainter.boundingRect(imgText.rect(),Qt::AlignCenter, rgbText);
        textPainter.drawText(textRect,rgbText);

        painter.drawImage(loc,imgText);
    }
}
