#ifndef WIDGETS_ICONPROVIDER_H
#define WIDGETS_ICONPROVIDER_H

#include <QtGlobal>
#include <QImage>
#include <QIcon>
#include <QMap>

#ifdef WIDGETS_LIBRARY
#define WIDGETS_EXPORT Q_DECL_EXPORT
#else
#define WIDGETS_EXPORT Q_DECL_IMPORT
#endif

namespace Widgets
{

class WIDGETS_EXPORT IconProvider
{
public:
	static IconProvider *self();
	QIcon iconForName(const QString &name) const;
	static QIcon iconFromPath(const QString &path, qreal intensivity = 1.0, const QSize &targetSize = QSize());

	// When enabled, named icons are taken from the desktop icon theme first
	// (QIcon::fromTheme), then from QStyle standard icons, and only then from
	// the bundled Kumir icon set.
	static void setUseThemeIcons(bool enabled);
	static bool useThemeIcons();
	// Keep the bundled Kumir icons for actor windows and actor menus even
	// when the system icon theme is enabled.
	static void setUseOldActorIcons(bool enabled);
	static bool useOldActorIcons();
	void clearCache();

private:
	static QString themeNameFor(const QString &name);
	static QIcon standardIconFor(const QString &name);

	void loadToCache(const QString &name) const;
	static QImage loadAndPreprocess(const QString &fileName, qreal intensivity = 1.0);
	static QImage centerizeToSize(const QImage &source, const QSize &size);

	IconProvider();
	mutable QMap<QString, QIcon> cache_;
};

} // namespace Widgets

#endif // WIDGETS_ICONPROVIDER_H
