// Copyright (C) 2019 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RIGHTPANEL_H
#define RIGHTPANEL_H

#include <QVariant>
#include <QWidget>

namespace Dtk::Widget {
class DBlurEffectWidget;
}

/*******************************************************************************
 1. @类名:    RightPanel
 2. @作者:    ut000610 daizhengwen
 3. @日期:    2020-08-11
 4. @说明:
*******************************************************************************/

class RightPanel : public QWidget
{
    Q_OBJECT
public:
    explicit RightPanel(QWidget *parent = nullptr);

    /**
     * @brief 处理隐藏事件
     * @author ut001121 张猛
     * @param event 隐藏事件
     */
    void hideEvent(QHideEvent *event) override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    /**
     * @brief 侧边栏被固定在深/浅色主题下的遮罩透明度
     */
    int backdropMaskAlpha() const;
    /**
     * @brief 按当前主题更新磨砂层的遮罩颜色与透明度
     */
    void updateBackdropBlur(const QVariant &alpha = QVariant());
    /**
     * @brief 让磨砂层跟随侧边栏大小
     */
    void resizeBackdropBlur();

    Dtk::Widget::DBlurEffectWidget *m_backdropBlur = nullptr;

public slots:
    /**
     * @brief 动画显示
     * @author ut000610 daizhengwen
     */
    void showAnim();
    /**
     * @brief 动画隐藏
     * @author ut000610 daizhengwen
     */
    void hideAnim();

};

#endif  // RIGHTPANEL_H
