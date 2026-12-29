// Copyright (C) 2019 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "rightpanel.h"
#include "utils.h"
#include "mainwindow.h"

//dtk
#include <DAnchors>
#include <DBlurEffectWidget>
#include <DTitlebar>

#ifdef DTKWIDGET_CLASS_DSizeMode
#include <DSizeMode>
#endif

//qt
#include <QPropertyAnimation>
#include <QLoggingCategory>
#include <QDebug>
#include <QPainter>
#include <QStyle>

Q_DECLARE_LOGGING_CATEGORY(views)

DWIDGET_USE_NAMESPACE

RightPanel::RightPanel(QWidget *parent) : QWidget(parent)
{
    qCDebug(views) << "RightPanel constructor entered";

    // hide by default.
    QWidget::hide();
    // Init theme panel.
    setFixedWidth(260);

    // 侧边栏浮在终端之上，用 DTK 的窗口内模糊把它身下的终端画面做成磨砂玻璃
    m_backdropBlur = new Dtk::Widget::DBlurEffectWidget(this);
    m_backdropBlur->setObjectName("SidebarBackdropBlur");
    m_backdropBlur->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_backdropBlur->setFocusPolicy(Qt::NoFocus);
    m_backdropBlur->setBlendMode(Dtk::Widget::DBlurEffectWidget::InWindowBlend);
    m_backdropBlur->setFull(true);
    m_backdropBlur->setBlurEnabled(true);
    m_backdropBlur->setRadius(24);
    updateBackdropBlur(backdropMaskAlpha());

    auto tint = new QVariantAnimation(this);
    tint->setObjectName("SidebarColorTransition");
    tint->setDuration(220);
    tint->setEasingCurve(QEasingCurve::OutCubic);
    setProperty("sidebarTint", backdropMaskAlpha());

    connect(tint, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
        setProperty("sidebarTint", value);
        updateBackdropBlur(value);
    });

    connect(DGuiApplicationHelper::instance(),
        &DGuiApplicationHelper::themeTypeChanged, this, [this, tint] {
        const qreal target = backdropMaskAlpha();

        if (tint->state() == QAbstractAnimation::Running && tint
                ->endValue().toReal() == target) {
            return;
        }

        tint->stop();
        if (!isVisible() || !style()->styleHint(QStyle::SH_Widget_Animate,
                nullptr, this)) {
            setProperty("sidebarTint", target);
            updateBackdropBlur(target);
            return;
        }
        tint->setStartValue(property("sidebarTint").toReal());
        tint->setEndValue(target);
        tint->start();
    });

#ifdef DTKWIDGET_CLASS_DSizeMode
    qCDebug(views) << "Branch: DTKWIDGET_CLASS_DSizeMode defined";
    // 布局模式变更时，刷新当前界面的布局，主要是按钮等高度调整等导致的效果不一致
    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::sizeModeChanged, this, [this](){
        qCDebug(views) << "Lambda: Size mode changed";
        QRect rect = geometry();
        // 50 - 40 = 10 px
        constexpr int offset = WIN_TITLE_BAR_HEIGHT - WIN_TITLE_BAR_HEIGHT_COMPACT;
        // 普通转紧凑模式时增加高度，反之则降低高度
        rect.setHeight(rect.height() + DSizeModeHelper::element(offset, -offset));
        setGeometry(rect);

        if (layout()) {
            qCDebug(views) << "Branch: Layout exists";
            layout()->invalidate();
            updateGeometry();
        }
    });
#endif
    qCDebug(views) << "RightPanel constructor finished";
}

void RightPanel::showAnim()
{
    qCDebug(views) << "RightPanel::showAnim() entered";

    QWidget::show();
    QWidget::raise();
    resizeBackdropBlur();

    QRect rect = geometry();
    QRect windowRect = window()->geometry();
    QPropertyAnimation *animation = new QPropertyAnimation(this, "geometry",this);
    animation->setDuration(250);
    animation->setEasingCurve(QEasingCurve::OutQuad);

    qCDebug(views) << "Calculating panel height";
    /***mod begin by ut001121 zhangmeng 20200918 修复BUG48374 全屏下插件被截断的问题***/
    int panelHeight = windowRect.height();
    MainWindow *w = Utils::getMainWindow(this);
    
    if (w && w->titlebar()->isVisible()) {
        qCDebug(views) << "Branch: Title bar is visible";

#ifdef DTKWIDGET_CLASS_DSizeMode
        panelHeight -= DSizeModeHelper::element(WIN_TITLE_BAR_HEIGHT_COMPACT, WIN_TITLE_BAR_HEIGHT);
#else
        panelHeight -= WIN_TITLE_BAR_HEIGHT;
#endif
    }

    animation->setStartValue(QRect(windowRect.width(), rect.y(), rect.width(), panelHeight));
    animation->setEndValue(QRect(windowRect.width() - rect.width(), rect.y(), rect.width(), panelHeight));
    /***mod end by ut001121***/
    
    qInfo() << "Starting show animation";
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void RightPanel::hideAnim()
{
    qCDebug(views) << "RightPanel::hideAnim() entered";

    // 隐藏状态不处理
    if (!isVisible()) {
        qCDebug(views) << "Branch: Widget not visible";
        return;
    }

    QRect rect = geometry();
    QRect windowRect = window()->geometry();
    
    QPropertyAnimation *animation = new QPropertyAnimation(this, "geometry", this);
    animation->setDuration(250);
    animation->setEasingCurve(QEasingCurve::OutQuad);

    qCDebug(views) << "Calculating panel height for hide";
    /***mod begin by ut001121 zhangmeng 20200918 修复BUG48374 全屏下插件被截断的问题***/
    int panelHeight = windowRect.height();
    MainWindow *w = Utils::getMainWindow(this);

    if (w && w->titlebar()->isVisible()) {
        qCDebug(views) << "Branch: Title bar is visible";
#ifdef DTKWIDGET_CLASS_DSizeMode
        panelHeight -= DSizeModeHelper::element(WIN_TITLE_BAR_HEIGHT_COMPACT, WIN_TITLE_BAR_HEIGHT);
#else
        panelHeight -= WIN_TITLE_BAR_HEIGHT;
#endif
    }

    animation->setStartValue(QRect(windowRect.width() - rect.width(), rect.y(), rect.width(), panelHeight));
    animation->setEndValue(QRect(windowRect.width(), rect.y(), rect.width(), panelHeight));
    /***mod end by ut001121***/

    /***mod begin by ut001121 zhangmeng 20200924 修复BUG49378***/
    //结束处理
    connect(animation, &QPropertyAnimation::finished, this, [ = ] {
        qCDebug(views) << "Lambda: Hide animation finished";
        //启用面板
        setEnabled(true);
        //隐藏面板
        hide();
    });

    //禁用面板
    setEnabled(false);

    //开始动画
    qInfo() << "Starting hide animation";
    animation->start(QAbstractAnimation::DeleteWhenStopped);
    /***mod end by ut001121***/
}

void RightPanel::hideEvent(QHideEvent *event)
{
    // qCDebug(views) << "RightPanel::hideEvent() entered";

    /***add begin by ut001121 zhangmeng 20200801 解决终端插件被隐藏时焦点回退到工作区的问题***/
    if (QApplication::focusWidget()) {
        // qCDebug(views) << "Branch: Focus widget exists";
        // 焦点控件的全局坐标
        QPoint focusPoint = QApplication::focusWidget()->mapToGlobal(QPoint(0, 0));
        // 焦点相对当前控件坐标
        focusPoint = mapFromGlobal(focusPoint);

        // 判断是否包含坐标
        if (rect().contains(focusPoint)) {
            // qCDebug(views) << "Branch: Focus point is within panel";
            MainWindow *w = Utils::getMainWindow(this);
            if(w) {
                // qCDebug(views) << "Branch: Main window found";
                w->focusCurrentPage();
            }
        }
    }
    /***add end by ut001121***/

    qInfo() << "RightPanel hidden";
    QWidget::hideEvent(event);
}

void RightPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    resizeBackdropBlur();
}

int RightPanel::backdropMaskAlpha() const
{
    return DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType
        ? 72 : 18;
}

void RightPanel::updateBackdropBlur(const QVariant &alpha)
{
    if (!m_backdropBlur)
        return;

    // 遮罩颜色与原来的纯色 tint 一致，透明度沿用侧边栏的主题切换动画。
    // InWindowBlend 模式下 DBlurEffectWidget 不会把 setMaskAlpha() 应用到自定义
    // 遮罩色，必须直接写入带透明度的颜色，否则遮罩始终是不透明白/黑色，
    // 浅色主题下侧边栏会整块发黑。
    const qreal value = alpha.isNull() ? property("sidebarTint").toReal() : alpha.toReal();
    QColor maskColor(Qt::black);
    maskColor.setAlpha(static_cast<quint8>(qBound(0, qRound(value), 255)));
    m_backdropBlur->setMaskColor(maskColor);
}

void RightPanel::resizeBackdropBlur()
{
    if (!m_backdropBlur)
        return;
    // 左侧留出 1px 分隔线
    m_backdropBlur->setGeometry(1, 0, qMax(0, width() - 1), height());
    m_backdropBlur->lower();
    m_backdropBlur->show();
}

void RightPanel::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);
    QPainter painter(this);
    const bool dark = DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType;
    painter.fillRect(QRect(0, 0, 1, height()), dark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 30));
}
