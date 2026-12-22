// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_GUI_RANGE_SLIDER_H
#define VCL_QT_GUI_RANGE_SLIDER_H

#include <QMouseEvent>
#include <QPainter>
#include <QWidget>

// Implementation adapted from https://github.com/ThisIsClark/Qt-RangeSlider,
// under this license:
//
// MIT License
//
// Copyright (c) 2019 ThisIsClark
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

namespace vcl::qt {

class RangeSlider : public QWidget
{
    Q_OBJECT
    Q_ENUMS(RangeSliderTypes)

public:
    enum Option {
        NoHandle      = 0x0,
        LeftHandle    = 0x1,
        RightHandle   = 0x2,
        DoubleHandles = LeftHandle | RightHandle
    };
    Q_DECLARE_FLAGS(Options, Option)

private:
    int             mMinimum             = 0;
    int             mMaximum             = 100;
    int             mLowerValue          = 0;
    int             mUpperValue          = 100;
    bool            mFirstHandlePressed  = false;
    bool            mSecondHandlePressed = false;
    bool            mRangePressed        = false;
    int             mRangeDragStartPos   = 0;
    int             mRangeDragStartLower = 0;
    int             mRangeDragStartUpper = 0;
    int             mInterval            = 100;
    int             mDelta               = 0;
    Qt::Orientation mOrientation         = Qt::Horizontal;
    Options         mType                = DoubleHandles;

public:
    RangeSlider(
        Qt::Orientation ori,
        Options         t      = DoubleHandles,
        QWidget*        parent = Q_NULLPTR);

    RangeSlider(QWidget* parent = Q_NULLPTR);

    QSize minimumSizeHint() const override;

    int minimum() const;
    int maximum() const;

    int lowerValue() const;
    int upperValue() const;

    void setMaximum(int max);
    void setMinimum(int min);

public slots:
    void setLowerValue(int lowerValue);
    void setUpperValue(int upperValue);
    void setRange(int min, int max);

signals:
    void lowerValueChanged(int lowerValue);
    void upperValueChanged(int upperValue);
    void rangeChanged(int min, int max);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

    QRectF firstHandleRect() const;
    QRectF secondHandleRect() const;
    QRectF handleRect(int value) const;

private:
    Q_DISABLE_COPY(RangeSlider)
    int validLength() const;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(RangeSlider::Options)

} // namespace vcl::qt

#endif // VCL_QT_GUI_RANGE_SLIDER_H
