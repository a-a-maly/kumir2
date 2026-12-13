//
//  draw_turtle_field.cpp
//  Kumir2
//
//  Created by Denis Khachko on 15.12.15.
//

#include "draw_turtle_field.h"

#include <QLabel>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QToolButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLocale>

DrawNavigator::DrawNavigator(QWidget *parent)
	: QFrame(parent)
{
	Zoom = 1.0;

	setFrameShape(QFrame::StyledPanel);
	setFrameShadow(QFrame::Raised);
	setAutoFillBackground(true);

	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(3);

	netLab = new QLabel(tr("Сетка:"), this);
	layout->addWidget(netLab);

	netStepXS = new QDoubleSpinBox(this);
	netStepXS->setLocale(QLocale(QLocale::C));
	netStepXS->setDecimals(4);
	netStepXS->setMinimum(0.0001);
	netStepXS->setMaximum(1000);
	layout->addWidget(netStepXS);

	// The vertical step is calculated from the horizontal one, so its control
	// is kept hidden. It still has to exist because it stores the value.
	netStepYS = new QDoubleSpinBox(this);
	netStepYS->setLocale(QLocale(QLocale::C));
	netStepYS->setDecimals(4);
	netStepYS->setMinimum(0.0001);
	netStepYS->setMaximum(1000);
	netStepYS->hide();

	isAutonet = new QCheckBox(tr("авто"), this);
	isAutonet->setChecked(true);
	layout->addWidget(isAutonet);

	zoomLab = new QLabel(tr("Масштаб:"), this);
	layout->addWidget(zoomLab);

	zoomText = new QLabel(this);
	layout->addWidget(zoomText);

	zoomUp = new QToolButton(this);
	zoomDown = new QToolButton(this);
	zoomNormal = new QToolButton(this);
	zoomUp->setText("+");
	zoomNormal->setText("1:1");
	zoomDown->setText("-");
	zoomUp->setFixedWidth(28);
	zoomDown->setFixedWidth(28);
	zoomNormal->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

	QHBoxLayout *zoomLayout = new QHBoxLayout;
	zoomLayout->setContentsMargins(0, 0, 0, 0);
	zoomLayout->setSpacing(3);
	zoomLayout->addWidget(zoomUp);
	zoomLayout->addWidget(zoomNormal);
	zoomLayout->addWidget(zoomDown);
	layout->addLayout(zoomLayout);

	zoomFullDraw = new QToolButton(this);
	zoomFullDraw->setText(tr("Весь чертеж"));
	zoomFullDraw->setToolButtonStyle(Qt::ToolButtonTextOnly);
	zoomFullDraw->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	layout->addWidget(zoomFullDraw);

	connect(netStepXS, SIGNAL(valueChanged(double)), this, SLOT(XvalueChange(double)));
	connect(netStepYS, SIGNAL(valueChanged(double)), this, SLOT(YvalueChange(double)));
	connect(isAutonet, SIGNAL(stateChanged(int)), this, SLOT(autoNet(int)));

	if (isAutonet->isChecked()) {
		netStepXS->setEnabled(false);
	}
}

void DrawNavigator::updateSelf(double netStepX, double netStepY)
{
	if (50 / Zoom >= 1) {
		zoomText->setText("1:" + QString::number(50 / Zoom, 'f', 2));
	} else {
		zoomText->setText(QString::number(Zoom / 50, 'f', 2) + ":1");
	}
	if (isAutonet->isChecked()) {
		netStepXS->setMaximum(300 * (1 / Zoom));
		netStepXS->setMinimum(5 * (1 / Zoom));
		netStepYS->setMaximum(300 * (1 / Zoom));
		netStepYS->setMinimum(5 * (1 / Zoom));

		netStepXS->setValue(netStepX);
		netStepYS->setValue(netStepY);

		netStepXS->setSingleStep(Zoom / 500);
	} else {
		netStepXS->setMaximum(99999);
		netStepXS->setMinimum(0.00001);
	}
	update();
}

void DrawNavigator::XvalueChange(double value)
{
	netStepYS->setSingleStep(value / 10);
	netStepXS->setSingleStep(Zoom / 500);
	netStepYS->setValue(value);
	emit netStepChange(value);
}

void DrawNavigator::YvalueChange(double value)
{
	Q_UNUSED(value);
	// The vertical step follows the horizontal one. Kept as a slot for the
	// signal connection above.
}

void DrawNavigator::autoNet(int state)
{
	Q_UNUSED(state);
	netStepXS->setEnabled(!isAutonet->isChecked());
	emit autoNetChange(isAutonet->isChecked());
}
