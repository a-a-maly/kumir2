#ifndef KTEXTEDITORINSTANCE_H
#define KTEXTEDITORINSTANCE_H

#include <QWidget>
#include <QColor>
#include <QFont>
#include <QHash>
#include <QSet>
#include <QUrl>
#include <QVector>
#include <kumir2/editor_instanceinterface.h>
#include <kumir2/analizerinterface.h>
#include <kumir2/analizer_instanceinterface.h>

class QMenu;
class QAction;
class QTimer;

namespace KTextEditor {
class Document;
class View;
class Cursor;
}

namespace Editor {

class EditorPlugin;

/** Editor instance backed by KTextEditor (KF6).
 *
 * Keeps the legacy Shared::Editor::InstanceInterface contract, but renders and
 * edits the document through KTextEditor::View. Kumir-specific behavior lives
 * here: virtual indentation materialized as spaces, indentation dots, error
 * strip, breakpoints and analizer-driven reindentation.
 */
class KteEditorInstance : public QWidget, public Shared::Editor::InstanceInterface
{
	Q_OBJECT
	Q_INTERFACES(Shared::Editor::InstanceInterface)
public:
	friend class EditorPlugin;
	friend class KteIndentGuides;
	friend class KteErrorStrip;
	explicit KteEditorInstance(
		EditorPlugin *plugin,
		Shared::AnalizerInterface *analizer = 0,
		Shared::Analizer::InstanceInterface *analizerInstance = 0
	);
	~KteEditorInstance();

	// Shared::Editor::InstanceInterface
	bool isModified() const override;
	void setNotModified() override;
	void loadDocument(
		QIODevice *device,
		const QString &fileNameSuffix,
		const QString &sourceEncoding,
		const QUrl &sourceUrl, QString *error
	) override;
	void loadDocument(const QString &fileName, QString *error) override;
	void loadDocument(
		const Shared::Analizer::SFData &data, QString *error
	) override;
	void saveDocument(const QString &fileName, QString *error) override;
	void saveDocument(QIODevice *device, QString *error) override;
	Shared::Analizer::SFData documentContents() const override;
	Shared::Analizer::InstanceInterface *analizer() override;
	quint32 errorLinesCount() const override;
	void ensureAnalized() override;
	void highlightLineGreen(int lineNo, quint32 colStart, quint32 colEnd) override;
	void highlightLineRed(int lineNo, quint32 colStart, quint32 colEnd) override;
	void unhighlightLine() override;
	void appendMarginText(int lineNo, const QString &text) override;
	void setMarginText(int lineNo, const QString &text, const QColor &fgColor) override;
	void clearMarginText(int fromLine = 0, int toLine = -1) override;
	bool supportsContextHelp() const override;
	Shared::Analizer::ApiHelpItem contextHelpItem() const override;
	QWidget *widget() override;
	QList<QMenu *> menus() const override;
	QList<QAction *> toolBarActions() const override;
	QAction *toggleBreakpointAction() const override;
	QList<Shared::Editor::Breakpoint> breakpoints() const override;
	quint32 currentLineNumber() const override;

	// Used by EditorPlugin when a new document is created from a template.
	void setKumFile(const Shared::Analizer::SFData &data);
	void setPlainText(const QString &text);
	bool isTeacherMode() const;

public slots:
	void forceCompleteCompilation() override;
	void updateSettings(const QStringList &keys);
	void changeGlobalState(quint32 previous, quint32 current);
	void updateInsertMenu();
	void toggleBreakpoint();
	void updateFromAnalizer();

signals:
	void documentCleanChanged(bool clean);
	void cursorPositionChanged(uint row, uint column);
	void message(const QString &text);
	void requestHelpForAlgorithm(const QString &package, const QString &function);
	void breakpointCnagedOrInserted(
		bool enabled, quint32 lineNo, quint32 ignoreCount, const QString &condition
	);
	void breakpointRemoved(quint32 lineNo);
	void recordMacroChanged(bool on);
	void keyboardLayoutChanged(QLocale::Language lang, bool capslock, bool shift, bool alt);
	void urlsDragAndDropped(const QList<QUrl> &urls);

protected:
	bool eventFilter(QObject *obj, QEvent *event) override;

private:
	void setupUi();
	void applyKumirUiConfig();
	void ensureSyntaxDefinition();
	QString syntaxModeName() const;
	QString analizerSourceText() const;
	void scheduleAnalysis(int delayMs = 250);
	void applyHardIndents();
	void updateMarginMarks();
	void updateOverlays();
	void emitCleanState();
	void setEditorFont(const QFont &font);
	bool hardIndents() const;
	int leadingSpaces(int line) const;
	QString stripLeadingWhitespace(const QString &line) const;
	void insertNewline();
	void insertTabIndent();
	bool backspaceToTabStop();

	EditorPlugin *plugin_;
	Shared::AnalizerInterface *analizerPlugin_;
	Shared::Analizer::InstanceInterface *analizerInstance_;
	KTextEditor::Document *document_;
	KTextEditor::View *view_;
	class KteIndentGuides *indentGuides_;
	class KteErrorStrip *errorStrip_;
	QMenu *editMenu_;
	QList<QAction *> toolBarActions_;
	mutable QAction *toggleBreakpointAction_;
	QTimer *analysisTimer_;
	QFont editorFont_;
	QUrl documentUrl_;
	int hiddenLineStart_;
	bool guardIndents_;
	bool notSaved_;
	int highlightedLine_;
	QColor highlightColor_;
	QSet<int> protectedLines_;
	QHash<int, QStringList> lineErrors_;
	QHash<int, QPair<QString, QColor> > marginTexts_;
};

} // namespace Editor

#endif // KTEXTEDITORINSTANCE_H
