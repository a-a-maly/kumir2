#include "secondarywindow.h"
#include "dockwindowplace.h"

#include <kumir2-libs/extensionsystem/settings.h>

#include <QApplication>
#include <QDockWidget>
#include <QMainWindow>
#include <QScreen>

namespace Widgets
{

SecondaryWindow::SecondaryWindow(
	QWidget *topLevelParent,
	QDockWidget *dockWidget,
	const QString &settingsKey,
	QWidget *centralWidget,
	int dockRole
):
	QObject(topLevelParent),
	dockWidget_(dockWidget),
	settingsKey_(settingsKey),
	topLevelParent_(topLevelParent),
	centralWidget_(centralWidget),
	dockRole_(dockRole)
{
}

SecondaryWindow *SecondaryWindow::createSecondaryWindow(
	QWidget *centralWidget,
	const QString &title,
	const QIcon &icon,
	QWidget *topLevelParent,
	DockWindowPlace *dockPlace,
	const QString &settingsKey,
	bool resizable)
{
	Q_UNUSED(resizable)

	QDockWidget *dock = new QDockWidget(title, topLevelParent);
	dock->setObjectName(settingsKey);
	dock->setWindowTitle(title);
	dock->setWindowIcon(icon);
	dock->setWidget(centralWidget);
	dock->setFeatures(QDockWidget::DockWidgetClosable
		| QDockWidget::DockWidgetMovable
		| QDockWidget::DockWidgetFloatable);
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);

	int role = DockWindowPlace::UnknownRole;
	if (dockPlace) {
		role = static_cast<int>(dockPlace->role());
	}
	dock->setProperty("kumirDockRole", role);

	QMainWindow *mainWindow = qobject_cast<QMainWindow *>(topLevelParent);
	if (mainWindow) {
		const Qt::DockWidgetArea area =
			(role == DockWindowPlace::ConsoleRole
				|| role == DockWindowPlace::DebuggerRole)
			? Qt::BottomDockWidgetArea
			: Qt::RightDockWidgetArea;
		mainWindow->addDockWidget(area, dock);
		if (!dockPlace) {
			// Quick reference and actor control panels start as separate
			// windows but can be docked by dragging their title bar.
			dock->setFloating(true);
		}
	} else {
		dock->setFloating(true);
	}
	dock->hide();

	SecondaryWindow *result = new SecondaryWindow(
		topLevelParent, dock, settingsKey, centralWidget, role);

	const QMetaObject *meta = centralWidget->metaObject();
	if (meta->indexOfSignal("resizeRequest(QSize)") != -1) {
		connect(centralWidget, SIGNAL(resizeRequest(QSize)),
			result, SLOT(activate()));
	}
	if (meta->indexOfSignal("activateRequest()") != -1) {
		connect(centralWidget, SIGNAL(activateRequest()),
			result, SLOT(activate()));
	}

	return result;
}

SecondaryWindowImplementationInterface *SecondaryWindow::dockContainer() const
{
	return nullptr;
}

SecondaryWindowImplementationInterface *SecondaryWindow::windowContainer() const
{
	return nullptr;
}

QDockWidget *SecondaryWindow::dockWidget() const
{
	return dockWidget_;
}

int SecondaryWindow::dockRole() const
{
	return dockRole_;
}

void SecondaryWindow::setIcon(const QIcon &icon)
{
	if (dockWidget_) {
		dockWidget_->setWindowIcon(icon);
	}
}

void SecondaryWindow::changeDockPlace(DockWindowPlace *dockPlace)
{
	if (dockPlace) {
		dockRole_ = static_cast<int>(dockPlace->role());
		if (dockWidget_) {
			dockWidget_->setProperty("kumirDockRole", dockRole_);
		}
	}
}

const QString &SecondaryWindow::settingsKey() const
{
	return settingsKey_;
}

void SecondaryWindow::activate()
{
	if (!dockWidget_) {
		return;
	}
	if (dockWidget_->isFloating()) {
		if (dockWidget_->isMinimized()) {
			dockWidget_->showNormal();
		}
		dockWidget_->show();
		dockWidget_->raise();
		dockWidget_->activateWindow();
	} else {
		dockWidget_->show();
		dockWidget_->raise();
	}
}

bool SecondaryWindow::isSeparateWindow() const
{
	return dockWidget_ && dockWidget_->isFloating();
}

void SecondaryWindow::updateSettings(
	ExtensionSystem::SettingsPtr settings,
	const QStringList &keys
) {
	if (settings_ && settings != settings_) {
		saveState();
	}
	settings_ = settings;
	Q_UNUSED(keys)
}

static const char *WindowSize = "/WindowSize";
static const char *WindowPos = "/WindowPos";
static const char *IsDocked = "/IsDocked";

void SecondaryWindow::saveState()
{
	if (!settings_ || !dockWidget_ || !dockWidget_->isFloating()) {
		return;
	}
	settings_->setValue(settingsKey_ + WindowSize, dockWidget_->size());
	settings_->setValue(settingsKey_ + WindowPos, dockWidget_->pos());
	settings_->setValue(settingsKey_ + IsDocked, false);
}

void SecondaryWindow::restoreState()
{
	// QMainWindow::saveState/restoreState owns the dock layout. Per-window
	// state is only used for floating geometry and is applied on demand.
}

} // namespace Widgets
