#ifndef WIDGETS_DOCKWINDOWPLACE_H
#define WIDGETS_DOCKWINDOWPLACE_H

#include <QWidget>

#ifdef WIDGETS_LIBRARY
#define WIDGETS_EXPORT Q_DECL_EXPORT
#else
#define WIDGETS_EXPORT Q_DECL_IMPORT
#endif

namespace Widgets
{

/**
 * Describes the default dock area for a group of secondary windows.
 * The actual panels are QDockWidgets created by SecondaryWindow or by
 * addPersistentWidget, so Qt owns dragging, floating, tabifying and sizing.
 */
class WIDGETS_EXPORT DockWindowPlace : public QWidget
{
	Q_OBJECT
public:
	enum Role {
		HelpRole,
		DebuggerRole,
		ConsoleRole,
		ActorsRole,
		UnknownRole
	};

	explicit DockWindowPlace(QWidget *parent,
		const QString settingsKey);

	QString settingsKey() const;
	Role role() const;
	void addPersistentWidget(QWidget *widget, const QString &title);

private:
	QString settingsKey_;
};

} // namespace Widgets

#endif // WIDGETS_DOCKWINDOWPLACE_H
