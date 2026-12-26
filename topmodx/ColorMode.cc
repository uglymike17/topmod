#include "ColorMode.hh"

#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QScopedValueRollback>
#include <QSettings>
#include <QStyle>
#include <QStyleHints>
#include <QWidget>
#include <QAction>
#include <QPointer>

bool ColorMode::sDark = false;

static const char *const names[] = { "default", "light", "dark" };
static const char *const settingName = "Appearance/Mode";
static QSettings settings() { return QSettings(QSettings::defaultFormat(), QSettings::UserScope, "TopMod27"); }

static bool isDarkPalette(const QPalette& p) {
	return p.color(QPalette::WindowText).lightness() > p.color(QPalette::Window).lightness();
}

// What the style sheet doesn't color. The same colors as in dark.qss.
static QPalette darkPalette() {
	const QColor window(56,54,55), base(38,37,38), button(82,94,104), text(240,240,240), disabled(140,147,154);
	QPalette p(text, button, button.lighter(130), QColor(25,25,25), QColor(110,115,120), text, Qt::white, base, window);
	p.setColor(QPalette::AlternateBase, QColor(46,45,46));
	p.setColor(QPalette::ToolTipBase, base);
	p.setColor(QPalette::ToolTipText, text);
	p.setColor(QPalette::PlaceholderText, QColor(165,170,175));
	p.setColor(QPalette::Highlight, QColor(241,146,3));
	p.setColor(QPalette::HighlightedText, QColor(20,20,20));
	p.setColor(QPalette::Link, QColor(120,185,255));
	p.setColor(QPalette::LinkVisited, QColor(205,165,255));
	for ( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
		p.setColor(QPalette::Disabled, role, disabled);
	p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(90,90,90));
	p.setColor(QPalette::Disabled, QPalette::HighlightedText, disabled);
	return p;
}

// Only where the system is dark and can't be asked for light windows
static QPalette lightPalette() {
	const QColor window(240,240,240), text(0,0,0), disabled(120,120,120);
	QPalette p(text, window, Qt::white, QColor(160,160,160), QColor(200,200,200), text, Qt::white, Qt::white, window);
	p.setColor(QPalette::AlternateBase, QColor(245,245,245));
	p.setColor(QPalette::ToolTipBase, QColor(255,255,220));
	p.setColor(QPalette::ToolTipText, text);
	p.setColor(QPalette::PlaceholderText, QColor(110,110,110));
	p.setColor(QPalette::Highlight, QColor(0,95,184));
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::Link, QColor(0,80,170));
	p.setColor(QPalette::LinkVisited, QColor(100,40,140));
	for ( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
		p.setColor(QPalette::Disabled, role, disabled);
	return p;
}

ColorMode *ColorMode::instance() {
	static QPointer<ColorMode> mode;
	if ( !mode ) mode = new ColorMode;
	return mode;
}

ColorMode::ColorMode() : QObject(qApp), mSystemStyle(QApplication::style()->name()), mStyle(mSystemStyle) {
	const QString saved = settings().value(settingName).toString();
	for ( Choice choice : { Light, Dark } )
		if ( saved == names[choice] ) mChoice = choice;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
	connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &ColorMode::apply);
#endif
	qApp->installEventFilter(this);
	apply();
}

void ColorMode::setChoice(Choice choice) {
	if ( choice == mChoice ) return;
	mChoice = choice;
	apply();
}

void ColorMode::save() const { settings().setValue(settingName, names[mChoice]); }

// The new colors of the system can come after the news that it has changed.
// Before Qt 6.5 they are the only sign.
bool ColorMode::eventFilter(QObject *object, QEvent *event) {
	if ( object == qApp && event->type() == QEvent::ApplicationPaletteChange && !mApplying )
		QMetaObject::invokeMethod(this, &ColorMode::apply, Qt::QueuedConnection);
	return QObject::eventFilter(object, event);
}

// Without own colors set on Qt older than 6.5
bool ColorMode::wantsDark() const {
	if ( mChoice != Default ) return mChoice == Dark;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
	return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark; // or light, or unknown
#else
	return isDarkPalette(QGuiApplication::palette());
#endif
}

void ColorMode::apply() {
	if ( mApplying ) return;
	const QScopedValueRollback<bool> guard(mApplying, true);

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
	// Title bars, file dialogs and message boxes follow this too
	if ( mRequested != mChoice ) {
		mRequested = mChoice;
		QGuiApplication::styleHints()->setColorScheme(mChoice == Dark ? Qt::ColorScheme::Dark
			: mChoice == Light ? Qt::ColorScheme::Light : Qt::ColorScheme::Unknown);
	}
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
	// Nothing to do when the system changes to what is shown already
	if ( mApplied && wantsDark() == sDark && isDarkPalette(QGuiApplication::palette()) == sDark ) return;
#endif

	// The colors of the system, to see whether it goes along
	if ( mOwnPalette ) QApplication::setPalette(QPalette());
	mOwnPalette = false;
	const bool dark = wantsDark();
	const bool systemAgrees = isDarkPalette(QGuiApplication::palette()) == dark;

	// The styles of Windows 10 and older are always light
	const bool canBeDark = !mSystemStyle.startsWith("windowsvista", Qt::CaseInsensitive)
		&& mSystemStyle.compare("windows", Qt::CaseInsensitive) != 0;
	const QString style = systemAgrees && (!dark || canBeDark) ? mSystemStyle : QString("fusion");
	if ( mApplied && sDark ) qApp->setStyleSheet(QString());
	if ( style.compare(mStyle, Qt::CaseInsensitive) != 0 ) {
		QApplication::setStyle(style);
		mStyle = style;
	}
	sDark = dark;

	// Before Qt 6.5, own colors would hide a change of the system. A dark
	// system then has to do with its own.
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
	mOwnPalette = dark || !systemAgrees;
#else
	mOwnPalette = !systemAgrees;
#endif
	if ( mOwnPalette ) QApplication::setPalette(dark ? darkPalette() : lightPalette());
	if ( dark ) {
		QFile file(":/qss/dark.qss");
		if ( file.open(QFile::ReadOnly) ) qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
	}
	mApplied = true;

#ifdef Q_OS_MACOS
	// The menu bar of macOS keeps a copy of each icon
	for ( QWidget *window : QApplication::topLevelWidgets() )
		for ( QAction *action : window->findChildren<QAction*>() )
			if ( !action->icon().isNull() ) action->setIcon(action->icon());
#endif
}

namespace {

// Chooses the icon each time it is drawn
class ModeIconEngine : public QIconEngine {
	QIcon mLight, mDark;
	const QIcon& icon() const { return ColorMode::isDark() ? mDark : mLight; }

public:
	ModeIconEngine(const QIcon& light, const QIcon& dark) : mLight(light), mDark(dark) {}

	void paint(QPainter *painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override {
		icon().paint(painter, rect, Qt::AlignCenter, mode, state);
	}
	QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override {
		return icon().pixmap(size, 1.0, mode, state);
	}
	QSize actualSize(const QSize& size, QIcon::Mode mode, QIcon::State state) override {
		return icon().actualSize(size, mode, state);
	}
	QList<QSize> availableSizes(QIcon::Mode mode, QIcon::State state) override {
		return icon().availableSizes(mode, state);
	}
	bool isNull() override { return false; }
	QIconEngine *clone() const override { return new ModeIconEngine(*this); }
};

}

QIcon modeIcon(const QString& name) {
	const QIcon light(":/images/" + name);
	const QString dark = ":/images/dark/" + name;
	return QFile::exists(dark) ? QIcon(new ModeIconEngine(light, QIcon(dark))) : light;
}
