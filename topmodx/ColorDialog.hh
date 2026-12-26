#ifndef _COLOR_DIALOG_HH_
#define _COLOR_DIALOG_HH_

#include <QColorDialog>
#include <QPainter>
#include <QPushButton>

// Lets the user choose a color, transparency included. Cancel keeps the old one.
inline QColor chooseColor(const QColor& current, QWidget *parent) {
	QColor chosen = QColorDialog::getColor(current, parent, QString(), QColorDialog::ShowAlphaChannel);
	return chosen.isValid() ? chosen : current;
}

// A button that shows a color, in every style and with every style sheet
class ColorButton : public QPushButton {
	QColor mColor;

public:
	explicit ColorButton(const QColor& color, QWidget *parent = nullptr) : QPushButton(parent) {
		setMinimumWidth(80);
		setMaximumSize(QSize(100,25));
		setColor(color);
	}
	const QColor& color() const { return mColor; }
	void setColor(const QColor& color) {
		mColor = color.isValid() ? color : QColor(Qt::black);
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter p(this);
		p.setPen(hasFocus() || underMouse() ? palette().color(QPalette::Highlight) : palette().color(QPalette::WindowText));
		p.setBrush(QColor(mColor.rgb()));
		p.drawRect(rect().adjusted(1, 1, -2, -2));
	}
};

#endif // _COLOR_DIALOG_HH_
