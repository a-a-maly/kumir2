#ifndef WIDGETS_SECONDARYWINDOW_H
#define WIDGETS_SECONDARYWINDOW_H

#include <QObject>
#include <QSharedPointer>

class QIcon;
class QDockWidget;

#ifdef WIDGETS_LIBRARY
#define WIDGETS_EXPORT Q_DECL_EXPORT
#else
#define WIDGETS_EXPORT Q_DECL_IMPORT
#endif

namespace ExtensionSystem
{
	class Settings;
	typedef QSharedPointer<Settings> SettingsPtr;
}

namespace Widgets
{
class SecondaryWindowImplementationInterface;
class DockWindowPlace;

class WIDGETS_EXPORT SecondaryWindow : public QObject
{
	Q_OBJECT
public:
	// Legacy accessors kept for source compatibility. The modern docking
	// backend uses a single QDockWidget, so these return null.
	SecondaryWindowImplementationInterface *dockContainer() const;
	SecondaryWindowImplementationInterface *windowContainer() const;

	const QString &settingsKey() const;

	QDockWidget *dockWidget() const;
	int dockRole() const;

	static SecondaryWindow *createSecondaryWindow(
		QWidget *centralWidget,
		const QString &title,
		const QIcon &icon,
		QWidget *topLevelParent,
		DockWindowPlace *dockPlace,
		const QString &settingsKey,
		bool resizable
	);

	void changeDockPlace(DockWindowPlace *dockPlace);
	bool isSeparateWindow() const;
	void setIcon(const QIcon &icon);

public slots:
	void activate();
	void updateSettings(
		ExtensionSystem::SettingsPtr settings,
		const QStringList &keys
	);
	void saveState();
	void restoreState();

private:
	explicit SecondaryWindow(
		QWidget *topLevelParent,
		QDockWidget *dockWidget,
		const QString &settingsKey,
		QWidget *centralWidget,
		int dockRole
	);

	QDockWidget *dockWidget_;
	QString settingsKey_;
	ExtensionSystem::SettingsPtr settings_;
	QWidget *topLevelParent_;
	QWidget *centralWidget_;
	int dockRole_;
};

} // namespace Widgets

#endif // WIDGETS_SECONDARYWINDOW_H
