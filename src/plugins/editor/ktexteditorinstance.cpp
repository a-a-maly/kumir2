#include "ktexteditorinstance.h"
#include "editorplugin.h"

#include <KTextEditor/Cursor>
#include <KTextEditor/Document>
#include <KTextEditor/Editor>
#include <KTextEditor/View>
#include <KActionCollection>

#include <KSyntaxHighlighting/Repository>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTextCodec>
#include <QTimer>
#include <QToolTip>
#include <QVBoxLayout>
#include <QtMath>

#include <kumir2/plugininterface.h>
#include <kumir2-libs/extensionsystem/pluginmanager.h>

namespace Editor {

namespace {

QString kumirSyntaxXml()
{
	return QString::fromUtf8(R"XML(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE language>
<language name="Kumir" section="Scripts" extensions="*.kum" mimetype="text/x-kumir"
          version="1" kateversion="5.0" indenter="none" casesensitive="0"
          author="Kumir 2" license="GPLv2">
  <highlighting>
    <list name="primaryKeywords">
      <item>алг</item><item>нач</item><item>кон</item><item>арг</item><item>рез</item>
      <item>знач</item><item>если</item><item>то</item><item>иначе</item><item>все</item>
      <item>всё</item><item>выбор</item><item>при</item><item>для</item><item>от</item>
      <item>до</item><item>шаг</item><item>нц</item><item>кц</item><item>нц_для</item>
      <item>кц_для</item><item>нц_пока</item><item>кц_пока</item><item>ввод</item>
      <item>вывод</item><item>утв</item><item>да</item><item>нет</item><item>импорт</item>
      <item>из</item><item>использовать</item><item>и</item><item>или</item><item>не</item>
      <item>алгоритм</item>
      <item>program</item><item>begin</item><item>end</item><item>if</item><item>then</item>
      <item>else</item><item>fi</item><item>loop</item><item>while</item><item>for</item>
      <item>from</item><item>to</item><item>step</item><item>input</item><item>output</item>
      <item>assert</item><item>import</item><item>and</item><item>or</item><item>not</item>
      <item>alg</item><item>arg</item><item>res</item><item>val</item><item>choose</item>
      <item>case</item><item>true</item><item>false</item>
    </list>
    <list name="builtins">
      <item>sin</item><item>cos</item><item>tg</item><item>ctg</item><item>arcsin</item>
      <item>arccos</item><item>arctg</item><item>exp</item><item>ln</item><item>lg</item>
      <item>sqrt</item><item>abs</item><item>int</item><item>div</item><item>mod</item>
      <item>min</item><item>max</item><item>длина</item><item>код</item><item>символ</item>
    </list>
    <list name="types">
      <item>цел</item><item>вещ</item><item>лог</item><item>сим</item><item>лит</item>
      <item>таб</item><item>файл</item><item>запись</item>
      <item>integer</item><item>real</item><item>bool</item><item>char</item><item>string</item>
    </list>
    <contexts>
      <context name="Normal" attribute="Normal Text" lineEndContext="#stay">
        <keyword attribute="Keyword" String="primaryKeywords" />
        <keyword attribute="Data Type" String="types" />
        <keyword attribute="Builtin" String="builtins" />
        <RegExpr attribute="Number" context="#stay" String="\b\d+(\.\d+)?\b" />
        <DetectChar char="|" attribute="Comment" context="Comment" />
        <DetectChar char="!" attribute="Comment" context="Comment" />
        <DetectChar char="&quot;" attribute="String" context="StringDouble" />
        <DetectChar char="'" attribute="String" context="StringSingle" />
        <StringDetect attribute="Operator" context="#stay" String=":=" />
        <RegExpr attribute="Operator" context="#stay" String="(\*\*|&lt;=|&gt;=|&lt;&gt;|[+\-*/=&lt;&gt;:;,.()\[\]])" />
      </context>
      <context name="Comment" attribute="Comment" lineEndContext="#pop" />
      <context name="StringDouble" attribute="String" lineEndContext="#pop">
        <DetectChar attribute="String" context="#pop" char="&quot;" />
      </context>
      <context name="StringSingle" attribute="String" lineEndContext="#pop">
        <DetectChar attribute="String" context="#pop" char="'" />
      </context>
    </contexts>
    <itemDatas>
      <itemData name="Normal Text" defStyleNum="dsNormal" spellChecking="false" />
      <itemData name="Keyword" defStyleNum="dsFunction" spellChecking="false" bold="1" />
      <itemData name="Data Type" defStyleNum="dsDataType" spellChecking="false" />
      <itemData name="Number" defStyleNum="dsDecVal" spellChecking="false" />
      <itemData name="String" defStyleNum="dsString" spellChecking="false" />
      <itemData name="Comment" defStyleNum="dsComment" spellChecking="false" italic="1" />
      <itemData name="Operator" defStyleNum="dsOperator" spellChecking="false" />
      <itemData name="Builtin" defStyleNum="dsExtension" spellChecking="false" />
    </itemDatas>
  </highlighting>
  <general>
    <comments>
      <comment name="singleLine" start="|" />
      <comment name="singleLine" start="!" />
    </comments>
    <keywords casesensitive="0" />
  </general>
</language>
)XML");
}

QAction *viewAction(KTextEditor::View *view, const char *name)
{
	if (!view || !view->actionCollection()) {
		return 0;
	}
	return view->actionCollection()->action(QString::fromLatin1(name));
}

} // namespace

class KteIndentGuides : public QWidget
{
public:
	explicit KteIndentGuides(KteEditorInstance *owner)
		: QWidget(owner->view_)
		, owner_(owner)
	{
		setAttribute(Qt::WA_TransparentForMouseEvents, true);
		setAttribute(Qt::WA_NoSystemBackground, true);
		setAttribute(Qt::WA_TranslucentBackground, true);
		setFocusPolicy(Qt::NoFocus);
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		KTextEditor::View *view = owner_->view_;
		if (!view || !owner_->document_) {
			return;
		}
		const int first = view->firstDisplayedLine();
		const int last = view->lastDisplayedLine();
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setPen(Qt::NoPen);
		if (owner_->highlightedLine_ >= 0
				&& owner_->highlightColor_.isValid()
				&& owner_->highlightedLine_ >= first
				&& owner_->highlightedLine_ <= last) {
			const int y = view->cursorToCoordinate(
				KTextEditor::Cursor(owner_->highlightedLine_, 0)).y();
			const int yNext = view->cursorToCoordinate(
				KTextEditor::Cursor(owner_->highlightedLine_ + 1, 0)).y();
			int lh = yNext - y;
			if (lh <= 0) {
				lh = fontMetrics().height();
			}
			QColor background = owner_->highlightColor_;
			background.setAlpha(56);
			p.fillRect(QRect(0, y, width(), lh), background);
		}
		QColor color =
			QColor(view->theme().textColor(KSyntaxHighlighting::Theme::Comment));
		if (!color.isValid()) {
			color = palette().color(QPalette::PlaceholderText);
		}
		if (!color.isValid()) {
			color = palette().color(QPalette::Disabled, QPalette::Text);
		}
		if (!color.isValid()) {
			color = palette().color(QPalette::Text);
		}
		color.setAlpha(150);
		p.setBrush(color);
		for (int line = first; line <= last; ++line) {
			const int spaces = owner_->leadingSpaces(line);
			if (spaces < 2) {
				continue;
			}
			const QPoint origin =
				view->cursorToCoordinate(KTextEditor::Cursor(line, 0));
			const QPoint nextColumn =
				view->cursorToCoordinate(KTextEditor::Cursor(line, 1));
			const QPoint nextLine =
				view->cursorToCoordinate(KTextEditor::Cursor(line + 1, 0));
			int cw = nextColumn.x() - origin.x();
			int lh = nextLine.y() - origin.y();
			if (cw <= 0) {
				cw = fontMetrics().horizontalAdvance(QLatin1Char(' '));
			}
			if (lh <= 0) {
				lh = fontMetrics().height();
			}
			const int dotSize = qMax(2, qMin(lh / 3, cw / 3));
			for (int level = 0; level * 2 < spaces; ++level) {
				const int x =
					view->cursorToCoordinate(KTextEditor::Cursor(line, level * 2)).x();
				QRect dot(
					x + (cw - dotSize) / 2,
					origin.y() + lh - dotSize - qMax(1, lh / 12),
					dotSize,
					dotSize
				);
				p.drawRect(dot);
			}
		}
	}

private:
	KteEditorInstance *owner_;
};

class KteErrorStrip : public QWidget
{
public:
	explicit KteErrorStrip(KteEditorInstance *owner)
		: QWidget(owner->view_)
		, owner_(owner)
	{
		setAttribute(Qt::WA_NoSystemBackground, true);
		setAttribute(Qt::WA_TranslucentBackground, true);
		setMouseTracking(true);
		setCursor(Qt::ArrowCursor);
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		KTextEditor::View *view = owner_->view_;
		if (!view || !owner_->document_) {
			return;
		}
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setPen(Qt::NoPen);

		const int first = view->firstDisplayedLine();
		const int last = view->lastDisplayedLine();
		for (int line = first; line <= last; ++line) {
			const int y =
				view->cursorToCoordinate(KTextEditor::Cursor(line, 0)).y();
			const int yNext =
				view->cursorToCoordinate(KTextEditor::Cursor(line + 1, 0)).y();
			int lh = yNext - y;
			if (lh <= 0) {
				lh = fontMetrics().height();
			}

			if (line == owner_->highlightedLine_
					&& owner_->highlightColor_.isValid()) {
				QColor bg = owner_->highlightColor_;
				bg.setAlpha(64);
				p.fillRect(QRect(0, y, width(), lh), bg);
			}

			if (owner_->lineErrors_.contains(line)) {
				p.setBrush(QColor(220, 50, 47));
				p.drawRoundedRect(QRect(1, y + 2, 4, qMax(2, lh - 4)), 2, 2);
			}

			if (owner_->marginTexts_.contains(line)) {
				p.setBrush(owner_->marginTexts_.value(line).second);
				p.drawRoundedRect(
					QRect(width() - 6, y + 2, 5, qMax(2, lh - 4)), 2, 2
				);
			}
		}
	}

	bool event(QEvent *event) override
	{
		if (event->type() == QEvent::ToolTip) {
			QHelpEvent *help = static_cast<QHelpEvent *>(event);
			const int line = lineAt(help->pos().y());
			QString text;
			if (line >= 0 && owner_->lineErrors_.contains(line)) {
				text = owner_->lineErrors_.value(line).join(QLatin1Char('\n'));
			} else if (line >= 0 && owner_->marginTexts_.contains(line)) {
				text = owner_->marginTexts_.value(line).first;
			}
			if (!text.isEmpty()) {
				QToolTip::showText(help->globalPos(), text, this);
			} else {
				QToolTip::hideText();
			}
			return true;
		}
		return QWidget::event(event);
	}

private:
	int lineAt(int y) const
	{
		KTextEditor::View *view = owner_->view_;
		if (!view || !owner_->document_) {
			return -1;
		}
		const int first = view->firstDisplayedLine();
		for (int line = first; line < owner_->document_->lines(); ++line) {
			const int start =
				view->cursorToCoordinate(KTextEditor::Cursor(line, 0)).y();
			const int end =
				view->cursorToCoordinate(KTextEditor::Cursor(line + 1, 0)).y();
			if (y >= start && y < end) {
				return line;
			}
			if (start > height()) {
				break;
			}
		}
		return -1;
	}

	KteEditorInstance *owner_;
};

KteEditorInstance::KteEditorInstance(
	EditorPlugin *plugin,
	Shared::AnalizerInterface *analizer,
	Shared::Analizer::InstanceInterface *analizerInstance
)
	: QWidget()
	, plugin_(plugin)
	, analizerPlugin_(analizer)
	, analizerInstance_(analizerInstance)
	, document_(0)
	, view_(0)
	, indentGuides_(0)
	, errorStrip_(0)
	, editMenu_(0)
	, toggleBreakpointAction_(0)
	, analysisTimer_(new QTimer(this))
	, hiddenLineStart_(-1)
	, guardIndents_(false)
	, notSaved_(true)
	, highlightedLine_(-1)
{
	ensureSyntaxDefinition();
	KTextEditor::Editor *editor = KTextEditor::Editor::instance();
	document_ = editor->createDocument(this);
	view_ = document_->createView(this);

	setupUi();
	applyKumirUiConfig();
	updateSettings(QStringList());
	setNotModified();

}

KteEditorInstance::~KteEditorInstance()
{
	// document_ and view_ are children of this widget and are deleted with it.
}

QString KteEditorInstance::syntaxModeName() const
{
	const QString suffix = analizerPlugin_
		? analizerPlugin_->defaultDocumentFileNameSuffix().toLower()
		: QString();
	if (suffix == QString::fromLatin1("kum")) {
		return QString::fromLatin1("Kumir");
	}
	if (suffix == QString::fromLatin1("py")) {
		return QString::fromLatin1("Python");
	}
	if (suffix == QString::fromLatin1("htm") || suffix == QString::fromLatin1("html")) {
		return QString::fromLatin1("HTML");
	}
	return QString::fromLatin1("None");
}

void KteEditorInstance::ensureSyntaxDefinition()
{
	static bool ensured = false;
	if (ensured) {
		return;
	}
	ensured = true;
	const QString dir =
		QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
		+ QString::fromLatin1("/org.kde.syntax-highlighting/syntax");
	QDir().mkpath(dir);
	const QString path = dir + QString::fromLatin1("/kumir.xml");
	const QByteArray expected = kumirSyntaxXml().toUtf8();
	bool needsWrite = true;
	QFile existing(path);
	if (existing.open(QIODevice::ReadOnly)) {
		needsWrite = existing.readAll() != expected;
	}
	if (needsWrite) {
		QFile out(path);
		if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
			out.write(expected);
		}
	}
	if (KTextEditor::Editor::instance()) {
		KSyntaxHighlighting::Repository &repository =
			const_cast<KSyntaxHighlighting::Repository &>(
				KTextEditor::Editor::instance()->repository()
			);
		repository.reload();
	}
}

void KteEditorInstance::setupUi()
{
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	layout->addWidget(view_);

	indentGuides_ = new KteIndentGuides(this);
	errorStrip_ = new KteErrorStrip(this);

	view_->installEventFilter(this);

	connect(
		view_, &KTextEditor::View::cursorPositionChanged,
		this, [this](KTextEditor::View *, KTextEditor::Cursor cursor) {
			emit cursorPositionChanged(
				uint(qMax(0, cursor.line())),
				uint(qMax(0, cursor.column()))
			);
		}
	);
	connect(document_, &KTextEditor::Document::textChanged, this, [this]() {
		scheduleAnalysis();
		emitCleanState();
		updateOverlays();
	});
	connect(document_, &KTextEditor::Document::marksChanged, this, [this]() {
		updateOverlays();
	});
	connect(
		view_, &KTextEditor::View::displayRangeChanged,
		this, [this](KTextEditor::View *) { updateOverlays(); }
	);
	connect(analysisTimer_, &QTimer::timeout, this, [this]() {
		if (analizerInstance_) {
			analizerInstance_->setSourceText(analizerSourceText());
		}
		updateFromAnalizer();
	});
	analysisTimer_->setSingleShot(true);

	editMenu_ = new QMenu(tr("&Edit"), this);
	editMenu_->setProperty("menuRole", QString::fromLatin1("edit"));
	QAction *undo = viewAction(view_, "edit_undo");
	QAction *redo = viewAction(view_, "edit_redo");
	QAction *cut = viewAction(view_, "edit_cut");
	QAction *copy = viewAction(view_, "edit_copy");
	QAction *paste = viewAction(view_, "edit_paste");
	QAction *selectAll = viewAction(view_, "edit_select_all");
	QAction *find = viewAction(view_, "edit_find");
	QAction *replace = viewAction(view_, "edit_replace");
	QAction *toggleComment = viewAction(view_, "tools_toggle_comment");
	if (undo) editMenu_->addAction(undo);
	if (redo) editMenu_->addAction(redo);
	editMenu_->addSeparator();
	if (cut) editMenu_->addAction(cut);
	if (copy) editMenu_->addAction(copy);
	if (paste) editMenu_->addAction(paste);
	editMenu_->addSeparator();
	if (selectAll) editMenu_->addAction(selectAll);
	if (find) editMenu_->addAction(find);
	if (replace) editMenu_->addAction(replace);
	if (toggleComment) {
		editMenu_->addSeparator();
		editMenu_->addAction(toggleComment);
	}
	editMenu_->addSeparator();
	editMenu_->addAction(toggleBreakpointAction());

	const QList<QAction *> toolbarCandidates =
		QList<QAction *>() << cut << copy << paste << undo << redo;
	for (int i = 0; i < toolbarCandidates.size(); ++i) {
		if (toolbarCandidates.at(i)) {
			toolBarActions_ << toolbarCandidates.at(i);
		}
	}

	// Hand the menu to the view so KTextEditor shows it on right click,
	// including when the click lands on its internal text widget.
	view_->setContextMenu(editMenu_);
}

void KteEditorInstance::applyKumirUiConfig()
{
	const QColor background = QApplication::palette().color(QPalette::Window);
	const QString themeName = background.lightness() < 128
		? QString::fromLatin1("Breeze Dark")
		: QString::fromLatin1("Breeze Light");
	view_->setConfigValue(QString::fromLatin1("theme"), themeName);
	view_->setConfigValue(QString::fromLatin1("line-numbers"), true);
	view_->setConfigValue(QString::fromLatin1("folding-bar"), false);
	view_->setConfigValue(QString::fromLatin1("icon-bar"), false);
	view_->setConfigValue(QString::fromLatin1("dynamic-word-wrap"), false);
	view_->setConfigValue(QString::fromLatin1("scrollbar-minimap"), false);
	view_->setConfigValue(QString::fromLatin1("scrollbar-preview"), false);
	const int indentWidth = hardIndents() ? 2 : 4;
	view_->setConfigValue(QString::fromLatin1("tab-width"), indentWidth);
	document_->setConfigValue(QString::fromLatin1("tab-width"), indentWidth);
	document_->setConfigValue(QString::fromLatin1("indent-width"), indentWidth);
	document_->setConfigValue(QString::fromLatin1("on-the-fly-spellcheck"), false);
	document_->setHighlightingMode(syntaxModeName());

}

void KteEditorInstance::setEditorFont(const QFont &font)
{
	editorFont_ = font;
	if (view_) {
		view_->setFont(font);
	}
	if (indentGuides_) {
		indentGuides_->setFont(font);
	}
	if (errorStrip_) {
		errorStrip_->setFont(font);
	}
}

void KteEditorInstance::updateSettings(const QStringList &keys)
{
	Q_UNUSED(keys);
	if (plugin_) {
		setEditorFont(plugin_->defaultEditorFont());
	}
	applyKumirUiConfig();
	updateOverlays();
}

bool KteEditorInstance::hardIndents() const
{
	return analizerPlugin_
		&& Shared::AnalizerInterface::HardIndents
			== analizerPlugin_->indentsBehaviour();
}

bool KteEditorInstance::isTeacherMode() const
{
	return plugin_ && plugin_->teacherMode_;
}

int KteEditorInstance::leadingSpaces(int line) const
{
	if (!document_ || line < 0 || line >= document_->lines()) {
		return 0;
	}
	const QString text = document_->line(line);
	int result = 0;
	while (result < text.length()
			&& (text.at(result) == QLatin1Char(' ')
				|| text.at(result) == QLatin1Char('\t'))) {
		if (text.at(result) == QLatin1Char('\t')) {
			result += 4 - (result % 4);
		} else {
			++result;
		}
	}
	return result;
}

QString KteEditorInstance::stripLeadingWhitespace(const QString &line) const
{
	int i = 0;
	while (i < line.length()
			&& (line.at(i) == QLatin1Char(' ')
				|| line.at(i) == QLatin1Char('\t'))) {
		++i;
	}
	return line.mid(i);
}

QString KteEditorInstance::analizerSourceText() const
{
	return document_ ? document_->text() : QString();
}

void KteEditorInstance::scheduleAnalysis(int delayMs)
{
	if (analysisTimer_) {
		analysisTimer_->start(delayMs);
	}
}

void KteEditorInstance::applyHardIndents()
{
	if (!hardIndents() || !analizerInstance_ || !document_ || guardIndents_) {
		return;
	}
	const QList<QPoint> ranks = analizerInstance_->lineRanks();
	const int lines = qMin(document_->lines(), ranks.size());
	if (lines <= 0) {
		return;
	}

	QVector<int> levels(lines, 0);
	int level = 0;
	for (int i = 0; i < lines; ++i) {
		level = qMax(0, level + ranks.at(i).x());
		levels[i] = level;
		level = qMax(0, level + ranks.at(i).y());
	}

	bool changed = false;
	for (int i = 0; i < lines; ++i) {
		if (protectedLines_.contains(i)) {
			continue;
		}
		const QString line = document_->line(i);
		int current = 0;
		while (current < line.length()
				&& (line.at(current) == QLatin1Char(' ')
					|| line.at(current) == QLatin1Char('\t'))) {
			++current;
		}
		if (current != levels.at(i) * 2
				|| line.left(current).contains(QLatin1Char('\t'))) {
			changed = true;
			break;
		}
	}
	if (!changed) {
		return;
	}

	const KTextEditor::Cursor cursor = view_->cursorPosition();
	const int cursorOldLeading = cursor.line() >= 0 && cursor.line() < lines
		? leadingSpaces(cursor.line()) : 0;
	guardIndents_ = true;
	{
		KTextEditor::Document::EditingTransaction transaction(document_);
		for (int i = 0; i < lines; ++i) {
			if (protectedLines_.contains(i)) {
				continue;
			}
			const QString line = document_->line(i);
			int current = 0;
			while (current < line.length()
					&& (line.at(current) == QLatin1Char(' ')
						|| line.at(current) == QLatin1Char('\t'))) {
				++current;
			}
			const QString desired(levels.at(i) * 2, QLatin1Char(' '));
			if (line.left(current) != desired) {
				document_->replaceText(
					KTextEditor::Range(
						KTextEditor::Cursor(i, 0),
						KTextEditor::Cursor(i, current)
					),
					desired
				);
			}
		}
	}
	guardIndents_ = false;

	const int cursorLine = cursor.line();
	if (cursorLine >= 0 && cursorLine < lines && !protectedLines_.contains(cursorLine)) {
		const int shift = 2 * levels.at(cursorLine) - cursorOldLeading;
		KTextEditor::Cursor updated(cursorLine, qMax(0, cursor.column() + shift));
		view_->setCursorPosition(updated);
	}
	updateOverlays();
}

void KteEditorInstance::updateFromAnalizer()
{
	if (!document_) {
		return;
	}
	if (analizerInstance_) {
		const QList<Shared::Analizer::Error> errors = analizerInstance_->errors();
		lineErrors_.clear();
		for (int i = 0; i < errors.size(); ++i) {
			const Shared::Analizer::Error &error = errors.at(i);
			if (error.line >= 0 && error.line < document_->lines()) {
				lineErrors_[error.line].append(error.message);
			}
		}
		applyHardIndents();
	}
	updateMarginMarks();
	updateOverlays();
}

void KteEditorInstance::updateMarginMarks()
{
	if (!document_) {
		return;
	}
	for (int line = 0; line < document_->lines(); ++line) {
		document_->removeMark(
			line, KTextEditor::Document::Error | KTextEditor::Document::Execution
		);
	}
	for (QHash<int, QStringList>::const_iterator it = lineErrors_.constBegin();
			it != lineErrors_.constEnd(); ++it) {
		if (it.key() >= 0 && it.key() < document_->lines()) {
			document_->addMark(it.key(), KTextEditor::Document::Error);
		}
	}
	if (highlightedLine_ >= 0 && highlightedLine_ < document_->lines()) {
		document_->addMark(highlightedLine_, KTextEditor::Document::Execution);
	}
}

void KteEditorInstance::updateOverlays()
{
	if (!view_) {
		return;
	}
	if (indentGuides_) {
		indentGuides_->setGeometry(view_->rect());
		indentGuides_->update();
		indentGuides_->raise();
	}
	if (errorStrip_) {
		const int stripWidth = 14;
		int right = view_->width();
		if (QScrollBar *scrollBar = view_->findChild<QScrollBar *>()) {
			if (scrollBar->isVisible()) {
				right = qMin(right, scrollBar->x());
			}
		}
		const QRect rect(
			qMax(0, right - stripWidth),
			0,
			stripWidth,
			view_->height()
		);
		errorStrip_->setGeometry(rect);
		errorStrip_->update();
		errorStrip_->raise();
	}
}

bool KteEditorInstance::eventFilter(QObject *obj, QEvent *event)
{
	if (obj == view_) {
		if (event->type() == QEvent::Resize) {
			updateOverlays();
		} else if (event->type() == QEvent::KeyPress) {
			QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
			if (!document_ || !document_->isReadWrite()) {
				return false;
			}
			const int line = view_->cursorPosition().line();
			if (protectedLines_.contains(line)) {
				const bool textInput =
					!keyEvent->text().isEmpty()
					&& keyEvent->modifiers() == Qt::NoModifier;
				const bool editingKey =
					keyEvent->key() == Qt::Key_Backspace
					|| keyEvent->key() == Qt::Key_Delete
					|| keyEvent->key() == Qt::Key_Return
					|| keyEvent->key() == Qt::Key_Enter
					|| keyEvent->key() == Qt::Key_Tab;
				if (textInput || editingKey
						|| keyEvent->matches(QKeySequence::Paste)
						|| keyEvent->matches(QKeySequence::Cut)) {
					return true;
				}
			}
			if ((keyEvent->key() == Qt::Key_Return
					|| keyEvent->key() == Qt::Key_Enter)
					&& (keyEvent->modifiers() & ~Qt::KeypadModifier) == 0) {
				insertNewline();
				return true;
			}
			if (keyEvent->key() == Qt::Key_Tab
					&& keyEvent->modifiers() == Qt::NoModifier) {
				insertTabIndent();
				return true;
			}
			if (keyEvent->key() == Qt::Key_Backspace
					&& keyEvent->modifiers() == Qt::NoModifier
					&& backspaceToTabStop()) {
				return true;
			}
		}
	}
	return QWidget::eventFilter(obj, event);
}

void KteEditorInstance::insertNewline()
{
	const KTextEditor::Cursor cursor = view_->cursorPosition();
	const QString line = document_->line(cursor.line());
	const QString leading = line.left(leadingSpaces(cursor.line()));
	document_->insertText(cursor, QString::fromLatin1("\n") + leading);
	view_->setCursorPosition(
		KTextEditor::Cursor(cursor.line() + 1, leading.length())
	);
	scheduleAnalysis(80);
}

void KteEditorInstance::insertTabIndent()
{
	const int stop = hardIndents() ? 2 : 4;
	const KTextEditor::Cursor cursor = view_->cursorPosition();
	const int spaces = stop - (cursor.column() % stop);
	document_->insertText(cursor, QString(spaces, QLatin1Char(' ')));
	view_->setCursorPosition(
		KTextEditor::Cursor(cursor.line(), cursor.column() + spaces)
	);
}

bool KteEditorInstance::backspaceToTabStop()
{
	KTextEditor::Range selection = view_->selectionRange();
	if (selection.isValid() && !selection.isEmpty()) {
		return false;
	}
	const KTextEditor::Cursor cursor = view_->cursorPosition();
	const QString line = document_->line(cursor.line());
	const QString before = line.left(cursor.column());
	if (before.isEmpty() || !before.trimmed().isEmpty()) {
		return false;
	}
	const int stop = hardIndents() ? 2 : 4;
	int count = cursor.column() % stop;
	if (count == 0) {
		count = qMin(stop, cursor.column());
	}
	document_->removeText(
		KTextEditor::Range(
			KTextEditor::Cursor(cursor.line(), cursor.column() - count),
			cursor
		)
	);
	return true;
}

void KteEditorInstance::updateInsertMenu()
{
	// KTextEditor owns insert/completion actions; nothing to rebuild here.
}

bool KteEditorInstance::isModified() const
{
	return document_ && document_->isModified();
}

void KteEditorInstance::setNotModified()
{
	if (document_) {
		document_->setModified(false);
	}
	notSaved_ = false;
	emitCleanState();
}

void KteEditorInstance::emitCleanState()
{
	if (document_) {
		emit documentCleanChanged(!document_->isModified());
	}
}

void KteEditorInstance::loadDocument(
	QIODevice *device,
	const QString &fileNameSuffix,
	const QString &sourceEncoding,
	const QUrl &sourceUrl, QString *error
)
{
	const QByteArray bytes = device->readAll();
	Shared::Analizer::SFData data;
	if (analizerPlugin_) {
		data = analizerPlugin_->sourceFileHandler()->fromBytes(bytes, sourceEncoding);
	} else {
		QTextCodec *codec = QTextCodec::codecForName(sourceEncoding.toLatin1());
		if (!codec) {
			codec = QTextCodec::codecForLocale();
		}
		data.hasHiddenText = false;
		data.visibleText = codec->toUnicode(bytes);
	}
	data.canonicalSourceLanguageName = fileNameSuffix;
	data.sourceUrl = sourceUrl;
	loadDocument(data, error);
}

void KteEditorInstance::loadDocument(const QString &fileName, QString *error)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly)) {
		if (error) {
			*error = tr("Can't open file %1 for reading").arg(fileName);
		}
		return;
	}
	const QString localPath = QFileInfo(file).absoluteFilePath();
	const QString suffix = QFileInfo(file).suffix();
	const QUrl url = QUrl::fromLocalFile(localPath);
	loadDocument(&file, suffix, QString(), url, error);
}

void KteEditorInstance::loadDocument(
	const Shared::Analizer::SFData &data, QString *error
)
{
	Q_UNUSED(error);
	if (!analizerInstance_) {
		QList<Shared::AnalizerInterface *> analizers =
			ExtensionSystem::PluginManager::instance()
			->findPlugins<Shared::AnalizerInterface>();
		for (int i = 0; i < analizers.size(); ++i) {
			if (analizers.at(i)->defaultDocumentFileNameSuffix()
					== data.canonicalSourceLanguageName) {
				analizerPlugin_ = analizers.at(i);
				analizerInstance_ = analizerPlugin_->createInstance();
				if (data.sourceUrl.isLocalFile()) {
					const QString dirName =
						QFileInfo(data.sourceUrl.toLocalFile()).absoluteDir().path();
					analizerInstance_->setSourceDirName(dirName);
				}
				break;
			}
		}
	}
	documentUrl_ = data.sourceUrl;
	applyKumirUiConfig();
	if (analizerInstance_) {
		analizerInstance_->connectUpdateRequest(this, SLOT(updateFromAnalizer()));
	}
	setKumFile(data);
}

void KteEditorInstance::setKumFile(const Shared::Analizer::SFData &data)
{
	notSaved_ = true;
	QString text = data.visibleText;
	hiddenLineStart_ = -1;
	protectedLines_ = data.protectedLineNumbers;
	if (data.hasHiddenText && !data.hiddenText.isEmpty()) {
		if (isTeacherMode()) {
			hiddenLineStart_ = data.visibleText.isEmpty()
				? 0
				: data.visibleText.split(QLatin1Char('\n')).size();
			if (!text.isEmpty()) {
				text += QLatin1Char('\n');
			}
			text += data.hiddenText;
		}
	}
	guardIndents_ = true;
	document_->setText(text);
	guardIndents_ = false;

	marginTexts_.clear();
	highlightedLine_ = -1;
	highlightColor_ = QColor();
	if (analizerInstance_) {
		analizerInstance_->setSourceText(analizerSourceText());
	}
	updateFromAnalizer();
	setNotModified();
}

void KteEditorInstance::setPlainText(const QString &text)
{
	document_->setText(text);
	hiddenLineStart_ = -1;
	protectedLines_.clear();
	if (analizerInstance_) {
		analizerInstance_->setSourceText(analizerSourceText());
	}
	updateFromAnalizer();
}

Shared::Analizer::SFData KteEditorInstance::documentContents() const
{
	Shared::Analizer::SFData data;
	data.hasHiddenText = false;
	const QString all = document_->text();
	QStringList lines = all.split(QLatin1Char('\n'));
	int visibleEnd = lines.size();
	if (hiddenLineStart_ >= 0 && hiddenLineStart_ <= lines.size()) {
		visibleEnd = hiddenLineStart_;
	}
	QStringList visible;
	QStringList hidden;
	for (int i = 0; i < lines.size(); ++i) {
		if (i < visibleEnd) {
			visible << (hardIndents()
				? stripLeadingWhitespace(lines.at(i)) : lines.at(i));
		} else {
			hidden << lines.at(i);
		}
	}
	data.visibleText = visible.join(QLatin1Char('\n'));
	if (!hidden.isEmpty()) {
		data.hasHiddenText = true;
		data.hiddenText = hidden.join(QLatin1Char('\n'));
	}
	for (QSet<int>::const_iterator it = protectedLines_.constBegin();
			it != protectedLines_.constEnd(); ++it) {
		if (*it >= 0 && *it < visible.size()) {
			data.protectedLineNumbers.insert(*it);
		}
	}
	data.canonicalSourceLanguageName =
		analizerPlugin_ ? analizerPlugin_->defaultDocumentFileNameSuffix()
		: QString();
	data.sourceUrl = documentUrl_;
	if (!analizerInstance_) {
		// Not a Kumir source: keep the text verbatim.
		data.visibleText = all;
		data.hiddenText.clear();
		data.hasHiddenText = false;
		data.protectedLineNumbers.clear();
	}
	return data;
}

void KteEditorInstance::saveDocument(const QString &fileName, QString *error)
{
	QFile file(fileName);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		if (error) {
			*error = tr("Can't open file %1 for writing").arg(fileName);
		}
		return;
	}
	saveDocument(&file, error);
}

void KteEditorInstance::saveDocument(QIODevice *device, QString *error)
{
	if (analizerPlugin_) {
		const QByteArray bytes =
			analizerPlugin_->sourceFileHandler()->toBytes(documentContents());
		if (device->write(bytes) != bytes.size()) {
			if (error) {
				*error = tr("Can't write file %1")
					.arg(documentUrl_.toLocalFile());
			}
			return;
		}
	} else {
		const QByteArray bytes = document_->text().toUtf8();
		if (device->write(bytes) != bytes.size()) {
			if (error) {
				*error = tr("Can't write file %1")
					.arg(documentUrl_.toLocalFile());
			}
			return;
		}
	}
	setNotModified();
}

Shared::Analizer::InstanceInterface *KteEditorInstance::analizer()
{
	return analizerInstance_;
}

quint32 KteEditorInstance::errorLinesCount() const
{
	return quint32(lineErrors_.size());
}

void KteEditorInstance::ensureAnalized()
{
	if (analizerInstance_) {
		analizerInstance_->setSourceText(analizerSourceText());
		updateFromAnalizer();
	}
}

void KteEditorInstance::highlightLineGreen(
	int lineNo, quint32 colStart, quint32 colEnd
)
{
	Q_UNUSED(colStart);
	Q_UNUSED(colEnd);
	highlightedLine_ = lineNo;
	highlightColor_ = QColor(0, 160, 0, 64);
	updateMarginMarks();
	updateOverlays();
}

void KteEditorInstance::highlightLineRed(
	int lineNo, quint32 colStart, quint32 colEnd
)
{
	Q_UNUSED(colStart);
	Q_UNUSED(colEnd);
	highlightedLine_ = lineNo;
	highlightColor_ = QColor(200, 32, 32, 64);
	updateMarginMarks();
	updateOverlays();
}

void KteEditorInstance::unhighlightLine()
{
	highlightedLine_ = -1;
	highlightColor_ = QColor();
	updateMarginMarks();
	updateOverlays();
}

void KteEditorInstance::appendMarginText(int lineNo, const QString &text)
{
	if (lineNo < 0 || !document_ || lineNo >= document_->lines()) {
		return;
	}
	QPair<QString, QColor> entry = marginTexts_.value(lineNo);
	if (!entry.first.isEmpty()) {
		entry.first += QString::fromLatin1("; ");
	}
	entry.first += text;
	if (!entry.second.isValid()) {
		entry.second = QColor(220, 50, 47);
	}
	marginTexts_[lineNo] = entry;
	updateOverlays();
}

void KteEditorInstance::setMarginText(
	int lineNo, const QString &text, const QColor &fgColor
)
{
	if (lineNo < 0 || !document_ || lineNo >= document_->lines()) {
		return;
	}
	marginTexts_[lineNo] = qMakePair(text, fgColor);
	updateOverlays();
}

void KteEditorInstance::clearMarginText(int fromLine, int toLine)
{
	const int last = document_ ? document_->lines() - 1 : -1;
	const int start = qMax(0, fromLine);
	const int end = toLine < 0 ? last : qMin(toLine, last);
	for (int line = start; line <= end; ++line) {
		marginTexts_.remove(line);
	}
	updateOverlays();
}

bool KteEditorInstance::supportsContextHelp() const
{
	return analizerInstance_ && analizerInstance_->helper();
}

Shared::Analizer::ApiHelpItem KteEditorInstance::contextHelpItem() const
{
	Shared::Analizer::ApiHelpItem result;
	if (analizerInstance_ && analizerInstance_->helper() && document_) {
		const KTextEditor::Cursor cursor = view_->cursorPosition();
		const int line = cursor.line();
		if (line >= 0 && line < document_->lines()) {
			const QString text = document_->line(line);
			int column = cursor.column();
			if (hardIndents()) {
				column -= leadingSpaces(line);
			}
			result = analizerInstance_->helper()->itemUnderCursor(
				text, line, qMax(0, column), true
			);
		}
	}
	return result;
}

QWidget *KteEditorInstance::widget()
{
	return this;
}

QList<QMenu *> KteEditorInstance::menus() const
{
	QList<QMenu *> result;
	if (editMenu_) {
		result << editMenu_;
	}
	return result;
}

QList<QAction *> KteEditorInstance::toolBarActions() const
{
	return toolBarActions_;
}

QAction *KteEditorInstance::toggleBreakpointAction() const
{
	if (!toggleBreakpointAction_) {
		toggleBreakpointAction_ = new QAction(const_cast<KteEditorInstance *>(this));
		toggleBreakpointAction_->setText(tr("Highlight line on execution"));
		toggleBreakpointAction_->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
		toggleBreakpointAction_->setShortcutContext(Qt::WidgetWithChildrenShortcut);
		toggleBreakpointAction_->setObjectName(
			QString::fromLatin1("toggle-breakpoint")
		);
		connect(
			toggleBreakpointAction_, &QAction::triggered,
			const_cast<KteEditorInstance *>(this),
			&KteEditorInstance::toggleBreakpoint
		);
	}
	return toggleBreakpointAction_;
}

QList<Shared::Editor::Breakpoint> KteEditorInstance::breakpoints() const
{
	QList<Shared::Editor::Breakpoint> result;
	if (!document_) {
		return result;
	}
	for (int line = 0; line < document_->lines(); ++line) {
		if (document_->mark(line) & KTextEditor::Document::BreakpointActive) {
			Shared::Editor::Breakpoint bp;
			bp.lineNo = quint32(line);
			bp.fileName = QString();
			result.append(bp);
		}
	}
	return result;
}

quint32 KteEditorInstance::currentLineNumber() const
{
	return view_ ? quint32(qMax(0, view_->cursorPosition().line())) : 0u;
}

void KteEditorInstance::forceCompleteCompilation()
{
	ensureAnalized();
}

void KteEditorInstance::toggleBreakpoint()
{
	if (!document_) {
		return;
	}
	const int line = view_->cursorPosition().line();
	if (line < 0 || line >= document_->lines()) {
		return;
	}
	const bool has =
		document_->mark(line) & KTextEditor::Document::BreakpointActive;
	if (has) {
		document_->removeMark(line, KTextEditor::Document::BreakpointActive);
		emit breakpointRemoved(quint32(line));
	} else {
		document_->addMark(line, KTextEditor::Document::BreakpointActive);
		emit breakpointCnagedOrInserted(true, quint32(line), 0u, QString());
	}
}

void KteEditorInstance::changeGlobalState(quint32 previous, quint32 current)
{
	Q_UNUSED(previous);
	if (!document_) {
		return;
	}
	const bool editable =
		current == Shared::PluginInterface::GS_Unlocked
		|| current == Shared::PluginInterface::GS_Observe;
	document_->setReadWrite(editable);
}

} // namespace Editor
