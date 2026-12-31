/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013 Dominik Haumann <dhaumann@kde.org>
 *
 * This library is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Library General Public License as published
 * by the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, see
 * <http://www.gnu.org/licenses/>.
 */

#include "Renderer.h"
#include "DocumentPrivate.h"
#include "Grid.h"
#include "MouseEvent.h"
#include "Ruler.h"
#include "TikzScene.h"
#include "ZoomController.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QScrollBar>
#include <QWheelEvent>

#include <cmath>

namespace tikz {
namespace ui {

// same as in View.qml
static constexpr QPointF s_rulerSize(16, 16);

static void registerQmlTypes()
{
    static bool isRegistered = false;
    if (!isRegistered) {
        qmlRegisterType<Grid>("TikzKit", 1, 0, "Grid");
        qmlRegisterType<Ruler>("TikzKit", 1, 0, "Ruler");
        isRegistered = true;
    }
}

Renderer::Renderer(DocumentPrivate * doc, QWidget * parent)
    : QAbstractScrollArea(parent)
    , m_doc(doc)
    , m_quickView(new QQuickView())
    , m_zoomController(new ZoomController(this))
{
    registerQmlTypes();
    m_quickView->setResizeMode(QQuickView::SizeRootObjectToView);
    m_quickView->setSource(QUrl("qrc:/qml/View.qml"));
    m_quickView->installEventFilter(this);

    // the container deletes the QQuickView
    setViewport(QWidget::createWindowContainer(m_quickView));
    setFocusPolicy(Qt::StrongFocus);

    const QQuickItem * root = m_quickView->rootObject();
    m_drawingArea = root->findChild<QQuickItem *>("drawingArea");
    m_grid = root->findChild<Grid *>("grid");
    m_hRuler = root->findChild<Ruler *>("horizontalRuler");
    m_vRuler = root->findChild<Ruler *>("verticalRuler");

    m_drawingArea->setProperty("scene", QVariant::fromValue<QObject *>(doc->scene()));
    const QColor windowColor = palette().color(QPalette::Window);
    root->findChild<QQuickItem *>("corner")->setProperty("color", windowColor);
    m_hRuler->setFillColor(windowColor);
    m_vRuler->setFillColor(windowColor);
    m_grid->setFillColor(palette().color(QPalette::Base));
    m_grid->setUnit(doc->preferredUnit());
    m_hRuler->setUnit(doc->preferredUnit());
    m_vRuler->setUnit(doc->preferredUnit());
    connect(doc, &tikz::core::Document::preferredUnitChanged, m_grid, &Grid::setUnit);
    connect(doc, &tikz::core::Document::preferredUnitChanged, m_hRuler, &Ruler::setUnit);
    connect(doc, &tikz::core::Document::preferredUnitChanged, m_vRuler, &Ruler::setUnit);

    connect(m_zoomController, &ZoomController::zoomChanged, this, &Renderer::setZoom);

    // each screen may have a different resolution
    connect(m_quickView, &QWindow::screenChanged, this, &Renderer::updateView);

    updateView();
}

Renderer::~Renderer()
{
    // from now on, there are no events anymore
    m_quickView->removeEventFilter(this);
}

DocumentPrivate * Renderer::document() const
{
    return m_doc;
}

QQuickView * Renderer::quickView() const
{
    return m_quickView;
}

tikz::Value Renderer::snapValue(const tikz::Value & value) const
{
    const bool snap = QApplication::keyboardModifiers() ^ Qt::ShiftModifier;
    if (snap) {
        return m_grid->snapValue(value);
    }
    return tikz::Value(static_cast<int>(value.value() * 100) / 100.0, value.unit());
}

tikz::Pos Renderer::snapPos(const tikz::Pos & pos) const
{
    const bool snap = QApplication::keyboardModifiers() ^ Qt::ShiftModifier;
    if (snap) {
        m_grid->snapPos(pos);
    }
    return tikz::Pos(snapValue(pos.x()), snapValue(pos.y()));
}

qreal Renderer::snapAngle(qreal angle) const
{
    const bool snap = QApplication::keyboardModifiers() ^ Qt::ShiftModifier;
    return snap ? (qRound(angle / 15) * 15) : angle;
}

ZoomController * Renderer::zoomController() const
{
    return m_zoomController;
}

QPointF Renderer::pixelsPerPoint() const
{
    constexpr qreal inch = tikz::Value(1, tikz::Unit::Inch).toPoint();
    return m_zoom / inch * QPointF(physicalDpiX(), physicalDpiY());
}

QRectF Renderer::drawingRect() const
{
    return viewport()->rect().adjusted(s_rulerSize.x(), s_rulerSize.y(), 0, 0);
}

/**
 * Returns the position of the scene coordinate 0 for one scroll bar.
 */
static qreal origin(const QScrollBar * bar, qreal size)
{
    // without scroll bar, the scene is in the center
    return bar->minimum() == bar->maximum() ? size / 2 : -bar->value();
}

QPointF Renderer::mapFromScene(const QPointF & scenePos) const
{
    const QRectF rect = drawingRect();
    const QPointF scale = pixelsPerPoint();
    return rect.topLeft() + QPointF(origin(horizontalScrollBar(), rect.width()) + scenePos.x() * scale.x(),
                                    origin(verticalScrollBar(), rect.height()) - scenePos.y() * scale.y());
}

QPointF Renderer::mapToScene(const QPointF & viewPos) const
{
    const QPointF pos = viewPos - mapFromScene(QPointF(0, 0));
    const QPointF scale = pixelsPerPoint();
    return QPointF(pos.x() / scale.x(), -pos.y() / scale.y());
}

void Renderer::centerOn(const QPointF & scenePos)
{
    scrollTo(scenePos, drawingRect().center());
}

void Renderer::scrollTo(const QPointF & scenePos, const QPointF & viewPos)
{
    const QPointF delta = mapFromScene(scenePos) - viewPos;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() + qRound(delta.x()));
    verticalScrollBar()->setValue(verticalScrollBar()->value() + qRound(delta.y()));
}

void Renderer::setZoom(qreal zoomFactor)
{
    // just in case, prevent division by 0
    if (zoomFactor == 0) {
        return;
    }

    const QPointF viewPos = m_isMouseInside ? m_mousePos : drawingRect().center();
    const QPointF scenePos = mapToScene(viewPos);

    m_zoom = zoomFactor;
    updateScrollBars();
    scrollTo(scenePos, viewPos);
}

void Renderer::updateView()
{
    const QPointF center = m_center;
    updateScrollBars();
    centerOn(center);
}

void Renderer::updateScrollBars()
{
    const QRectF scene = TikzScene::sceneRect();
    const QPointF scale = pixelsPerPoint();
    const QRectF rect = drawingRect();

    const auto update = [](QScrollBar * bar, qreal sceneSize, qreal size) {
        // the scene coordinate 0 is in the center
        const bool isVisible = sceneSize > size;
        bar->setRange(isVisible ? std::floor(-sceneSize / 2) : 0,
                      isVisible ? std::ceil(sceneSize / 2 - size) : 0);
        bar->setPageStep(size);
        bar->setSingleStep(size / 20);
    };
    update(horizontalScrollBar(), scene.width() * scale.x(), rect.width());
    update(verticalScrollBar(), scene.height() * scale.y(), rect.height());

    updateQuickItems();
}

void Renderer::updateQuickItems()
{
    const QPointF origin = mapFromScene(QPointF(0, 0)) - s_rulerSize;
    const QPointF scale = pixelsPerPoint();
    m_center = mapToScene(drawingRect().center());

    m_drawingArea->setProperty("origin", origin);
    m_drawingArea->setProperty("pixelsPerPoint", scale);
    m_grid->setOrigin(origin);
    m_grid->setPixelsPerPoint(scale);
    m_grid->setZoom(m_zoom);
    m_hRuler->setOrigin(origin.x());
    m_hRuler->setPixelsPerPoint(scale.x());
    m_vRuler->setOrigin(origin.y());
    m_vRuler->setPixelsPerPoint(scale.y());
}

bool Renderer::eventFilter(QObject * watched, QEvent * event)
{
    if (watched != m_quickView) {
        return QAbstractScrollArea::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
            mousePressed(static_cast<QMouseEvent *>(event));
            return true;
        case QEvent::MouseMove:
            mouseMoved(static_cast<QMouseEvent *>(event));
            return true;
        case QEvent::MouseButtonRelease:
            mouseReleased(static_cast<QMouseEvent *>(event));
            return true;
        case QEvent::Wheel: {
            auto wheelEvent = static_cast<QWheelEvent *>(event);
            if (wheelEvent->modifiers() & Qt::ControlModifier) {
                m_zoomController->processWheelEvent(wheelEvent->angleDelta().y());
            } else {
                QAbstractScrollArea::wheelEvent(wheelEvent);
            }
            return true;
        }
        case QEvent::KeyPress:
            keyPressEvent(static_cast<QKeyEvent *>(event));
            return true;
        case QEvent::Leave:
            m_isMouseInside = false;
            m_doc->scene()->mouseLeaveEvent();
            break;
        default:
            break;
    }
    return false;
}

bool Renderer::event(QEvent * event)
{
    // the resolution of the screen changed
    if (event->type() == QEvent::DevicePixelRatioChange) {
        updateView();
    }
    return QAbstractScrollArea::event(event);
}

static MouseEvent sceneEvent(const QMouseEvent * event, Renderer * view)
{
    MouseEvent sceneEvent;
    sceneEvent.scenePos = view->mapToScene(event->position());
    sceneEvent.globalPos = event->globalPosition().toPoint();
    sceneEvent.modifiers = event->modifiers();
    sceneEvent.view = view;
    return sceneEvent;
}

void Renderer::mousePressed(QMouseEvent * event)
{
    m_mousePos = event->position();
    if (!drawingRect().contains(m_mousePos)) {
        return;
    }

    if (event->button() == Qt::MiddleButton) {
        m_quickView->setCursor(Qt::SizeAllCursor);
        m_handTool = true;
        m_handPos = mapToScene(m_mousePos);
    } else if (event->button() == Qt::LeftButton) {
        MouseEvent mouseEvent = sceneEvent(event, this);
        if (event->type() == QEvent::MouseButtonDblClick) {
            m_doc->scene()->mouseDoubleClickEvent(&mouseEvent);
        } else {
            m_doc->scene()->mousePressEvent(&mouseEvent);
        }
    } else if (event->button() == Qt::RightButton && event->type() == QEvent::MouseButtonPress) {
        showContextMenu(m_mousePos, event->globalPosition().toPoint());
    }
}

void Renderer::mouseMoved(QMouseEvent * event)
{
    if (m_handTool) {
        scrollTo(m_handPos, event->position());
    } else {
        MouseEvent mouseEvent = sceneEvent(event, this);
        m_doc->scene()->mouseMoveEvent(&mouseEvent);
    }

    // track the mouse position, also for the rulers
    m_mousePos = event->position();
    m_isMouseInside = true;
    m_hRuler->setMousePos(m_mousePos.x() - s_rulerSize.x());
    m_vRuler->setMousePos(m_mousePos.y() - s_rulerSize.y());

    const auto pos = tikz::Pos(mapToScene(m_mousePos)).convertTo(m_grid->unit());
    Q_EMIT mousePositionChanged(snapPos(pos));
}

void Renderer::mouseReleased(QMouseEvent * event)
{
    if (event->button() == Qt::MiddleButton) {
        m_quickView->unsetCursor();
        m_handTool = false;
    } else if (event->button() == Qt::LeftButton) {
        MouseEvent mouseEvent = sceneEvent(event, this);
        m_doc->scene()->mouseReleaseEvent(&mouseEvent);
    }
}

void Renderer::showContextMenu(const QPointF & viewPos, const QPoint & globalPos)
{
    MouseEvent event;
    event.scenePos = mapToScene(viewPos);
    event.globalPos = globalPos;
    event.view = this;
    m_doc->scene()->contextMenuEvent(&event);
}

void Renderer::keyPressEvent(QKeyEvent * event)
{
    if (event->key() == Qt::Key_Menu) {
        showContextMenu(m_mousePos, m_quickView->mapToGlobal(m_mousePos).toPoint());
        return;
    }

    event->accept();
    m_doc->scene()->keyPressEvent(event);
    if (!event->isAccepted()) {
        // e.g. scroll with the arrow keys
        QAbstractScrollArea::keyPressEvent(event);
    }
}

void Renderer::resizeEvent(QResizeEvent * event)
{
    Q_UNUSED(event)
    updateView();
}

void Renderer::scrollContentsBy(int dx, int dy)
{
    Q_UNUSED(dx)
    Q_UNUSED(dy)
    updateQuickItems();
}

}
}

// kate: indent-width 4; replace-tabs on;
