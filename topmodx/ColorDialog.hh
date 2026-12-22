#ifndef _COLOR_DIALOG_HH_
#define _COLOR_DIALOG_HH_

#include <QColorDialog>

// Lets the user choose a color, transparency included. Cancel keeps the old one.
inline QColor chooseColor(const QColor& current, QWidget *parent) {
	QColor chosen = QColorDialog::getColor(current, parent, QString(), QColorDialog::ShowAlphaChannel);
	return chosen.isValid() ? chosen : current;
}

#endif // _COLOR_DIALOG_HH_
