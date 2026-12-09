#include "secondarywindow_generic.h"
#include <kumir2-libs/extensionsystem/pluginmanager.h>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QApplication>
#include <QScreen>
#include <QMouseEvent>
#include <QHoverEvent>
#include <QPushButton>
#include <QLabel>
#include <QDebug>
#include <kumir2-libs/widgets/iconprovider.h>

namespace Widgets
{

static const int S = 5;

SecondaryWindowGenericImplementation::SecondaryWindowGenericImplementation(QWidget *parent)
	: QWidget(parent)
	, centralWidget_(nullptr)
	, pairedContainer_(nullptr)
	, mousePressHit_(Nothing)
{
	createWidgets();
	createLayout();
	setupWidgetsAppearance();
	setupWindow();
	titleBox_->setFocus();
	startTimer(200);
}

QWidget *SecondaryWindowGenericImplementation::toWidget()
{
	return this;
}

bool SecondaryWindowGenericImplementation::hasWidgetOwnership() const
{
	return centralWidget_ != nullptr;
}

void SecondaryWindowGenericImplementation::setPairedContainer(SecondaryWindowImplementationInterface *pairedContainer)
{
	pairedContainer_ = pairedContainer;
	btnDock_->setVisible(pairedContainer_ != nullptr);
}

void SecondaryWindowGenericImplementation::createWidgets()
{
	btnStayOnTop_ = new QPushButton(this);
	btnStayOnTop_->setFlat(true);
	btnStayOnTop_->setToolTip(tr("Toggle stay on top"));
	connect(btnStayOnTop_, SIGNAL(clicked(bool)),
		this, SLOT(toggleStayOnTop(bool)));
	btnStayOnTop_->setCheckable(true);

	btnMinimize_ = new QPushButton(this);
	btnMinimize_->setFlat(true);
	btnMinimize_->setToolTip(tr("Minimize window"));
	connect(btnMinimize_, SIGNAL(clicked()),
		this, SLOT(minimizeWindow()));

	btnDock_ = new QPushButton(this);
	btnDock_->setFlat(true);
	btnDock_->setToolTip(tr("Dock to main window"));
	connect(btnDock_, SIGNAL(clicked()),
		this, SLOT(toggleDockWindow()));
	btnDock_->setVisible(false);

	btnClose_ = new QPushButton(this);
	btnClose_->setFlat(true);
	btnClose_->setToolTip(tr("Close window"));
	connect(btnClose_, SIGNAL(clicked()),
		this, SLOT(closeWindow()));

	windowTitle_ = new QLabel(this);
}

void SecondaryWindowGenericImplementation::setupWidgetsAppearance()
{
	const int buttonExtent = qMax(28, fontMetrics().height() + 12);
	const QSize buttonSize(buttonExtent, buttonExtent);
	const int titleHeight = buttonExtent + 4;

	btnMinimize_->setObjectName("minimize");
	btnDock_->setObjectName("dock");
	btnClose_->setObjectName("close");
	btnStayOnTop_->setObjectName("ontop");

	foreach (QPushButton *btn, QList<QPushButton *>()
		<< btnMinimize_ << btnDock_ << btnClose_ << btnStayOnTop_) {
		btn->setFixedSize(buttonSize);
		btn->setIconSize(QSize(16, 16));
		btn->setFlat(true);
		btn->setCursor(Qt::PointingHandCursor);
	}
	titleBox_->setFixedHeight(titleHeight);

	QFont titleFont = windowTitle_->font();
	titleFont.setBold(false);
	windowTitle_->setFont(titleFont);
	windowTitle_->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
	windowTitle_->setMargin(4);

#ifndef Q_OS_MAC
	static const QString iconPrefix = "white_";
#else
	static const QString iconPrefix = "black_";
#endif
	static const QString pixmapsPrefix =
		ExtensionSystem::PluginManager::instance()
		->findSystemResourcesDir("/widgets/secondarywindow")
		.absolutePath() + "/widgets/secondarywindow/" + iconPrefix;

	QIcon minimizeIcon, dockIcon, closeIcon;
	QString minimizeFileName = pixmapsPrefix + "minimize.png";
	QPixmap minimizePixmap(minimizeFileName);
	minimizeIcon.addPixmap(minimizePixmap);
	QPixmap dockPixmap(pixmapsPrefix + "dock.png");
	dockIcon.addPixmap(dockPixmap);
	QPixmap closePixmap(pixmapsPrefix + "close.png");
	closeIcon.addPixmap(closePixmap);
	stayOnTopNotToggled_.addFile(pixmapsPrefix + "stayontop.png");
	stayOnTopToggled_.addFile(pixmapsPrefix + "stayontop_toggled.png");

	Widgets::IconProvider *icons = Widgets::IconProvider::self();
	const QIcon themeMinimize = icons->iconForName("window-minimize");
	const QIcon themeDock = icons->iconForName("window-dock");
	const QIcon themeClose = icons->iconForName("window-close");
	const QIcon themeOntop = icons->iconForName("window-ontop");

	btnMinimize_->setIcon(themeMinimize.isNull() ? minimizeIcon : themeMinimize);
	btnDock_->setIcon(themeDock.isNull() ? dockIcon : themeDock);
	btnClose_->setIcon(themeClose.isNull() ? closeIcon : themeClose);
	btnStayOnTop_->setIcon(themeOntop.isNull() ? stayOnTopNotToggled_ : themeOntop);
}

void SecondaryWindowGenericImplementation::setupWindow()
{
	setAttribute(Qt::WA_Hover);
	setAttribute(Qt::WA_TranslucentBackground);
	setAutoFillBackground(false);
	bool isUbuntu = false;
#ifdef Q_OS_LINUX
	const char *session = ::getenv("SESSION");
	if (session && QString::fromLatin1(session).toLower() == "ubuntu") {
		isUbuntu = true;
	}
#endif
	Qt::WindowFlags flags = isUbuntu
		? Qt::Tool | Qt::FramelessWindowHint
		: Qt::Window | Qt::FramelessWindowHint;
	setWindowFlags(flags);
	setMouseTracking(true);
}

void SecondaryWindowGenericImplementation::createLayout()
{
	QVBoxLayout *l = new QVBoxLayout;
	setLayout(l);
	l->setSpacing(0);

	titleBox_ = new QWidget(this);
	QHBoxLayout *bl = new QHBoxLayout;
	bl->setContentsMargins(8, 2, 4, 2);
	bl->setSpacing(2);
	titleBox_->setLayout(bl);
	l->addWidget(titleBox_);

	QList<QWidget *> items;

#ifdef Q_OS_MAC
	items << btnClose_ << btnDock_ << btnMinimize_ << windowTitle_ << btnStayOnTop_;
#else
	items << btnStayOnTop_ << windowTitle_ << btnMinimize_ << btnDock_ << btnClose_;
#endif

	foreach (QWidget *w, items) {
		bl->addWidget(w);
	}
	setResizeble(true);
	windowTitle_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void SecondaryWindowGenericImplementation::getWidgetOwnership(QWidget *w)
{
	centralWidget_ = w;
	w->setParent(this);
	layout()->addWidget(w);
	if (!isResizable()) {
		QSize sz = w->sizeHint();
		w->setFixedSize(sz);
		sz.rheight() += layout()->contentsMargins().top() +
			layout()->contentsMargins().bottom() +
			layout()->spacing() + titleBox_->height();
		setFixedSize(sz);
	}
}

QWidget *SecondaryWindowGenericImplementation::releaseWidgetOwnership()
{
	if (centralWidget_) {
		centralWidget_->setParent(0);
		layout()->removeWidget(centralWidget_);
	}
	QWidget *result = centralWidget_;
	centralWidget_ = 0;
	return result;
}


void SecondaryWindowGenericImplementation::setResizeble(bool v)
{
	if (v) {
		layout()->setContentsMargins(S, 0, S, S);
	} else {
		layout()->setContentsMargins(0, 0, 0, 0);
	}
	if (titleBox_->layout()) {
		titleBox_->layout()->setContentsMargins(8, 0, 6, 0);
	}
}

void SecondaryWindowGenericImplementation::activate(const QPoint &ps, const QSize &sz)
{
	if (centralWidget_) {
		QSize newSize;
		if (sz.isValid()) {
			newSize = sz;
			newSize.rwidth() +=
				layout()->contentsMargins().left() +
				layout()->contentsMargins().right();
			newSize.rheight() +=
				layout()->contentsMargins().top() +
				titleBox_->height() +
				layout()->spacing() +
				layout()->contentsMargins().bottom();
			resize(newSize);
		}

		if (!ps.isNull()) {
			QPoint newPos = ps;
			newPos.rx() -= layout()->contentsMargins().left();
			newPos.ry() -= layout()->contentsMargins().top() +
				titleBox_->height() +
				layout()->spacing();
			move(newPos);
		}
		setVisible(true);
		centralWidget_->setFocus();
		QSize minSize = minimumSizeHint();
		if (size().width() < minSize.width() || size().height() < minSize.height()) {
			newSize.rwidth() = qMax(size().width(), minSize.width());
			newSize.rheight() = qMax(size().height(), minSize.height());
			resize(newSize);
		}
		activateWindow();
	}
}

void SecondaryWindowGenericImplementation::deactivate()
{
	setVisible(false);
}

bool SecondaryWindowGenericImplementation::isDockable() const
{
	return btnDock_->isVisible();
}

bool SecondaryWindowGenericImplementation::isResizable() const
{
	return layout()->contentsMargins().left() > 0;
}

void SecondaryWindowGenericImplementation::setTitle(const QString &title)
{
	windowTitle_->setText(title);
	setWindowTitle(title);
}

QString SecondaryWindowGenericImplementation::title() const
{
	return windowTitle_->text();
}

void SecondaryWindowGenericImplementation::setIcon(const QIcon &icon)
{
	setWindowIcon(icon);
}

QIcon SecondaryWindowGenericImplementation::icon() const
{
	return windowIcon();
}

void SecondaryWindowGenericImplementation::closeWindow()
{
	titleBox_->setFocus();
	deactivate();
}

void SecondaryWindowGenericImplementation::minimizeWindow()
{
	titleBox_->setFocus();
	showMinimized();
}

void SecondaryWindowGenericImplementation::toggleStayOnTop(bool v)
{
	titleBox_->setFocus();
	if (v) {
		setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
		setVisible(true);
	} else if (windowFlags() & Qt::WindowStaysOnTopHint) {
		setWindowFlags(windowFlags() ^ Qt::WindowStaysOnTopHint);
		setVisible(true);
	}
	if (Widgets::IconProvider::self()->iconForName("window-ontop").isNull()) {
		btnStayOnTop_->setIcon(v ? stayOnTopToggled_ : stayOnTopNotToggled_);
	}
	btnStayOnTop_->setChecked(v);
}

void SecondaryWindowGenericImplementation::toggleDockWindow()
{
	titleBox_->setFocus();
	if (pairedContainer_ && centralWidget_) {
		notifyOnDocked();
		const QPoint ps = mapToGlobal(centralWidget_->pos());
		const QSize sz = centralWidget_->size();
		QWidget *w = releaseWidgetOwnership();
		deactivate();
		pairedContainer_->getWidgetOwnership(w);
		pairedContainer_->activate(ps, sz);
	}
}

void SecondaryWindowGenericImplementation::paintWindowFrame()
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	const QPalette pal = palette();
	const QColor windowColor = pal.color(QPalette::Window);
	QColor frameColor = windowColor;
	const QColor borderColor = isActiveWindow()
		? pal.color(QPalette::Mid)
		: pal.color(QPalette::Midlight);
	if (isActiveWindow()) {
		const QColor accent = pal.color(QPalette::Highlight);
		frameColor = QColor::fromRgbF(
			windowColor.redF() * 0.90 + accent.redF() * 0.10,
			windowColor.greenF() * 0.90 + accent.greenF() * 0.10,
			windowColor.blueF() * 0.90 + accent.blueF() * 0.10);
	}

	const QRectF frameRect(0.5, 0.5, width() - 1.0, height() - 1.0);
	const qreal radius = 8.0;

	QPainterPath path;
	path.addRoundedRect(frameRect, radius, radius);

	p.setPen(Qt::NoPen);
	p.setBrush(frameColor);
	p.drawPath(path);

	// A subtle separator under the title strip keeps the header readable
	// without drawing a hard, old-fashioned box.
	const int titleHeight = layout()->contentsMargins().top()
		+ layout()->spacing() + titleBox_->height();
	p.setPen(QPen(borderColor, 1));
	p.drawLine(QPointF(1.0, titleHeight + 0.5),
		QPointF(width() - 1.0, titleHeight + 0.5));

	p.setPen(QPen(borderColor, 1));
	p.setBrush(Qt::NoBrush);
	p.drawPath(path);
	p.end();
}

SecondaryWindowGenericImplementation::HitTestResult
SecondaryWindowGenericImplementation::hitTest(const QPoint &mousePosition) const
{
	if (mousePosition.x() < 0 || mousePosition.x() >= width()) {
		return Nothing;
	}
	if (mousePosition.y() < 0 || mousePosition.y() >= height()) {
		return Nothing;
	}

	/*
	 +----------------------------------+
	 |                                  |
	 +---+--------------------------+---+   <= y1
	 |   |                          |   |
	 |   |                          |   |
	 +---+--------------------------+---+   <= y2
	 |   |                          |   |
	 +---+--------------------------+---+

	     ^                          ^
	     | <= x1              x2 => |

	 */

	int y1 = layout()->contentsMargins().top() + titleBox_->height();
	int y2 = height() - layout()->contentsMargins().bottom();
	int x1 = layout()->contentsMargins().left();
	int x2 = width() - layout()->contentsMargins().right();

	if (mousePosition.y() < y1) {
		return Title;
	}

	if (!isResizable()) {
		return Nothing;
	}

	if (mousePosition.y() < y2) {
		if (mousePosition.x() < x1) {
			return LeftBorder;
		} else if (mousePosition.x() >= x2) {
			return RightBorder;
		} else {
			return Nothing;
		}
	}

	if (mousePosition.y() >= y2) {
		if (mousePosition.x() < x1) {
			return LeftCorner;
		} else if (mousePosition.x() >= x2) {
			return RightCorner;
		} else {
			return BottomBorder;
		}
	}

	return Nothing;
}

bool SecondaryWindowGenericImplementation::event(QEvent *evt)
{
	if (evt->type() == QEvent::HoverLeave) {
		setProperCursor(Nothing);
	} else if (evt->type() == QEvent::HoverEnter) {
		QHoverEvent *e = static_cast<QHoverEvent *>(evt);
		setProperCursor(hitTest(e->pos()));
	} else if (evt->type() == QEvent::HoverMove) {
		QHoverEvent *e = static_cast<QHoverEvent *>(evt);
		setProperCursor(hitTest(e->pos()));
	} else if (evt->type() == QEvent::Paint) {
		paintWindowFrame();
	} else if (evt->type() == QEvent::MouseButtonPress) {
		QMouseEvent *e = static_cast<QMouseEvent *>(evt);
		mousePressPoint_ = e->globalPos();
		mousePressHit_ = hitTest(e->pos());
		setProperCursor(mousePressHit_);
	} else if (evt->type() == QEvent::MouseButtonRelease) {
		QMouseEvent *e = static_cast<QMouseEvent *>(evt);
		mousePressPoint_ = QPoint();
		mousePressHit_ = Nothing;
		setProperCursor(hitTest(e->pos()));
	} else if (evt->type() == QEvent::MouseMove) {
		QMouseEvent *e = static_cast<QMouseEvent *>(evt);
		if (mousePressHit_ == Title) {
			processMoveWindow(e->globalPos());
		} else if (mousePressHit_ != Nothing && isResizable()) {
			processResizeWindow(e->globalPos());
		}
	} else if (evt->type() == QEvent::Timer) {
		if (centralWidget_ && centralWidget_->windowTitle().length() > 0) {
			setTitle(centralWidget_->windowTitle());
		}
	} else if (evt->type() == QEvent::ApplicationFontChange) {
		QFont newFont = qApp->font();
		QFont titleFont = windowTitle_->font();
		titleFont.setPointSize(newFont.pointSize());
		windowTitle_->setFont(titleFont);
		windowTitle_->setText(windowTitle_->text());
	}
	return QWidget::event(evt);
}

void SecondaryWindowGenericImplementation::setProperCursor(HitTestResult hit)
{
	if (mousePressHit_ != Nothing) {
		hit = mousePressHit_;
	}

	if (hit == LeftBorder || hit == RightBorder) {
		setCursor(Qt::SizeHorCursor);
	} else if (hit == BottomBorder) {
		setCursor(Qt::SizeVerCursor);
	} else if (hit == LeftCorner) {
		setCursor(Qt::SizeBDiagCursor);
	} else if (hit == RightCorner) {
		setCursor(Qt::SizeFDiagCursor);
	} else if (mousePressHit_ == Title) {
		setCursor(Qt::SizeAllCursor);
	} else {
		unsetCursor();
	}
}

void SecondaryWindowGenericImplementation::processMoveWindow(const QPoint &mousePos)
{
	const QPoint diff = mousePos - mousePressPoint_;
	move(pos() + diff);
	mousePressPoint_ = mousePos;
}

void SecondaryWindowGenericImplementation::processResizeWindow(const QPoint &mousePos)
{
	QSize sizeDiff = QSize(0, 0);
	QPoint posDiff = QPoint(0, 0);
	if (mousePressHit_ == LeftBorder) {
		sizeDiff.rwidth() = mousePressPoint_.x() - mousePos.x();
		posDiff.rx() = mousePos.x() - mousePressPoint_.x();
		mousePressPoint_.rx() = mousePos.x();
	} else if (mousePressHit_ == RightBorder) {
		sizeDiff.rwidth() = mousePos.x() - mousePressPoint_.x();
		mousePressPoint_.rx() = mousePos.x();
	} else if (mousePressHit_ == BottomBorder) {
		sizeDiff.rheight() = mousePos.y() - mousePressPoint_.y();
		mousePressPoint_.ry() = mousePos.y();
	} else if (mousePressHit_ == RightCorner) {
		sizeDiff.rwidth() = mousePos.x() - mousePressPoint_.x();
		sizeDiff.rheight() = mousePos.y() - mousePressPoint_.y();
		mousePressPoint_.rx() = mousePos.x();
		mousePressPoint_.ry() = mousePos.y();
	} else if (mousePressHit_ == LeftCorner) {
		sizeDiff.rwidth() = mousePressPoint_.x() - mousePos.x();
		posDiff.rx() = mousePos.x() - mousePressPoint_.x();
		sizeDiff.rheight() = mousePos.y() - mousePressPoint_.y();
		mousePressPoint_.rx() = mousePos.x();
		mousePressPoint_.ry() = mousePos.y();
	}
	const QSize newSize = size() + sizeDiff;
	const QSize minSize = minimumSizeHint();
	if (newSize.width() >= minSize.width() &&
		newSize.height() >= minSize.height()) {
		resize(newSize);
		move(pos() + posDiff);
	}
}

QSize SecondaryWindowGenericImplementation::minimumSizeHint() const
{
	int w = 200;
	int h = 120;
	if (centralWidget_) {
		int minWidgetW = centralWidget_->minimumSizeHint().width();
		int minWidgetH = centralWidget_->minimumSizeHint().height();
		w = qMax(w,
				minWidgetW +
				layout()->contentsMargins().left() +
				layout()->contentsMargins().right()
			);
		h = qMax(h,
				minWidgetH +
				layout()->contentsMargins().top() +
				layout()->contentsMargins().bottom() +
				layout()->spacing() +
				titleBox_->height()
			);
	}
	return QSize(w, h);
}

void SecondaryWindowGenericImplementation::notifyOnDocked()
{
	if (centralWidget_) {
		QObject *obj = centralWidget_;
		if (-1 != obj->metaObject()->indexOfMethod("setDock(bool)")) {
			QMetaObject::invokeMethod(obj, "setDock", Q_ARG(bool, true));
		}
	}
}

void SecondaryWindowGenericImplementation::handleResizeRequest(const QSize &newSize)
{
	if (centralWidget_) {
		centralWidget_->resize(newSize);
		QSize sz = newSize;
		sz.rwidth() += layout()->contentsMargins().left() +
			layout()->contentsMargins().right();
		sz.rheight() += layout()->contentsMargins().top() +
			layout()->contentsMargins().bottom() +
			layout()->spacing() +
			titleBox_->height();
		resize(sz);

		QScreen *screen = this->screen();
		const QRect screenRect = screen ? screen->geometry() : QRect();
		int dx = qMax(0, rect().right() - screenRect.right());
		int dy = qMax(0, rect().bottom() - screenRect.bottom());
		if (dx > 0 || dy > 0) {
			move(x() + dx, y() + dy);
		}
	}
}

} // namespace Widgets
