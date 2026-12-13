#include "declarativesettingspage_impl.h"
#include <kumir2-libs/extensionsystem/settings.h>

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QToolButton>
#include <QHBoxLayout>
#include <QColorDialog>
#include <QRegExp>

namespace Widgets
{

DeclarativeSettingsPageImpl::DeclarativeSettingsPageImpl(
	DeclarativeSettingsPage *parent
) :
	QObject(parent),
	pClass_(parent)
{
}

void DeclarativeSettingsPageImpl::init()
{
	if (!settings_) {
		return;
	}

	foreach (const QString &key, entries_.keys()) {
		const DeclarativeSettingsPage::Entry &entry = entries_[key];
		if (entry.type == DeclarativeSettingsPage::Integer) {
			int value = settings_->value(key, entry.defaultValue).toInt();
			// Old configurations may contain values below the valid minimum,
			// for example zero widths. Show the default instead of clamping.
			if (entry.minimumValue.isValid() && value < entry.minimumValue.toInt()) {
				value = entry.defaultValue.toInt();
			}
			QSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QSpinBox") {
				control = qobject_cast<QSpinBox *>(widgets_[key]);
			}
			if (control) {
				control->setValue(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Color) {
			QColor value = settings_->value(key, entry.defaultValue).toString();
			if (!value.isValid()) {
				value = QColor(entry.defaultValue.toString());
			}
			QToolButton *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QToolButton") {
				control = qobject_cast<QToolButton *>(widgets_[key]);
			}
			if (control) {
				setButtonColor(control, value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Double) {
			qreal value = settings_->value(key, entry.defaultValue).toDouble();
			if (entry.minimumValue.isValid() && value < entry.minimumValue.toDouble()) {
				value = entry.defaultValue.toDouble();
			}
			QDoubleSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QDoubleSpinBox") {
				control = qobject_cast<QDoubleSpinBox *>(widgets_[key]);
			}
			if (control) {
				control->setValue(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::String) {
			const QString value = settings_->value(key, entry.defaultValue).toString();
			QLineEdit *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QLineEdit") {
				control = qobject_cast<QLineEdit *>(widgets_[key]);
			}
			if (control) {
				control->setText(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Bool) {
			bool value = settings_->value(key, entry.defaultValue).toBool();
			QCheckBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QCheckBox") {
				control = qobject_cast<QCheckBox *>(widgets_[key]);
			}
			if (control) {
				control->setChecked(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Choice) {
			QComboBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QComboBox") {
				control = qobject_cast<QComboBox *>(widgets_[key]);
			}
			if (control) {
				const QString defaultText = control->itemText(entry.defaultValue.toInt());
				const QString value = settings_->value(key, defaultText).toString();
				int index = control->findText(value);
				if (-1 != index) {
					control->setCurrentIndex(index);
				}
			}
		} else {
			qFatal("Not implemented");
		}
	}
}

void DeclarativeSettingsPageImpl::resetToDefaults()
{
	foreach (const QString &key, entries_.keys()) {
		const DeclarativeSettingsPage::Entry entry = entries_[key];
		if (entry.type == DeclarativeSettingsPage::Integer) {
			int value = entry.defaultValue.toInt();
			QSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QSpinBox") {
				control = qobject_cast<QSpinBox *>(widgets_[key]);
			}
			if (control) {
				control->setValue(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Color) {
			QColor value = entry.defaultValue.toString();
			QToolButton *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QToolButton") {
				control = qobject_cast<QToolButton *>(widgets_[key]);
			}
			if (control) {
				setButtonColor(control, value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Double) {
			qreal value = entry.defaultValue.toDouble();
			QDoubleSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QDoubleSpinBox") {
				control = qobject_cast<QDoubleSpinBox *>(widgets_[key]);
			}
			if (control) {
				control->setValue(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::String) {
			const QString value = entry.defaultValue.toString();
			QLineEdit *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QLineEdit") {
				control = qobject_cast<QLineEdit *>(widgets_[key]);
			}
			if (control) {
				control->setText(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Bool) {
			bool value = entry.defaultValue.toBool();
			QCheckBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QCheckBox") {
				control = qobject_cast<QCheckBox *>(widgets_[key]);
			}
			if (control) {
				control->setChecked(value);
			}
		} else if (entry.type == DeclarativeSettingsPage::Choice) {
			QComboBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QComboBox") {
				control = qobject_cast<QComboBox *>(widgets_[key]);
			}
			if (control) {
				control->setCurrentIndex(entry.defaultValue.toInt());
			}
		} else {
			qFatal("Not implemented");
		}
	}
}

void DeclarativeSettingsPageImpl::accept()
{
	if (!settings_) {
		return;
	}
	foreach (const QString &key, entries_.keys()) {
		const DeclarativeSettingsPage::Entry entry = entries_[key];
		if (entry.type == DeclarativeSettingsPage::Integer) {
			QSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QSpinBox") {
				control = qobject_cast<QSpinBox *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, control->value());
			}
		} else if (entry.type == DeclarativeSettingsPage::Color) {
			QToolButton *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QToolButton") {
				control = qobject_cast<QToolButton *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, buttonColor(control).name());
			}
		} else if (entry.type == DeclarativeSettingsPage::Double) {
			QDoubleSpinBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QDoubleSpinBox") {
				control = qobject_cast<QDoubleSpinBox *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, control->value());
			}
		} else if (entry.type == DeclarativeSettingsPage::String) {
			QLineEdit *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QLineEdit") {
				control = qobject_cast<QLineEdit *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, control->text());
			}
		} else if (entry.type == DeclarativeSettingsPage::Bool) {
			QCheckBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QCheckBox") {
				control = qobject_cast<QCheckBox *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, control->isChecked());
			}
		} else if (entry.type == DeclarativeSettingsPage::Choice) {
			QComboBox *control = 0;
			if (widgets_.contains(key) && QString(widgets_[key]->metaObject()->className()) == "QComboBox") {
				control = qobject_cast<QComboBox *>(widgets_[key]);
			}
			if (control) {
				settings_->setValue(key, control->currentText());
			}
		} else {
			qFatal("Not implemented");
		}
	}
	emit pClass_->settingsChanged(entries_.keys());
}

void DeclarativeSettingsPageImpl::addIntegerField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QSpinBox *control = new QSpinBox(pClass_);
	if (entry.defaultValue.isValid()) {
		control->setValue(entry.defaultValue.toInt());
	}
	if (entry.minimumValue.isValid()) {
		control->setMinimum(entry.minimumValue.toInt());
	}
	if (entry.maximumValue.isValid()) {
		control->setMaximum(entry.maximumValue.toInt());
	}
	widgets_[key] = control;
	addField(entry.title, control);
}

void DeclarativeSettingsPageImpl::addRealField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QDoubleSpinBox *control = new QDoubleSpinBox(pClass_);
	control->setDecimals(6);
	if (entry.defaultValue.isValid()) {
		control->setValue(entry.defaultValue.toDouble());
	}
	if (entry.minimumValue.isValid()) {
		control->setMinimum(entry.minimumValue.toDouble());
	}
	if (entry.maximumValue.isValid()) {
		control->setMaximum(entry.maximumValue.toDouble());
	}
	widgets_[key] = control;
	addField(entry.title, control);
}

void DeclarativeSettingsPageImpl::addStringField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QLineEdit *control = new QLineEdit(pClass_);
	if (entry.defaultValue.isValid()) {
		control->setText(entry.defaultValue.toString());
	}
	widgets_[key] = control;
	addField(entry.title, control);
}

void DeclarativeSettingsPageImpl::addChoiceField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QComboBox *control = new QComboBox(pClass_);
	control->addItems(entry.items);
	if (entry.defaultValue.isValid()) {
		control->setCurrentIndex(entry.defaultValue.toInt());
	}
	widgets_[key] = control;
	addField(entry.title, control);
}

void DeclarativeSettingsPageImpl::addBoolField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QCheckBox *control = new QCheckBox(entry.title, pClass_);
	if (entry.defaultValue.isValid()) {
		control->setChecked(entry.defaultValue.toBool());
	}
	widgets_[key] = control;
	addField("", control);
}

void DeclarativeSettingsPageImpl::addColorField(const QString &key, const DeclarativeSettingsPage::Entry &entry)
{
	QToolButton *control = new QToolButton(pClass_);
	control->setFixedSize(28, 22);
	control->setAutoRaise(false);
	QColor defColor(Qt::black);
	if (entry.defaultValue.isValid()) {
		defColor = QColor(entry.defaultValue.toString());
	}
	setButtonColor(control, defColor);
	connect(control, SIGNAL(clicked()), this, SLOT(showColorDialog()));
	widgets_[key] = control;
	addField(entry.title, control);
}

void DeclarativeSettingsPageImpl::addField(const QString &labelText, QWidget *controlWidget)
{
	QWidget *c = new QWidget(pClass_);
	QHBoxLayout *cl = new QHBoxLayout(c);
	cl->setContentsMargins(0, 0, 0, 0);
	cl->setSpacing(8);
	if (!labelText.isEmpty()) {
		QLabel *lbl = new QLabel(labelText + ":");
		lbl->setBuddy(controlWidget);
		cl->addWidget(lbl);
		cl->addStretch();
	}
	cl->addWidget(controlWidget);
	pClass_->layout()->addWidget(c);
}

void DeclarativeSettingsPageImpl::showColorDialog()
{
	QToolButton *b = qobject_cast<QToolButton *>(sender());
	if (!b) {
		return;
	}
	QColor c = QColorDialog::getColor(
			buttonColor(b),
			pClass_,
			tr("Choose color")
		);
	if (c.isValid()) {
		setButtonColor(b, c);
	}
}

void DeclarativeSettingsPageImpl::setButtonColor(QToolButton *btn, const QColor &color)
{
	QString style = QString("QToolButton { border: 1px solid ") + color.darker().name() + QString("; ") +
		QString("              border-radius: 4px; ") +
		QString("              background-color: ") + color.name() +
		QString("            }") +
		QString("QToolButton::pressed { background-color: ") + color.darker(50).name() + QString(" }");

	btn->setStyleSheet(style);
}

QColor DeclarativeSettingsPageImpl::buttonColor(const QToolButton *b)
{
	QString style = b->styleSheet();
	QRegExp rxBgColor("background-color:\\s*(\\S+)");
	if (rxBgColor.indexIn(style) != -1) {
		QString color = rxBgColor.cap(1);
		return QColor(color);
	} else {
		return QColor(Qt::black);
	}
}


} // namespace Widgets
