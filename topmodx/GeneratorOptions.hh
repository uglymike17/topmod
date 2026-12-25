/*
 * The page of the Tool Options window for a generator: its values, made from
 * its description, and the buttons Create and Defaults. It doesn't know where
 * the description comes from or how the model is made.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file GeneratorOptions.hh
 */

#ifndef _GENERATOR_OPTIONS_HH_
#define _GENERATOR_OPTIONS_HH_

#include <Description.hh>

#include <QWidget>

class QPushButton;

class GeneratorOptions : public QWidget {
	Q_OBJECT

public:
	// The page keeps its values as long as it lives
	GeneratorOptions(const QString& title, const Shapes::Description& description, QWidget *parent = nullptr);

	const Shapes::Description& description() const { return mDescription; }
	Shapes::Settings settings() const;
	// Those that aren't there or can't be keep the value they have
	void setSettings(const Shapes::Settings& settings);

public slots:
	void setDefaults();

signals:
	void create();

protected:
	void changeEvent(QEvent *event) override;

private:
	void retranslateUi();

	Shapes::Description mDescription;
	QList<QWidget*> mFields; // one for each value, with the name of the value
	QPushButton *mCreate, *mDefaults;
};

#endif // _GENERATOR_OPTIONS_HH_
