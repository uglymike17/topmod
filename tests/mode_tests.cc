// Light and dark: the three choices of the Preferences, on every page of the
// Preferences and of the Tool Options, in the menus and the script editor.
//
// It measures what was drawn: the contrast of a text is that between the most
// common color where it is and the color that differs most from it.
//
// The pictures are kept in the folder that TOPMOD_PICTURES names, if it is set.
// With TOPMOD_CHANGE_SYSTEM=1 the test also switches this computer between light
// and dark, and back: meant for GitHub's machines.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <cmath>
#include <functional>

#include "ColorDialog.hh"
#include "ColorMode.hh"
#include "GeneratorOptions.hh"
#include "MainWindow.hh"
#include "drawing_choice.hh"
#include "TopMod.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

double luminance(QRgb c) {
  const auto part = [](int v) { const double s = v/255.0; return s <= 0.03928 ? s/12.92 : std::pow((s + 0.055)/1.055, 2.4); };
  return 0.2126*part(qRed(c)) + 0.7152*part(qGreen(c)) + 0.0722*part(qBlue(c));
}
double contrast(QRgb a, QRgb b) {
  const double x = luminance(a), y = luminance(b);
  return (qMax(x, y) + 0.05)/(qMin(x, y) + 0.05);
}

QRgb background(const QImage& image) {
  QHash<QRgb, int> count;
  QRgb most = 0;
  int n = 0;
  for ( int y = 0; y < image.height(); y++ )
    for ( int x = 0; x < image.width(); x++ ) {
      const QRgb c = image.pixel(x, y) | 0xff000000u;
      const int k = ++count[c];
      if ( k > n ) { n = k; most = c; }
    }
  return most;
}
double textContrast(const QImage& image) {
  const QRgb back = background(image);
  double most = 1;
  for ( int y = 0; y < image.height(); y++ )
    for ( int x = 0; x < image.width(); x++ ) most = qMax(most, contrast(image.pixel(x, y), back));
  return most;
}

QImage picture(QWidget *w) { return w->grab().toImage().convertToFormat(QImage::Format_RGB32); }
QImage part(const QImage& image, const QRect& r) {
  const double scale = image.devicePixelRatio();
  return image.copy(QRect(QPoint(qRound(r.x()*scale), qRound(r.y()*scale)), QSize(qRound(r.width()*scale), qRound(r.height()*scale))) & image.rect());
}

bool isLight(QRgb c) { return luminance(c) > 0.6; }
bool isDarkColor(QRgb c) { return luminance(c) < 0.1; }

// What the program does until its first window is drawn, noted by the program
// that restartKeepsTheChoice() starts
QStringList firstShown;
struct FirstShown : QObject {
  bool eventFilter(QObject *object, QEvent *event) override {
    QWidget *w = event->type() == QEvent::Show ? qobject_cast<QWidget*>(object) : nullptr;
    if ( w && w->isWindow() )
      firstShown << QString("%1 %2 %3").arg(w->metaObject()->className(), ColorMode::isDark() ? "dark" : "light",
        isDarkColor(w->palette().color(QPalette::Window).rgb()) ? "dark" : "light");
    return false;
  }
};
void watchFirstShown() {
  if ( qEnvironmentVariableIsSet("TOPMOD_START") ) qApp->installEventFilter(new FirstShown);
}

} // namespace

Q_COREAPP_STARTUP_FUNCTION(watchFirstShown)

class ModeTests : public QObject {
  Q_OBJECT

  MainWindow *window = nullptr;
  TopModPreferences *preferences = nullptr;
  QString pictures;

  static ColorMode *mode() { return ColorMode::instance(); }
  static QString nameOf(int choice) { return choice == ColorMode::Dark ? "dark" : choice == ColorMode::Light ? "light" : "default"; }
  static void settle() { QCoreApplication::processEvents(); QCoreApplication::processEvents(); }
  void choose(ColorMode::Choice choice) { mode()->setChoice(choice); settle(); }

  void keep(const QImage& image, const QString& name) {
    if ( !pictures.isEmpty() ) QVERIFY2(image.save(pictures + "/" + name + ".png"), qPrintable(name));
  }

  QTabWidget *tabs() { return preferences->findChild<QTabWidget*>(); }
  QStackedWidget *options() { return qobject_cast<QStackedWidget*>(window->mToolOptionsDockWidget->widget()); }
  QRadioButton *radio(const QString& start) {
    for ( QRadioButton *b : preferences->findChildren<QRadioButton*>() )
      if ( b->text().startsWith(start) ) return b;
    return nullptr;
  }
  static QString saved() {
    return QSettings(QSettings::defaultFormat(), QSettings::UserScope, "TopMod27").value("Appearance/Mode").toString();
  }

  // The system changes, as Qt reports it. Not possible from Qt 6.5 to 6.7.
  static bool systemBecomes(bool dark) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QGuiApplication::styleHints()->setColorScheme(dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    settle();
    return QGuiApplication::styleHints()->colorScheme() == (dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#elif QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    QPalette p = QApplication::palette();
    p.setColor(QPalette::Window, dark ? QColor(40,40,40) : QColor(240,240,240));
    p.setColor(QPalette::Base, dark ? QColor(30,30,30) : QColor(255,255,255));
    p.setColor(QPalette::Button, dark ? QColor(60,60,60) : QColor(240,240,240));
    for ( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
      p.setColor(role, dark ? Qt::white : Qt::black);
    QApplication::setPalette(p);
    settle();
    return true;
#else
    return false;
#endif
  }
  void systemAsBefore() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    choose(ColorMode::Dark); // so that the next choice is asked for again
    choose(ColorMode::Default);
#elif QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    QApplication::setPalette(QPalette());
    settle();
    choose(ColorMode::Default);
#endif
  }

  // What is wrong with the texts and marks on a page that is shown
  QStringList problems(QWidget *page, bool dark) {
    QStringList wrong;
    // The focus selects the text of a field, which then has other colors
    for ( QLineEdit *e : page->findChildren<QLineEdit*>() ) e->deselect();
    QImage all = picture(page);
    const QRgb back = background(all);
    if ( dark ? !isDarkColor(back) : !isLight(back) ) wrong << "the background is " + QColor(back).name();
    // In Light the system colors what is active: macOS writes white on its blue
    const auto check = [&](QWidget *w, QRect r, const QString& what, bool active = false) {
      const bool ofSystem = active && !dark;
      r.translate(w->mapTo(page, QPoint()));
      r &= page->rect();
      if ( r.isEmpty() ) return;
      const QImage image = part(all, r);
      if ( !ofSystem && dark == isLight(background(image)) ) wrong << what + " has the background " + QColor(background(image)).name();
      const double c = textContrast(image);
      if ( c < (ofSystem ? 3.0 : 4.5) ) wrong << what + QString(" has a contrast of %1").arg(c);
    };
    for ( QWidget *w : page->findChildren<QWidget*>() ) {
      if ( !w->isVisible() || !w->isEnabled() || w->width() < 4 || w->height() < 4 ) continue;
      const QRect r = w->rect();
      // A page that is higher than the window scrolls
      for ( QWidget *p = w->parentWidget(); p && p != page; p = p->parentWidget() )
        if ( QScrollArea *area = qobject_cast<QScrollArea*>(p) ) {
          if ( w == area->viewport() || w == area->widget() || !area->widget()->isAncestorOf(w) ) break;
          if ( area->viewport()->rect().contains(QRect(w->mapTo(area->viewport(), QPoint()), w->size())) ) break;
          area->ensureWidgetVisible(w, 0, 0);
          settle();
          all = picture(page);
          break;
        }
      if ( QLabel *label = qobject_cast<QLabel*>(w) ) {
        if ( !label->text().trimmed().isEmpty() ) check(w, r, "the label " + label->text());
      } else if ( qobject_cast<QCheckBox*>(w) || qobject_cast<QRadioButton*>(w) ) {
        QAbstractButton *b = static_cast<QAbstractButton*>(w);
        QStyleOptionButton option;
        option.initFrom(b);
        option.text = b->text();
        const bool box = qobject_cast<QCheckBox*>(w);
        check(w, b->style()->subElementRect(box ? QStyle::SE_CheckBoxContents : QStyle::SE_RadioButtonContents, &option, b), "the text " + b->text());
      } else if ( QPushButton *b = qobject_cast<QPushButton*>(w) ) {
        if ( !b->text().isEmpty() ) check(w, r.adjusted(4, 3, -4, -3), "the button " + b->text(), b->isDefault());
      } else if ( QAbstractSpinBox *b = qobject_cast<QAbstractSpinBox*>(w) ) {
        check(w, r.adjusted(4, 3, -24, -3), "a number field " + b->text());
      } else if ( qobject_cast<QComboBox*>(w) ) {
        check(w, r.adjusted(4, 3, -24, -3), "a list to choose from");
      } else if ( QLineEdit *e = qobject_cast<QLineEdit*>(w) ) {
        if ( !e->text().isEmpty() && !qobject_cast<QAbstractSpinBox*>(e->parentWidget()) ) check(w, r.adjusted(3, 3, -3, -3), "the text field " + e->text());
      } else if ( QGroupBox *b = qobject_cast<QGroupBox*>(w) ) {
        QStyleOptionGroupBox option;
        option.initFrom(b);
        option.text = b->title();
        option.subControls = QStyle::SC_All;
        option.lineWidth = 1;
        check(w, b->style()->subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxLabel, b), "the title " + b->title());
        // Its box must not be higher than the title, which would cut it off
        const QRect box = b->style()->subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxCheckBox, b);
        if ( dark && b->isCheckable() && (box.isEmpty() || !r.contains(box)) ) wrong << QString("the box of the title is cut off: at %1, %2 high").arg(box.y()).arg(box.height());
      } else if ( QTreeView *t = qobject_cast<QTreeView*>(w) ) {
        // The groups are in another order at each start, so any of them can be at the end
        // of what is shown, and cut off there
        for ( int row = 0; row < qMin(5, t->model()->rowCount()); row++ ) {
          t->scrollTo(t->model()->index(row, 0));
          settle();
          all = picture(page);
          check(t->viewport(), t->visualRect(t->model()->index(row, 0)) & t->viewport()->rect(), QString("row %1").arg(row));
        }
        t->scrollToTop();
        settle();
        all = picture(page);
        check(t->header()->viewport(), QRect(0, 0, t->header()->sectionSize(0) - 4, t->header()->height()), "the heading");
      }
    }
    return wrong;
  }

private slots:
  void initTestCase() {
    QTest::failOnWarning(QRegularExpression("QObject::connect|stylesheet|style sheet|Could not|Cannot open"));
    pictures = qEnvironmentVariable("TOPMOD_PICTURES");
    if ( !pictures.isEmpty() ) QVERIFY(QDir().mkpath(pictures));
    window = new MainWindow;
    window->resize(1200, 800);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->loadCube();
    window->showAllToolBars();
    preferences = window->findChild<TopModPreferences*>();
    QVERIFY(preferences && tabs() && options());
    qInfo("Qt %s, style %s, %s", qVersion(), qPrintable(QApplication::style()->name()), ColorMode::isDark() ? "dark" : "light");
  }
  void cleanupTestCase() { window->setModified(false); delete window; }
  void init() { choose(ColorMode::Default); }

  void onlyTheModeIsThere() {
    QStringList names;
    for ( int i = 0; i < tabs()->count(); i++ ) names << tabs()->tabText(i);
    QVERIFY(names.contains("Mode") && !names.contains("Stylesheets"));
    QWidget *page = tabs()->widget(names.indexOf("Mode"));
    QStringList choices;
    for ( QRadioButton *b : page->findChildren<QRadioButton*>() ) choices << b->text();
    QCOMPARE(choices, QStringList({ "Default (follows the system)", "Light", "Dark" }));
    QVERIFY(page->findChildren<QTextEdit*>().isEmpty() && page->findChildren<QPushButton*>().isEmpty() && page->findChildren<QComboBox*>().isEmpty());
  }

  void lightAndDark() {
    for ( ColorMode::Choice choice : { ColorMode::Light, ColorMode::Dark, ColorMode::Light } ) {
      choose(choice);
      const bool dark = choice == ColorMode::Dark;
      QCOMPARE(ColorMode::isDark(), dark);
      QCOMPARE(!qApp->styleSheet().isEmpty(), dark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
      // Where the system lets Qt do it
      if ( QGuiApplication::platformName() == "windows" || QGuiApplication::platformName() == "cocoa" )
        QCOMPARE(QGuiApplication::styleHints()->colorScheme(), dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#endif
      const QString style = QApplication::style()->name();
      QVERIFY2(!dark || !style.startsWith("windowsvista", Qt::CaseInsensitive), qPrintable(style));
    }
  }

  // A click shows the mode at once. Cancel, Esc and closing the window bring the
  // old one back; OK saves the new one.
  void preferencesWindow_data() {
    QTest::addColumn<QString>("end");
    QTest::addColumn<bool>("kept");
    QTest::newRow("Cancel") << "Cancel" << false;
    QTest::newRow("Esc") << "Esc" << false;
    QTest::newRow("closed") << "closed" << false;
    QTest::newRow("OK") << "OK" << true;
  }
  void preferencesWindow() {
    QFETCH(QString, end);
    QFETCH(bool, kept);
    choose(ColorMode::Light);
    mode()->save();
    bool dark = false, light = false, again = false;
    QTimer::singleShot(200, preferences, [&]() {
      radio("Dark")->click();
      dark = ColorMode::isDark();
      radio("Light")->click();
      light = !ColorMode::isDark();
      radio("Dark")->click();
      again = ColorMode::isDark() && saved() == "light";
      if ( end == "Esc" ) QTest::keyClick(preferences, Qt::Key_Escape);
      else if ( end == "closed" ) preferences->close();
      else for ( QPushButton *b : preferences->findChildren<QPushButton*>() )
        if ( b->text() == end ) { b->click(); break; }
      if ( preferences->isVisible() ) preferences->reject();
    });
    preferences->display();
    settle();
    QVERIFY(dark && light && again);
    QCOMPARE(mode()->choice(), kept ? ColorMode::Dark : ColorMode::Light);
    QCOMPARE(ColorMode::isDark(), kept);
    QCOMPARE(saved(), QString(kept ? "dark" : "light"));
    // The next time, the button of the mode that is used is on
    QTimer::singleShot(100, preferences, [&]() { again = radio(kept ? "Dark" : "Light")->isChecked(); preferences->reject(); });
    preferences->display();
    QVERIFY(again);
  }

  // Another start of the program: dark from the first window on
  void restartKeepsTheChoice_data() {
    QTest::addColumn<int>("choice");
    QTest::newRow("Light") << int(ColorMode::Light);
    QTest::newRow("Dark") << int(ColorMode::Dark);
    QTest::newRow("Default") << int(ColorMode::Default);
  }
  void restartKeepsTheChoice() {
    QFETCH(int, choice);
    choose(ColorMode::Choice(choice));
    mode()->save();
    const QString expected = ColorMode::isDark() ? "dark" : "light";
    QTemporaryDir folder;
    QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "TopMod27");
    settings.sync();
    QVERIFY(QFile::copy(settings.fileName(), folder.filePath("TopMod27.ini")));
    QProcess start;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("TOPMOD_START", folder.path());
    start.setProcessEnvironment(environment);
    start.start(QCoreApplication::applicationFilePath(), QStringList());
    QVERIFY2(start.waitForFinished(60000), qPrintable(start.errorString()));
    const QString all = QString::fromUtf8(start.readAllStandardOutput());
    QCOMPARE(start.exitCode(), 0);
    const QStringList lines = all.split('\n', Qt::SkipEmptyParts).filter("mode:");
    QVERIFY2(lines.size() >= 2, qPrintable(all + start.readAllStandardError()));
    QCOMPARE(lines.first().trimmed(), "mode: " + nameOf(choice));
    for ( const QString& line : lines.mid(1) )
      QVERIFY2(line.trimmed().endsWith(expected + ' ' + expected), qPrintable(all));
  }

  void followsTheSystem() {
    if ( !systemBecomes(true) ) { systemAsBefore(); QSKIP("Qt can't change the color scheme here"); }
    QCOMPARE(mode()->choice(), ColorMode::Default);
    QVERIFY(ColorMode::isDark());
    QVERIFY(!qApp->styleSheet().isEmpty());
    QVERIFY(isDarkColor(background(picture(window->mToolOptionsDockWidget->widget()))));
    QVERIFY(systemBecomes(false));
    QVERIFY(!ColorMode::isDark());
    QVERIFY(qApp->styleSheet().isEmpty());
    systemAsBefore();
  }

  // Light is fully light on a dark system, and the other way around
  void winsOverTheSystem() {
    for ( bool dark : { false, true } ) {
      choose(dark ? ColorMode::Dark : ColorMode::Light);
      const bool changed = systemBecomes(!dark);
      if ( !changed ) continue;
      QCOMPARE(ColorMode::isDark(), dark);
      window->mToolOptionsDockWidget->show();
      for ( int i = 0; i < options()->count(); i++ ) {
        options()->setCurrentIndex(i);
        settle();
        const QStringList wrong = problems(options(), dark);
        QVERIFY2(wrong.isEmpty(), qPrintable(options()->widget(i)->windowTitle() + ": " + wrong.join("; ")));
      }
      systemAsBefore();
    }
  }

  // The real setting of this computer
  void followsTheRealSystem() {
    if ( qEnvironmentVariable("TOPMOD_CHANGE_SYSTEM") != "1" ) QSKIP("only with TOPMOD_CHANGE_SYSTEM=1");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0) && (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
#ifdef Q_OS_WIN
    const auto change = [](bool dark) {
      const DWORD light = dark ? 0 : 1;
      if ( RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
             L"AppsUseLightTheme", REG_DWORD, &light, sizeof light) != ERROR_SUCCESS ) return false;
      DWORD_PTR result;
      SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, reinterpret_cast<LPARAM>(L"ImmersiveColorSet"), SMTO_ABORTIFHUNG, 1000, &result);
      return true;
    };
#else
    const auto change = [](bool dark) {
      QProcess script;
      script.start("osascript", { "-e", QString("tell application \"System Events\" to tell appearance preferences to set dark mode to %1").arg(dark ? "true" : "false") });
      if ( script.waitForFinished(20000) && script.exitCode() == 0 ) return true;
      script.kill();
      script.waitForFinished();
      return false;
    };
#endif
    const bool before = ColorMode::isDark();
    if ( !change(!before) ) QSKIP("this computer doesn't let a program change its setting");
    const bool followed = QTest::qWaitFor([&]() { return ColorMode::isDark() == !before; }, 10000);
    // A choice wins over it
    choose(before ? ColorMode::Dark : ColorMode::Light);
    const bool won = ColorMode::isDark() == before && isDarkPage() == before;
    choose(ColorMode::Default);
    const bool again = ColorMode::isDark() == !before && isDarkPage() == !before;
    change(before);
    const bool back = QTest::qWaitFor([&]() { return ColorMode::isDark() == before; }, 10000);
    QVERIFY(followed);
    QVERIFY(won);
    QVERIFY(again);
    QVERIFY(back);
    qInfo("the setting of this computer was changed and followed");
#else
    QSKIP("not on this system");
#endif
  }

  // Every page, in both modes: its background, its texts, and pictures
  void everyPage_data() {
    QTest::addColumn<int>("choice");
    QTest::newRow("Light") << int(ColorMode::Light);
    QTest::newRow("Dark") << int(ColorMode::Dark);
  }
  void everyPage() {
    QFETCH(int, choice);
    const bool dark = choice == ColorMode::Dark;
    choose(ColorMode::Choice(choice));
    QStringList wrong;
    // Fills the Shortcuts page, as opening the window does
    QTimer::singleShot(100, preferences, &QDialog::reject);
    preferences->display();
    preferences->show();
    QVERIFY(QTest::qWaitForWindowExposed(preferences));
    for ( int i = 0; i < tabs()->count(); i++ ) {
      tabs()->setCurrentIndex(i);
      settle();
      const QString name = tabs()->tabText(i);
      for ( const QString& p : problems(preferences, dark) ) wrong << name + ": " + p;
      const QImage bar = picture(tabs()->tabBar());
      for ( int tab = 0; tab < tabs()->count(); tab++ )
        if ( textContrast(part(bar, tabs()->tabBar()->tabRect(tab).adjusted(6, 4, -6, -4))) < (!dark && tab == i ? 3.0 : 4.5) ) wrong << name + ": the tab " + tabs()->tabText(tab);
      keep(picture(preferences), QString("preferences-%1-%2").arg(name.toLower().replace(' ', '-'), nameOf(choice)));
    }
    preferences->hide();

    // All kinds of fields that a generator can have
    Shapes::Description generator;
    generator.help = "A generator with one value of each kind.";
    for ( const auto& type : { Shapes::Value::Number, Shapes::Value::WholeNumber, Shapes::Value::Choice, Shapes::Value::YesNo } ) {
      Shapes::Value value;
      value.type = type;
      value.name = "value" + std::to_string(int(type));
      value.label = "Value " + std::to_string(int(type) + 1);
      value.least = 0;
      value.most = 10;
      value.standard = type == Shapes::Value::Choice ? Shapes::Setting(std::string("Gyroid")) : Shapes::Setting(1);
      if ( type == Shapes::Value::Choice ) value.choices = { "Gyroid", "Diamond" };
      generator.values.push_back(value);
    }
    GeneratorOptions *page = new GeneratorOptions("Generator", generator);
    options()->addWidget(page);
    window->mToolOptionsDockWidget->show();
    for ( int i = 0; i < options()->count(); i++ ) {
      window->setToolOptions(options()->widget(i));
      window->mToolOptionsDockWidget->adjustSize();
      settle();
      const QString name = options()->widget(i)->windowTitle();
      for ( const QString& p : problems(options(), dark) ) wrong << "Tool Options " + name + ": " + p;
      if ( name == "Generator" || name.startsWith("Multi") || name.startsWith("Paint") || name.startsWith("Cubical") )
        keep(picture(window->mToolOptionsDockWidget), QString("tool-options-%1-%2").arg(name.toLower().replace(QRegularExpression("[^a-z0-9]+"), "-"), nameOf(choice)));
    }
    options()->setCurrentIndex(0);
    delete page;
    QVERIFY2(wrong.isEmpty(), qPrintable("\n" + wrong.join("\n")));
  }

  // Check boxes and radio buttons, checked or not, can be seen and told apart
  void checkBoxesAreClear() {
    choose(ColorMode::Dark);
    QWidget page;
    QVBoxLayout *layout = new QVBoxLayout(&page);
    QCheckBox *box = new QCheckBox("A check box");
    QRadioButton *button = new QRadioButton("A radio button"), *other = new QRadioButton("Another");
    for ( QWidget *w : std::initializer_list<QWidget*>{ box, button, other } ) layout->addWidget(w);
    page.show();
    QVERIFY(QTest::qWaitForWindowExposed(&page));
    for ( QAbstractButton *b : std::initializer_list<QAbstractButton*>{ box, button } ) {
      const QRect mark(0, 0, 17, b->height());
      const QImage off = part(picture(b), mark);
      b->setChecked(true);
      settle();
      const QImage on = part(picture(b), mark);
      const QRgb back = page.palette().color(QPalette::Window).rgb();
      for ( const QImage& image : { off, on } ) {
        double most = 1;
        for ( int y = 0; y < image.height(); y++ ) for ( int x = 0; x < image.width(); x++ ) most = qMax(most, contrast(image.pixel(x, y), back));
        QVERIFY2(most >= 4.5, qPrintable(b->text() + QString(" %1").arg(most)));
      }
      int differ = 0;
      for ( int y = 0; y < off.height(); y++ ) for ( int x = 0; x < off.width(); x++ ) differ += contrast(off.pixel(x, y), on.pixel(x, y)) > 3;
      QVERIFY2(differ > 60, qPrintable(b->text() + QString(" %1").arg(differ)));
    }
  }

  // The item under the mouse stands out, and one that is disabled looks it
  void menus_data() { everyPage_data(); }
  void menus() {
    QFETCH(int, choice);
    const bool dark = choice == ColorMode::Dark;
    choose(ColorMode::Choice(choice));
    window->mToolOptionsDockWidget->hide();
    settle();
    const QImage main = picture(window);
    keep(main, "main-window-" + nameOf(choice));

    QMenuBar *bar = static_cast<QMainWindow*>(window)->menuBar();
    QMenu *file = bar->actions().first()->menu();
    QAction *item = nullptr, *disabled = nullptr, *exportItem = nullptr;
    for ( QAction *a : file->actions() ) {
      if ( a->text().remove('&').startsWith("Save As") ) item = a;
      if ( a->text().remove('&').startsWith("Load Texture") ) disabled = a;
      if ( a->menu() && a->text().contains("xport") ) exportItem = a;
    }
    QVERIFY(item && disabled && exportItem);
    disabled->setEnabled(false);
    const auto enable = qScopeGuard([&]() { disabled->setEnabled(true); file->close(); });
    file->popup(window->mapToGlobal(QPoint(20, 60)));
    QVERIFY(QTest::qWaitForWindowExposed(file));
    file->setActiveAction(nullptr);
    settle();
    const QImage plain = picture(file);
    file->setActiveAction(item);
    settle();
    const QImage active = picture(file);
    // The text only: without the icon, whose colors differ
    const auto text = [&](const QImage& image, QAction *a) { return part(image, file->actionGeometry(a).adjusted(36, 3, -30, -3)); };
    QVERIFY(textContrast(text(plain, item)) >= 4.5);
    // In Light, the color under the mouse is that of the system
    QVERIFY(textContrast(text(active, item)) >= (dark ? 4.5 : 3.0));
    QVERIFY(background(text(plain, item)) != background(text(active, item)));
    QVERIFY(textContrast(text(plain, disabled)) < 0.75*textContrast(text(plain, item)));
    if ( dark ) {
      QVERIFY(contrast(background(text(plain, item)), background(text(active, item))) >= 3);
      QVERIFY(textContrast(text(plain, disabled)) >= 3); // it can still be read
      QVERIFY(isDarkColor(background(plain)));
    } else
      QVERIFY(isLight(background(plain)));

    // The menu over the window, as on the screen
    QImage both = main;
    QPainter p(&both);
    p.drawImage(QPoint(bar->x() + 2, bar->y() + bar->height()), active);
    p.end();
    keep(both, "menu-" + nameOf(choice));
  }

  // Every icon of the tool bars has enough light parts
  void icons() {
    choose(ColorMode::Dark);
    const QRgb back = window->palette().color(QPalette::Window).rgb();
    int seen = 0;
    QStringList dim;
    for ( QToolBar *bar : window->findChildren<QToolBar*>() )
      for ( QAction *a : bar->actions() ) {
        if ( a->icon().isNull() ) continue;
        const QImage image = a->icon().pixmap(QSize(32, 32), 1.0).toImage().convertToFormat(QImage::Format_ARGB32);
        double sum = 0;
        int n = 0;
        for ( int y = 0; y < image.height(); y++ ) for ( int x = 0; x < image.width(); x++ )
          if ( qAlpha(image.pixel(x, y)) > 128 ) { sum += contrast(image.pixel(x, y), back); n++; }
        seen++;
        if ( n == 0 || sum/n < 3 ) dim << a->text() + QString(" %1").arg(n ? sum/n : 0);
      }
    QVERIFY(seen > 30);
    QVERIFY2(dim.isEmpty(), qPrintable(dim.join(", ")));
    // The first ones are back in Light
    const auto cube = []() { return modeIcon("prim_cube.png").pixmap(QSize(32, 32), 1.0).toImage(); };
    const QImage light = cube();
    choose(ColorMode::Light);
    QVERIFY(cube() != light);
    QCOMPARE(cube(), QIcon(":/images/prim_cube.png").pixmap(QSize(32, 32), 1.0).toImage());
  }

  // The program has the picture of every icon in the menus and tool bars
  void noIconIsMissing() {
    int seen = 0;
    QStringList missing;
    for ( QAction *a : window->findChildren<QAction*>() ) {
      if ( a->icon().isNull() ) continue;
      seen++;
      if ( a->icon().pixmap(QSize(32, 32), 1.0).isNull() ) missing << a->text();
    }
    QVERIFY2(seen > 30, qPrintable(QString::number(seen)));
    QVERIFY2(missing.isEmpty(), qPrintable(missing.join(", ")));
#ifdef WITH_PYTHON
    for ( const char *name : { "Execute File", "Open File", "Convert Spaces To Tabs", "Set Tab Width" } ) {
      int found = 0;
      for ( QAction *a : window->mScriptEditorDockWidget->findChildren<QAction*>() )
        if ( a->text().remove('&') == name && !a->icon().isNull() ) found++;
      QVERIFY2(found == 1, name);
    }
#endif
  }

  void toolTipsStatusBarAndScrollBars() {
    choose(ColorMode::Dark);
    QStatusBar *status = static_cast<QMainWindow*>(window)->statusBar();
    status->showMessage("A message of the status bar");
    settle();
    QVERIFY(textContrast(picture(status)) >= 4.5 && isDarkColor(background(picture(status))));

    QToolTip::showText(window->mapToGlobal(QPoint(300, 300)), "A tool tip", window);
    QWidget *tip = nullptr;
    QTRY_VERIFY(([&]() {
      for ( QWidget *w : QApplication::topLevelWidgets() ) if ( w->inherits("QTipLabel") && w->isVisible() ) tip = w;
      return tip != nullptr;
    })());
    const QImage image = picture(tip);
    QToolTip::hideText();
    QVERIFY(textContrast(image) >= 4.5 && isDarkColor(background(image)));

    QScrollBar bar(Qt::Vertical);
    bar.setRange(0, 100);
    bar.setPageStep(20);
    bar.resize(bar.sizeHint().width(), 200);
    bar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&bar));
    QVERIFY(textContrast(picture(&bar)) >= 3);
  }

  // The colors of the model and of the script editor don't change
  void ownColorsStay() {
    choose(ColorMode::Light);
    GLWidget *view = window->getActive();
    // The size of the view differs a bit, with the tool bars
    const auto drawn = [&]() {
      const QImage image = view->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
      return QList<QRgb>{ image.pixel(image.width() - 5, 5), image.pixel(image.width()/2 + 8, image.height()/2 + 8) };
    };
    const QList<QRgb> model = drawn();
    QVERIFY(model.first() != model.last());
    const auto swatches = [&]() {
      QList<QRgb> colors;
      for ( QPushButton *b : preferences->findChildren<QPushButton*>() )
        if ( ColorButton *c = dynamic_cast<ColorButton*>(b) ) {
          c->resize(80, 24);
          const QImage image = picture(c);
          colors << image.pixel(image.width()/2, image.height()/2);
        }
      return colors;
    };
    const QList<QRgb> colors = swatches();
    QCOMPARE(colors.size(), 15);
    QCOMPARE(colors.first(), QColor(67,68,88).rgb());
#ifdef WITH_PYTHON
    window->mScriptEditorDockWidget->resize(600, 400);
    window->mScriptEditorDockWidget->show();
    QVERIFY(QTest::qWaitForWindowExposed(window->mScriptEditorDockWidget));
    const QList<QTextEdit*> edits = window->mScriptEditorDockWidget->findChildren<QTextEdit*>();
    QCOMPARE(edits.size(), 2);
    for ( QTextEdit *edit : edits ) edit->setPlainText("for i in range(3): print(i)  # a comment");
    const auto look = [&]() {
      settle();
      QList<QImage> images;
      // With its frame, which draws the background in some styles
      for ( QTextEdit *edit : edits ) images << part(picture(edit), QRect(4, 4, 300, 40));
      return images;
    };
    const QList<QImage> before = look();
    keep(picture(window->mScriptEditorDockWidget), "script-editor-light");
    QVERIFY(isDarkColor(background(before.first())) && isDarkColor(background(before.last())));
#endif
    choose(ColorMode::Dark);
    QCOMPARE(drawn(), model);
    QCOMPARE(swatches(), colors);
#ifdef WITH_PYTHON
    const QList<QImage> after = look();
    for ( int i = 0; i < 2; i++ ) {
      QCOMPARE(background(after[i]), background(before[i]));
      QVERIFY(textContrast(after[i]) >= 4.5);
    }
    keep(picture(window->mScriptEditorDockWidget), "script-editor-dark");
    window->mScriptEditorDockWidget->hide();
#endif
  }

#ifdef WITH_PYTHON
  // The title that a docked window has, and on some systems each tool window
  void dockTitle() {
    choose(ColorMode::Dark);
    QDockWidget *dock = window->mScriptEditorDockWidget;
    dock->setFloating(false);
    dock->show();
    settle();
    const auto restore = qScopeGuard([&]() { dock->setFloating(true); dock->hide(); });
    keep(picture(dock), "docked-dark");
    int seen = 0;
    for ( const char *name : { "qt_dockwidget_closebutton", "qt_dockwidget_floatbutton" } ) {
      QAbstractButton *b = dock->findChild<QAbstractButton*>(name);
      if ( !b || !b->isVisible() ) continue;
      const double c = textContrast(part(picture(dock), QRect(b->mapTo(dock, QPoint()), b->size())));
      QVERIFY2(c >= 4.5, qPrintable(QString("%1 %2").arg(name).arg(c)));
      seen++;
    }
    QCOMPARE(seen, 2);
  }
#endif

  // Dark leaves nothing behind
  void lightAgainIsTheSame() {
    choose(ColorMode::Light);
    window->mToolOptionsDockWidget->show();
    window->activateWindow();
    settle();
    const auto look = [&]() {
      QList<QImage> images;
      for ( int i = 0; i < options()->count(); i++ ) {
        options()->setCurrentIndex(i);
        settle();
        images << picture(options());
      }
      return images;
    };
    const QList<QImage> before = look();
    choose(ColorMode::Dark);
    settle();
    choose(ColorMode::Light);
    const QList<QImage> after = look();
    for ( int i = 0; i < before.size(); i++ )
      QVERIFY2(before[i] == after[i], qPrintable(options()->widget(i)->windowTitle()));
    int fields = 0;
    for ( QPushButton *b : preferences->findChildren<QPushButton*>() )
      if ( dynamic_cast<ColorButton*>(b) ) { QCOMPARE(b->minimumWidth(), 80); fields++; }
    QCOMPARE(fields, 15);
  }

private:
  bool isDarkPage() { settle(); return isDarkColor(background(picture(options()))); }
};

// With TOPMOD_START=<folder>: starts as the program does, with the settings in the
// folder, and says what the first windows look like
static int startOnce(int argc, char **argv) {
  TopMod app(argc, argv);
  QCoreApplication::processEvents();
  static const char *const names[] = { "default", "light", "dark" };
  printf("mode: %s\n", names[ColorMode::instance()->choice()]);
  for ( const QString& shown : firstShown ) printf("mode: %s\n", qPrintable(shown));
  fflush(stdout);
  app.getMainWindow()->setModified(false);
  return 0;
}

int main(int argc, char **argv) {
#ifdef _MSC_VER
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  // As in main.cc of the program
  wantDrawing();
#ifdef Q_OS_WIN
  QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
#endif
  // Leave the user's own settings alone
  QTemporaryDir settings;
  const QString start = qEnvironmentVariable("TOPMOD_START");
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, start.isEmpty() ? settings.path() : start);
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  if ( !start.isEmpty() ) return startOnce(argc, argv);
  QApplication app(argc, argv);
  settleDrawing();
  ModeTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "mode_tests.moc"
