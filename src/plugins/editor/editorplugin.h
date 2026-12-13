#ifndef EDITOR_PLUGIN_H
#define EDITOR_PLUGIN_H

#include "macro.h"
#include <QVector>
#include <QFont>

#include <kumir2/editorinterface.h>
#include <kumir2/analizerinterface.h>
#include <kumir2/analizer_sourcefileinterface.h>
#include <kumir2-libs/extensionsystem/kplugin.h>
#include <kumir2-libs/extensionsystem/pluginspec.h>

namespace Editor
{

#ifdef KUMIR2_HAVE_KTEXTEDITOR
class KteEditorInstance;
#endif

class EditorPlugin :
	public ExtensionSystem::KPlugin,
	public Shared::EditorInterface
{
	Q_OBJECT
#if QT_VERSION >= 0x050000
	Q_PLUGIN_METADATA(IID "kumir2.Editor")
#endif
	Q_INTERFACES(Shared::EditorInterface)
public:
	friend class EditorInstance;
	friend class EditorPlane;
#ifdef KUMIR2_HAVE_KTEXTEDITOR
	friend class KteEditorInstance;
#endif
	EditorPlugin();
	~EditorPlugin();

	Shared::Editor::InstanceInterface *newDocument(
		const QString &canonicalLanguageName = "",
		const QString &documentDir = ""
	);
	void setUseKTextEditor(bool enabled) override;
	bool isKTextEditorAvailable() const override;
	bool useKTextEditor() const { return useKTextEditor_; }

	Shared::Editor::InstanceInterface *loadDocument(
		QIODevice *device,
		const QString &fileNameSuffix,
		const QString &sourceEncoding,
		const QUrl &sourceUrl, QString *error
	) override;

	Shared::Editor::InstanceInterface *loadDocument(
		const QString &fileName, QString *error
	) override;

	Shared::Editor::InstanceInterface *loadDocument(
		const Shared::Analizer::SFData &data, QString *error
	) override;

	int analizerDocumentId(int editorDocumentId) const;
	void closeDocument(int documentId);
	QWidget *settingsEditorPage();
	bool hasUnsavedChanges(int documentId) const;
	void setDocumentChangesSaved(int documentId);
	QString loadDocument(int documentId, const QString &fileName, bool keepIndents, QString *error);
	QString loadDocument(int documentId, const Shared::Analizer::SFData &data, QString *error);
	QString saveDocument(int documentId, const QString &fileName, QString *error);
	Shared::Analizer::SFData documentContent(int documentId) const;
	Shared::AnalizerInterface *analizer(int documentId);
	quint32 errorsLinesCount(int documentId) const;
	void highlightLineGreen(int documentId, int lineNo, quint32 colStart, quint32 colEnd);
	void highlightLineRed(int documentId, int lineNo, quint32 colStart, quint32 colEnd);
	void unhighlightLine(int documentId);
	void appendMarginText(int documentId, int lineNo, const QString &text);
	void setMarginText(int documentId, int lineNo, const QString &text, const QColor &fgColor);
	void clearMargin(int documentId);
	void clearMargin(int documentId, int fromLine, int toLine);
	void ensureAnalized(int documentId);
	QByteArray saveState(int documentId);
	void restoreState(int documentId, const QByteArray &data);
	void updateSettings(const QStringList &keys);
	QFont defaultEditorFont() const;

signals:
	void settingsUpdateRequest(const QStringList &keys);
	void globalStateUpdateRequest(quint32, quint32);
	void updateInsertMenuRequest();

protected:

	void createPluginSpec();

	void connectGlobalSignalsToEditor(QObject *editor);

	QString initialize(const QStringList &configurationArguments,
		const ExtensionSystem::CommandLine &);
	void changeGlobalState(ExtensionSystem::GlobalState old, ExtensionSystem::GlobalState current);
	void changeCurrentDirectory(const QString &path)
	{
		currentDirectory_ = path;
		updateSettings(QStringList());
		updateUserMacros(QString(), QList<QSharedPointer<Macro> >(), false);
	}
	void start();
	void stop();
	void updateUserMacros(const QString &analizerName, const QList<QSharedPointer<Macro> > &macros, bool rewrite);
private:
	struct Ed {
		Ed()
		{
			e = 0;
			a = 0;
			id = -1;
		}
		Ed(class EditorInstance *ee, Shared::AnalizerInterface *aa, int i)
		{
			a = aa;
			e = ee;
			id = i;
		}
		class EditorInstance *e;
		Shared::AnalizerInterface *a;
		int id;
	};

	QVector< Ed > editors_;
	class SettingsPage *settingsPage_;
	bool teacherMode_;
	bool useKTextEditor_;
//    DocBookViewer::DocBookView * helpViewer_;
	QString currentDirectory_;
	mutable QFont ptMonoFont_;
	bool bundledFontsLoaded_;
};

}

#endif
