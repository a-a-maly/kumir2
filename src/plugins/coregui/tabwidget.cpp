#include "tabwidget.h"
#include "tabbar.h"
#include <QPainter>
#include <QPen>

namespace CoreGUI
{

TabWidget::TabWidget(QWidget *parent) :
	QTabWidget(parent)
{
	TabBar *tb = new TabBar(this);
	setTabBar(tb);
	customizeStyle();
}

QSize TabWidget::minimumSizeHint() const
{
	QSize result(0, 0);
	if (currentWidget()) {
		result = currentWidget()->minimumSizeHint();
	}
	if (tabBar()->isVisible()) {
		result += QSize(0, tabBar()->height());
	}
	return result;
}

void TabWidget::setFont(const QFont &font)
{
	QTabWidget::setFont(font);
	tabBar()->setFont(font);
}

void TabWidget::disableTabs()
{
	tabBar()->setEnabled(false);
	tabBar()->setVisible(false);
}

void TabWidget::paintEvent(QPaintEvent *e)
{
	QTabWidget::paintEvent(e);
#ifdef Q_WS_X11
	if (!tabBar()->isVisible()) {
		QPainter painter(this);
		painter.setPen(QPen(palette().brush(QPalette::Window).color()));
		painter.drawLine(0, 0, width(), 0);
	}
#endif
}

void TabWidget::customizeStyle()
{
	// Use the native Qt6 style and the application palette.
	setStyleSheet(QString());
}


} // namespace CoreGUI
