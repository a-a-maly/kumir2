#include "tabbar.h"
#include <QVariant>
#include <QPainter>
#include <QAction>
#include <QFontMetrics>

namespace CoreGUI
{

TabBar::TabBar(QWidget *parent) : QTabBar(parent)
{
	setTabsClosable(true);
	connect(this, SIGNAL(currentChanged(int)), this, SLOT(handleChanged(int)));

	v_activeIcons = QVector<QIcon>(10);
	v_normalIcons = QVector<QIcon>(10);
	v_actions = QVector<QAction *>(10);

#ifndef Q_OS_MAC
	for (int i = 0; i < 10; i++) {
		const QString text = i > 0 ? QString::number(i) : "~";
		QFont f(font());
		f.setPixelSize(10);
		f.setBold(true);
		int w = QFontMetrics(f).horizontalAdvance(text);
		Q_UNUSED(w);
		const qreal dpr = devicePixelRatioF();
		const int side = qRound(16 * dpr);
		QImage numberImageActive(side, side, QImage::Format_ARGB32_Premultiplied);
		numberImageActive.setDevicePixelRatio(dpr);
		numberImageActive.fill(Qt::transparent);
		QPainter p(&numberImageActive);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setPen(palette().brush(QPalette::HighlightedText).color());
		p.setBrush(palette().brush(QPalette::Highlight));
		p.drawRoundedRect(QRectF(2, 2, 12, 12), 2, 2);
		p.setFont(f);
		p.drawText(QRectF(2, 2, 12, 12), Qt::AlignCenter, text);
		p.end();
		QImage numberImage(side, side, QImage::Format_ARGB32_Premultiplied);
		numberImage.setDevicePixelRatio(dpr);
		numberImage.fill(Qt::transparent);
		QPainter pp(&numberImage);
		pp.setRenderHint(QPainter::Antialiasing, true);
		pp.setPen(palette().brush(QPalette::WindowText).color());
		pp.setBrush(Qt::NoBrush);
		pp.drawRoundedRect(QRectF(2, 2, 12, 12), 2, 2);
		pp.setFont(f);
		pp.drawText(QRectF(2, 2, 12, 12), Qt::AlignCenter, text);
		pp.end();
		v_normalIcons[i] = QIcon(QPixmap::fromImage(numberImage));
		v_activeIcons[i] = QIcon(QPixmap::fromImage(numberImageActive));
		QAction *toggleView = new QAction(this);

		if (i == 0) {
			toggleView->setShortcut(QKeySequence("Ctrl+`"));
		} else {
			toggleView->setShortcut(QKeySequence(QString("Ctrl+%1").arg(i)));
		}
		toggleView->setShortcutContext(Qt::ApplicationShortcut);
		toggleView->setProperty("tabIndex", i);
		connect(toggleView, SIGNAL(triggered()), this, SLOT(switchToTab()));
		addAction(toggleView);
		v_actions[i] = toggleView;
	}
#endif
	setIconSize(QSize(16, 16));
}


void TabBar::tabInserted(int index)
{
	QTabBar::tabInserted(index);
	handleChanged(currentIndex());
}

void TabBar::tabRemoved(int index)
{
	QTabBar::tabRemoved(index);
	handleChanged(currentIndex());
}

void TabBar::switchToTab()
{
	int index = sender()->property("tabIndex").toInt();
	if (index >= 0 && index < count()) {
		setCurrentIndex(index);
	}
}

void TabBar::handleChanged(int index)
{
	if (tabButton(0, QTabBar::RightSide)) {
		tabButton(0, QTabBar::RightSide)->resize(QSize(0, 0));
		tabButton(0, QTabBar::RightSide)->setVisible(false);
	}
	if (tabButton(0, QTabBar::LeftSide)) {
		tabButton(0, QTabBar::LeftSide)->resize(0, 0);
		tabButton(0, QTabBar::LeftSide)->setVisible(false);
	}
#ifndef Q_OS_MAC
	for (int i = 0; i < qMin(count(), 10); i++) {
		if (i != index) {
			setTabIcon(i, v_normalIcons[i]);
		}
		if (i == 0) {
			setTabToolTip(i, tr("<b>Ctrl+%1</b> activates this tab").arg("~"));
		} else {
			setTabToolTip(i, tr("<b>Ctrl+%1</b> activates this tab").arg(i));
		}
	}
#endif
	for (int i = 10; i < count(); i++) {
		setTabToolTip(i, "");
	}
	if (index < 10 && index >= 0) {
		setTabIcon(index, v_activeIcons[index]);
	}
}

} // namespace CoreGUI
