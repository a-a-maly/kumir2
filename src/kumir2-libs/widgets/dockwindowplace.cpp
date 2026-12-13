#include "dockwindowplace.h"

#include <QDockWidget>
#include <QMainWindow>

namespace Widgets
{

DockWindowPlace::DockWindowPlace(QWidget *parent,
	const QString settingsKey)
	: QWidget(parent)
	, settingsKey_(settingsKey)
{
	hide();
}

QString DockWindowPlace::settingsKey() const
{
	return settingsKey_;
}

DockWindowPlace::Role DockWindowPlace::role() const
{
	if (settingsKey_.contains(QString::fromLatin1("Help"), Qt::CaseInsensitive)) {
		return HelpRole;
	}
	if (settingsKey_.contains(QString::fromLatin1("Debugger"), Qt::CaseInsensitive)) {
		return DebuggerRole;
	}
	if (settingsKey_.contains(QString::fromLatin1("Console"), Qt::CaseInsensitive)) {
		return ConsoleRole;
	}
	if (settingsKey_.contains(QString::fromLatin1("Actors"), Qt::CaseInsensitive)) {
		return ActorsRole;
	}
	return UnknownRole;
}

void DockWindowPlace::addPersistentWidget(QWidget *widget,
	const QString &title)
{
	QMainWindow *mainWindow = qobject_cast<QMainWindow *>(parentWidget());
	if (!mainWindow) {
		mainWindow = qobject_cast<QMainWindow *>(window());
	}
	if (!mainWindow) {
		return;
	}

	QDockWidget *dock = new QDockWidget(title, mainWindow);
	dock->setObjectName(settingsKey_);
	dock->setWindowTitle(title);
	dock->setWidget(widget);
	dock->setFeatures(QDockWidget::DockWidgetClosable
		| QDockWidget::DockWidgetMovable
		| QDockWidget::DockWidgetFloatable);
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setProperty("kumirDockRole", static_cast<int>(role()));

	const Qt::DockWidgetArea area =
		(role() == ConsoleRole || role() == DebuggerRole)
		? Qt::BottomDockWidgetArea
		: Qt::RightDockWidgetArea;
	mainWindow->addDockWidget(area, dock);
	dock->hide();
}

} // namespace Widgets
