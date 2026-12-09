#include "dockwindowplace.h"
#include "dockwindowplace_container.h"
#include <kumir2-libs/extensionsystem/pluginmanager.h>

#include <QApplication>
#include <QIcon>
#include <QVBoxLayout>
#include <QResizeEvent>
#include <QTimer>
#include <QLabel>
#include <QPushButton>
#include <kumir2-libs/widgets/iconprovider.h>

namespace Widgets
{

DockWindowPlaceContainer::DockWindowPlaceContainer(DockWindowPlace *parent)
	: SecondaryWindowGenericImplementation(parent)
	, place_(parent)
{
	setParent(parent);
	setupWidgetsAppearance();
	setupWindow();
	setAutoFillBackground(true);
}

void DockWindowPlaceContainer::activate(const QPoint &, const QSize &sz)
{
	int tabIndex = -1;
	for (int i = 0; i < place_->count(); i++) {
		if (place_->widget(i) == this) {
			tabIndex = i;
			break;
		}
	}
	if (tabIndex == -1) {
		QSize dockSize = sz;
		dockSize.rwidth() += layout()->contentsMargins().left() +
			layout()->contentsMargins().right();
		dockSize.rheight() += layout()->contentsMargins().top() +
			layout()->contentsMargins().bottom() +
			layout()->spacing() +
			titleBox_->height();
		if (lastPlaceSize_.isValid()) {
			dockSize.rwidth() = qMax(sz.width(), lastPlaceSize_.width());
			dockSize.rheight() = qMax(sz.height(), lastPlaceSize_.height());
		}
		place_->setPreferredItemSize(dockSize);
		tabIndex = place_->addTab(this, title());
	}
	setVisible(true);
	place_->setCurrentIndex(tabIndex);
	place_->activate(sz);
	centralWidget_->setFocus();
	if (lastPlaceSize_.isValid()) {
//        QTimer::singleShot(50, this, SLOT(resizePlaceToLastSize()));
		resizePlaceToLastSize();
	}
	if (-1 != centralWidget_->metaObject()->indexOfMethod("handleDocked()")) {
		QTimer::singleShot(50, centralWidget_, SLOT(handleDocked()));
	}
}

void DockWindowPlaceContainer::deactivate()
{
	int tabIndex = -1;
	for (int i = 0; i < place_->count(); i++) {
		if (place_->widget(i) == this) {
			tabIndex = i;
			break;
		}
	}
	if (tabIndex != -1) {
		lastPlaceSize_ = place_->size();
		place_->removeTab(tabIndex);
	}
	setVisible(false);
}

void DockWindowPlaceContainer::paintWindowFrame()
{

}

void DockWindowPlaceContainer::setupWidgetsAppearance()
{
	const int buttonExtent = qMax(28, fontMetrics().height() + 12);
	const QSize buttonSize(buttonExtent, buttonExtent);
	const int titleHeight = buttonExtent + 4;

	foreach (QPushButton *btn, QList<QPushButton *>() << btnDock_ << btnClose_) {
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
	if (titleBox_->layout()) {
		titleBox_->layout()->setContentsMargins(8, 0, 6, 0);
	}

	static const QString iconPrefix = "black_";
	static const QString pixmapsPrefix =
		ExtensionSystem::PluginManager::instance()
		->findSystemResourcesDir("/widgets/secondarywindow")
		.absolutePath() + "/widgets/secondarywindow/" + iconPrefix;

	QIcon dockIcon, closeIcon;
	dockIcon = createIconMathcingColorTheme(pixmapsPrefix + "dock.png");
	closeIcon = createIconMathcingColorTheme(pixmapsPrefix + "close.png");

	const QIcon themeDock = Widgets::IconProvider::self()->iconForName("window-dock");
	const QIcon themeClose = Widgets::IconProvider::self()->iconForName("window-close");

	btnDock_->setToolTip(tr("Detach to separate window"));
	btnDock_->setIcon(themeDock.isNull() ? dockIcon : themeDock);
	btnClose_->setIcon(themeClose.isNull() ? closeIcon : themeClose);
}

QIcon DockWindowPlaceContainer::createIconMathcingColorTheme(const QString &fileName) const
{
	const QPalette &pal = palette();
	const QColor fgColor = pal.color(QPalette::WindowText).toHsv();
	const bool invertedTheme = fgColor.value() > 127;
	const QImage sourceImage = QImage(fileName);
	QImage target(sourceImage.size(), QImage::Format_ARGB32);
	target.fill(0);
	for (int y = 0; y < sourceImage.height(); y++) {
		for (int x = 0; x < sourceImage.width(); x++) {
			const QRgb sourceRGB = sourceImage.pixel(x, y);
			const QColor sourceColor = QColor::fromRgba(sourceRGB).toHsv();
			const int h = fgColor.hue();
			const int s = fgColor.saturation();
			const int themeValue = fgColor.value();
			const int sourceValue = sourceColor.value();
			int v = int(qreal(sourceValue) * (themeValue / 255.0f));
			if (invertedTheme) {
				v = themeValue - v;
			}
			const int a = sourceColor.alpha();
			const QColor targetColor = QColor::fromHsv(h, s, v, a);
			const QRgb targetRGB = targetColor.toRgb().rgba();
			target.setPixel(x, y, targetRGB);
		}
	}
	QIcon result;
	result.addPixmap(QPixmap::fromImage(target));
	return result;
}

void DockWindowPlaceContainer::setupWindow()
{
	btnMinimize_->setVisible(false);
	btnStayOnTop_->setVisible(false);
}

SecondaryWindowGenericImplementation::HitTestResult
DockWindowPlaceContainer::hitTest(const QPoint &) const
{
	return Nothing;
}

void DockWindowPlaceContainer::notifyOnDocked()
{
	if (centralWidget_) {
		QObject *obj = centralWidget_;
		if (-1 != obj->metaObject()->indexOfMethod("setDock(bool)")) {
			QMetaObject::invokeMethod(obj, "setDock", Q_ARG(bool, false));
		}
	}
}

void DockWindowPlaceContainer::resizePlaceToLastSize()
{
	QSize sz = place_->size();
	sz.rwidth() = qMax(sz.width(), lastPlaceSize_.width());
	sz.rheight() = qMax(sz.height(), lastPlaceSize_.height());
	place_->processResize(sz);
}

} // namespace Widgets
