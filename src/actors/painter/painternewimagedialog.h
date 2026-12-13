#ifndef PAINTERNEWIMAGEDIALOG_H
#define PAINTERNEWIMAGEDIALOG_H

#include <QDialog>
class QListWidgetItem;

namespace ActorPainter
{

namespace Ui
{
class PainterNewImageDialog;
}

class PainterNewImageDialog : public QDialog
{
	Q_OBJECT

public:
	explicit PainterNewImageDialog(QWidget *parent, class PainterModule *module);
	~PainterNewImageDialog();
	int w() const;
	int h() const;
	QString color() const;
	QString templateFileName() const;
	QString templateName() const;
	bool isTemplate() const;
public slots:
	int exec();
private slots:
	void handleColorChanged(int index);
	void handleTemplateClicked(QListWidgetItem *item);
private:
	QString s_color;
	class PainterModule *m_module;
	Ui::PainterNewImageDialog *ui;
	QStringList sl_templateFiles;
	QStringList sl_templateNames;
};

}

#endif // PAINTERNEWIMAGEDIALOG_H
