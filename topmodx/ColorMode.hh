// Light or dark: the windows, menus and tool bars of TopMod27. The colors of
// the 3D view and of the script editor are not part of it.
#ifndef _COLOR_MODE_HH_
#define _COLOR_MODE_HH_

#include <QIcon>
#include <QObject>
#include <QString>

class ColorMode : public QObject {
	Q_OBJECT

public:
	enum Choice { Default, Light, Dark }; // Default follows the system

	// Made by the first call, which must come after the application object and
	// before its first window. It starts with the choice that was saved.
	static ColorMode *instance();

	Choice choice() const { return mChoice; }
	void setChoice(Choice choice); // works at once, and isn't saved
	void save() const;

	static bool isDark() { return sDark; }

protected:
	bool eventFilter(QObject *object, QEvent *event) override;

private:
	ColorMode();
	void apply();
	bool wantsDark() const;

	Choice mChoice = Default;
	Choice mRequested = Default;  // from Qt, which tells the system
	QString mSystemStyle, mStyle; // names of Qt styles
	bool mOwnPalette = false, mApplied = false, mApplying = false;
	static bool sDark;
};

// An icon from images/. If images/dark/ has a lighter one, that is
// shown while the window is dark.
QIcon modeIcon(const QString& name);

#endif // _COLOR_MODE_HH_
