/*
 * The page of the Tool Options window for a generator: see
 * GeneratorOptions.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file GeneratorOptions.cc
 */

#include "GeneratorOptions.hh"

#include <QtWidgets>

// How many digits after the point these numbers need, and at least 2
static int decimalsOf(std::initializer_list<double> numbers) {
	int most = 2;
	for ( double x : numbers )
		while ( most < 10 && QString::number(x, 'f', most).toDouble() != x ) most++;
	return most;
}

GeneratorOptions::GeneratorOptions(const QString& title, const Shapes::Description& description, QWidget *parent)
		: QWidget(parent), mDescription(description) {
	setWindowTitle(title);
	QGridLayout *layout = new QGridLayout(this);
	layout->setVerticalSpacing(2);
	int row = 0;
	if ( !description.help.empty() ) {
		QLabel *help = new QLabel(QString::fromStdString(description.help), this);
		help->setTextFormat(Qt::PlainText);
		help->setWordWrap(true);
		help->setMinimumWidth(240);
		layout->addWidget(help, row++, 0, 1, 2);
	}
	for ( const Shapes::Value& value : description.values ) {
		const QString text = QString::fromStdString(value.label);
		QWidget *field = nullptr;
		switch ( value.type ) {
			case Shapes::Value::Number: {
				QDoubleSpinBox *box = new QDoubleSpinBox(this);
				box->setDecimals(decimalsOf({ value.least, value.most, value.standard.number }));
				box->setRange(value.least, value.most);
				box->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);
				field = box;
				break;
			}
			case Shapes::Value::WholeNumber: {
				QSpinBox *box = new QSpinBox(this);
				box->setRange(int(value.least), int(value.most));
				field = box;
				break;
			}
			case Shapes::Value::Choice: {
				QComboBox *box = new QComboBox(this);
				for ( const std::string& choice : value.choices ) box->addItem(QString::fromStdString(choice));
				field = box;
				break;
			}
			case Shapes::Value::YesNo:
				field = new QCheckBox(QString(text).replace("&", "&&"), this);
				break;
		}
		field->setObjectName(QString::fromStdString(value.name));
		// The explanation, and what the number can be
		QString help = QString::fromStdString(value.help).toHtmlEscaped();
		if ( value.type == Shapes::Value::Number || value.type == Shapes::Value::WholeNumber )
			help += QString(help.isEmpty() ? "" : "<br>") + QLocale().toString(value.least, 'g', 10) + " – " + QLocale().toString(value.most, 'g', 10);
		field->setToolTip("<qt>" + help + "</qt>");
		if ( value.type == Shapes::Value::YesNo )
			layout->addWidget(field, row, 0, 1, 2);
		else {
			QLabel *label = new QLabel(QString(text).replace("&", "&&") + ":", this);
			label->setBuddy(field);
			label->setToolTip(field->toolTip());
			layout->addWidget(label, row, 0);
			layout->addWidget(field, row, 1);
		}
		mFields << field;
		row++;
	}
	mCreate = new QPushButton(this);
	mDefaults = new QPushButton(this);
	connect(mCreate, &QPushButton::clicked, this, &GeneratorOptions::create);
	connect(mDefaults, &QPushButton::clicked, this, &GeneratorOptions::setDefaults);
	QHBoxLayout *buttons = new QHBoxLayout;
	buttons->addWidget(mCreate);
	buttons->addWidget(mDefaults);
	layout->addLayout(buttons, row++, 0, 1, 2);
	layout->setRowStretch(row, 1);
	layout->setColumnStretch(1, 1);
	retranslateUi();
	setDefaults();
}

Shapes::Settings GeneratorOptions::settings() const {
	Shapes::Settings settings;
	for ( int i = 0; i < mFields.size(); i++ ) {
		const Shapes::Value& value = mDescription.values[size_t(i)];
		Shapes::Setting& setting = settings[value.name];
		switch ( value.type ) {
			case Shapes::Value::Number: setting = static_cast<QDoubleSpinBox*>(mFields[i])->value(); break;
			case Shapes::Value::WholeNumber: setting = static_cast<QSpinBox*>(mFields[i])->value(); break;
			case Shapes::Value::Choice: setting = value.choices[size_t(static_cast<QComboBox*>(mFields[i])->currentIndex())]; break;
			case Shapes::Value::YesNo: setting = static_cast<QCheckBox*>(mFields[i])->isChecked() ? 1 : 0; break;
		}
	}
	return settings;
}

void GeneratorOptions::setSettings(const Shapes::Settings& settings) {
	for ( int i = 0; i < mFields.size(); i++ ) {
		const Shapes::Value& value = mDescription.values[size_t(i)];
		const auto found = settings.find(value.name);
		if ( found == settings.end() || !value.check(found->second).empty() ) continue;
		const Shapes::Setting& setting = found->second;
		switch ( value.type ) {
			case Shapes::Value::Number: static_cast<QDoubleSpinBox*>(mFields[i])->setValue(setting.number); break;
			case Shapes::Value::WholeNumber: static_cast<QSpinBox*>(mFields[i])->setValue(int(setting.number)); break;
			case Shapes::Value::Choice: static_cast<QComboBox*>(mFields[i])->setCurrentIndex(
				int(std::find(value.choices.begin(), value.choices.end(), setting.text) - value.choices.begin())); break;
			case Shapes::Value::YesNo: static_cast<QCheckBox*>(mFields[i])->setChecked(setting.number != 0); break;
		}
	}
}

void GeneratorOptions::setDefaults() {
	setSettings(mDescription.standard());
}

void GeneratorOptions::changeEvent(QEvent *event) {
	if ( event->type() == QEvent::LanguageChange ) retranslateUi();
	QWidget::changeEvent(event);
}

void GeneratorOptions::retranslateUi() {
	mCreate->setText(tr("Create"));
	mCreate->setToolTip(tr("Replace the model with one that has these values"));
	mDefaults->setText(tr("Defaults"));
	mDefaults->setToolTip(tr("Set all values back; the model stays as it is"));
}
