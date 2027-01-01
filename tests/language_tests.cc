// The languages: that the Preferences window follows the one that is chosen, that
// it is kept for the next start, and that the user's keys don't depend on it.
//
// The checks of what is kept start the program as main.cc does, in a process of its
// own: this same file, with TOPMOD_LANGUAGE_START=<folder of the settings>.

#include <QtTest>
#include <QtWidgets>
#include <QtXml>

#include <cstdio>
#include <functional>

#include "CommandCompleter.hh"
#include "MainWindow.hh"
#include "TopMod.hh"
#include "TopModPreferences.hh"
#include "drawing_choice.hh"
#ifdef TOPMOD_QRHI
#include "RhiSurface.hh"
#include "other_api.hh"
#endif

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

namespace {

const char *const languages[] = { "Spanish", "German", "French", "Italian", "Hindi" };

// The entries have their names in the language of the program. The window gets a new
// language with an event.
QAction *languageEntry(const MainWindow *window, const char *name) {
  QCoreApplication::processEvents();
  const QString shown = QCoreApplication::translate("MainWindow", name);
  for ( QAction *a : window->findChildren<QAction*>() ) if ( a->text() == shown ) return a;
  qFatal("no language %s", name);
  return nullptr;
}

QString editMenu(const MainWindow *window) { return static_cast<const QMainWindow*>(window)->menuBar()->actions().at(1)->text(); }

QTreeWidget *keysOf(const TopModPreferences *preferences) { return preferences->findChild<QTreeWidget*>("twShortcuts"); }

// Does something once in a window that exec() opens, when that waits for the user. Not
// earlier: a window that is closed while it opens, which takes long on some computers,
// would wait for ever.
class WhenItWaits {
  QTimer timer;
public:
  explicit WhenItWaits(const std::function<bool()>& then) {
    const int level = QThread::currentThread()->loopLevel();
    QObject::connect(&timer, &QTimer::timeout, [this, level, then]() {
      if ( QThread::currentThread()->loopLevel() <= level ) return;
      timer.stop();
      if ( !then() ) timer.start(); // it wants to be asked again
    });
    timer.start(50);
  }
};

// Opens the Preferences, as their entry of the menu does, and closes them after that
void inPreferences(const MainWindow *window, const std::function<void(TopModPreferences*)>& then) {
  QCoreApplication::processEvents();
  TopModPreferences *preferences = window->findChild<TopModPreferences*>();
  bool done = false;
  const WhenItWaits waits([&]() {
    then(preferences);
    done = true;
    preferences->reject();
    return true;
  });
  preferences->display();
  if ( !done ) qFatal("the Preferences didn't stay open");
}

// ---- In the program that is started ----

void say(const QString& name, const QString& value) {
  printf("LANGUAGE %s\n", QJsonDocument(QJsonArray{ name, value }).toJson(QJsonDocument::Compact).constData());
  fflush(stdout);
}

// As a user does: a double click on the key, the new one on the keyboard, and OK.
// The entry is found by its group and name in English.
void giveKey(QTreeWidget *tree, const QString& path) {
  for ( QTreeWidgetItemIterator i(tree); *i; ++i ) {
    if ( (*i)->data(0, Qt::UserRole).toString() != path ) continue;
    const WhenItWaits waits([]() {
      QWidget *getter = QApplication::activeModalWidget();
      QLineEdit *line = getter ? getter->findChild<QLineEdit*>() : nullptr;
      if ( !line ) qFatal("no window for the key");
      QTest::keyClick(line, Qt::Key_F9, Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier);
      say("typed", line->text());
      getter->findChildren<QPushButton*>().first()->click();
      return true;
    });
    emit tree->itemDoubleClicked(*i, 1);
    return;
  }
  qFatal("no entry %s", qPrintable(path));
}

int startOnce(int argc, char **argv) {
  QCoreApplication::setOrganizationName(qEnvironmentVariable("TOPMOD_LANGUAGE_OWNER"));
  TopMod app(argc, argv);
  MainWindow *window = app.getMainWindow();
  int result = 1;
  QTimer::singleShot(300, window, [&]() {
    // What it started with
    for ( const char *name : { "English", "Spanish", "German", "French", "Italian", "Hindi" } )
      if ( languageEntry(window, name)->isChecked() ) say("language", name);
    say("edit", editMenu(window));
    for ( QMessageBox *box : window->findChildren<QMessageBox*>() )
      if ( box->isVisible() ) { say("told", box->text()); box->button(QMessageBox::Ok)->click(); }
    inPreferences(window, [&](TopModPreferences *preferences) {
      for ( QTreeWidgetItemIterator i(keysOf(preferences)); *i; ++i )
        if ( const QString path = (*i)->data(0, Qt::UserRole).toString(); !path.isEmpty() ) {
          say("key " + path, (*i)->text(1));
          if ( (*i)->text(1).contains("F9") ) say("shown", (*i)->text(0));
        }
    });
    // What really has the key
    for ( QAction *a : window->findChildren<QAction*>() + QList<QAction*>() )
      if ( a->shortcut().toString(QKeySequence::PortableText) == "Ctrl+Alt+Shift+F9" ) say("has", a->text());
    for ( QWidget *w : QApplication::allWidgets() )
      if ( !w->window()->isAncestorOf(window) && w->window() != window )
        for ( QAction *a : w->findChildren<QAction*>(Qt::FindDirectChildrenOnly) )
          if ( a->shortcut().toString(QKeySequence::PortableText) == "Ctrl+Alt+Shift+F9" ) say("has", a->text());

    const QByteArray language = qgetenv("TOPMOD_LANGUAGE_CHOOSE");
    const QString path = qEnvironmentVariable("TOPMOD_LANGUAGE_KEY");
    if ( !language.isEmpty() ) languageEntry(window, language.constData())->trigger();
    if ( !path.isEmpty() ) {
      inPreferences(window, [&](TopModPreferences *preferences) { giveKey(keysOf(preferences), path); });
    }
    fflush(stdout);
    result = 0;
    window->setModified(false);
    window->close();
    app.quit();
  });
  app.exec();
  return result;
}

} // namespace

// ---- The tests ----

class LanguageTests : public QObject {
  Q_OBJECT

  MainWindow *window;

  using Texts = QMap<QString, QString>;

  // All that the Preferences show
  static QStringList textsOf(const TopModPreferences *preferences) {
    QStringList all{ preferences->windowTitle() };
    const QTabWidget *tabs = preferences->findChild<QTabWidget*>();
    for ( int i = 0; i < tabs->count(); i++ ) all << tabs->tabText(i);
    for ( const QLabel *w : preferences->findChildren<QLabel*>() ) all << w->text();
    for ( const QAbstractButton *w : preferences->findChildren<QAbstractButton*>() ) all << w->text();
    all.removeAll(QString()); // such as the arrows beside the tabs
    const QTreeWidget *tree = keysOf(preferences);
    for ( int i = 0; i < tree->columnCount(); i++ ) all << tree->headerItem()->text(i);
    return all;
  }
  // Of the entries and their groups, by the name in English
  static Texts entriesOf(const TopModPreferences *preferences) {
    Texts texts;
    const QTreeWidget *tree = keysOf(preferences);
    for ( int i = 0; i < tree->topLevelItemCount(); i++ ) {
      const QTreeWidgetItem *group = tree->topLevelItem(i);
      for ( int k = 0; k < group->childCount(); k++ ) {
        const QString path = group->child(k)->data(0, Qt::UserRole).toString();
        texts[path] = group->child(k)->text(0);
        texts[path.section('/', 0, 0)] = group->text(0);
      }
    }
    return texts;
  }

  // The texts of the Preferences that can't be read whole, also not after scrolling down,
  // and the pages that scroll sideways. With pictures of the pages, if they are wanted.
  static QStringList cutIn(TopModPreferences *p, const QString& name) {
    QStringList cut;
    QTabWidget *tabs = p->findChild<QTabWidget*>();
    const QString pictures = qEnvironmentVariable("TOPMOD_PICTURES");
    for ( int i = 0; i < tabs->count(); i++ ) {
      tabs->setCurrentIndex(i);
      QApplication::processEvents();
      if ( !pictures.isEmpty() ) { QDir().mkpath(pictures); p->grab().save(QString("%1/preferences-%2-%3.png").arg(pictures, name).arg(i)); }
      const QString page = tabs->tabText(i);
      // Its text: on macOS, the frame of the first tab can begin a pixel or two outside
      if ( !tabs->rect().contains(tabs->tabBar()->tabRect(i).adjusted(4, 0, -4, 0).translated(tabs->tabBar()->pos())) ) cut << "tab " + page;
      QAbstractScrollArea *area = qobject_cast<QAbstractScrollArea*>(tabs->widget(i));
      if ( !area ) area = tabs->widget(i)->findChild<QTreeWidget*>();
      if ( !area ) { cut << page + " doesn't scroll"; continue; }
      if ( area->horizontalScrollBar()->maximum() > 0 ) cut << page + " scrolls sideways";
      if ( QTreeWidget *tree = qobject_cast<QTreeWidget*>(area) ) {
        for ( QTreeWidgetItemIterator k(tree); *k; ++k )
          for ( int column = 0; column < 2; column++ )
            if ( tree->visualRect(tree->indexFromItem(*k, column)).width() < tree->fontMetrics().horizontalAdvance((*k)->text(column)) ) cut << (*k)->text(column);
        continue;
      }
      for ( QWidget *w : area->viewport()->findChildren<QWidget*>() ) {
        const QString text = w->property("text").toString();
        const QLabel *label = qobject_cast<QLabel*>(w);
        if ( !w->isVisible() || text.isEmpty() || !(label || qobject_cast<QAbstractButton*>(w)) ) continue;
        static_cast<QScrollArea*>(area)->ensureWidgetVisible(w, 0, 0);
        const QSize needs = label ? label->fontMetrics().boundingRect(QRect(0, 0, w->width(), 10000), Qt::TextWordWrap, text).size() : w->minimumSizeHint();
        if ( w->width() < needs.width() || w->height() < needs.height() || !area->viewport()->rect().contains(QRect(w->mapTo(area->viewport(), QPoint()), w->size())) ) cut << text;
      }
      for ( const QDoubleSpinBox *box : area->viewport()->findChildren<QDoubleSpinBox*>() )
        if ( box->width() < box->sizeHint().width() || box->height() < box->sizeHint().height() ) cut << box->text();
      area->verticalScrollBar()->setValue(0);
      // OK and Cancel, on every page
      int below = 0;
      for ( const QPushButton *b : p->findChildren<QPushButton*>(Qt::FindDirectChildrenOnly) ) {
        below++;
        if ( !b->isVisible() || b->width() < b->minimumSizeHint().width() || b->height() < b->minimumSizeHint().height()
          || !p->rect().contains(b->geometry()) || b->geometry().intersects(tabs->geometry()) ) cut << b->text();
      }
      if ( below != 2 ) cut << "OK and Cancel";
    }
    tabs->setCurrentIndex(0);
    return cut;
  }

  struct Start {
    QString language, edit, shown, typed;
    QStringList has, told;
    Texts keys;
  };
  static void start(Start& s, const QString& settings, const QString& choose = QString(), const QString& key = QString()) {
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("TOPMOD_LANGUAGE_START", settings);
    environment.insert("TOPMOD_LANGUAGE_OWNER", owner());
    environment.insert("TOPMOD_LANGUAGE_CHOOSE", choose);
    environment.insert("TOPMOD_LANGUAGE_KEY", key);
    program.setProcessEnvironment(environment);
    program.start(QCoreApplication::applicationFilePath(), QStringList());
    QVERIFY2(program.waitForFinished(120000), qPrintable(program.errorString()));
    // Only what say() says. In one pipe with the messages of Qt, one of those can come in
    // the middle of a line, and that line is lost.
    const QByteArray all = program.readAllStandardOutput(), messages = program.readAllStandardError();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0, (all + messages).constData());
    for ( const QByteArray& line : all.split('\n') ) {
      if ( !line.startsWith("LANGUAGE ") ) continue;
      const QJsonArray said = QJsonDocument::fromJson(line.mid(9)).array();
      const QString name = said[0].toString(), value = said[1].toString();
      if ( name == "language" ) s.language += value;
      else if ( name == "edit" ) s.edit = value;
      else if ( name == "shown" ) s.shown += value;
      else if ( name == "typed" ) s.typed = value;
      else if ( name == "told" ) s.told << value;
      else if ( name == "has" ) { if ( !s.has.contains(value) ) s.has << value; }
      else if ( name.startsWith("key ") ) s.keys[name.mid(4)] = value;
    }
    QVERIFY2(s.keys.size() > 150, all.constData());
  }
  static void sameKeys(const Texts& has, const Texts& wanted) {
    QStringList wrong;
    for ( auto k = has.begin(); k != has.end(); ++k ) if ( !wanted.contains(k.key()) ) wrong << k.key() + " is new";
    for ( auto k = wanted.begin(); k != wanted.end(); ++k )
      if ( !has.contains(k.key()) ) wrong << k.key() + " is missing";
      else if ( QKeySequence(has[k.key()]) != QKeySequence(k.value()) ) wrong << k.key() + ": " + has[k.key()] + ", not " + k.value();
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(" | ")));
  }
  // Of the started program. The other tests share a folder for it, also with those of
  // another build that runs at the same time; these have their own, which goes away.
  static QString owner() { return QString("TopMod27 languages %1").arg(QCoreApplication::applicationPid()); }
  static QString shortcutsFolder() { return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/" + owner(); }
  static QString shortcutsFile() { return shortcutsFolder() + "/TopMod27/shortcuts_en_us.xml"; }
  static void forgetKeys() { QDir(shortcutsFolder()).removeRecursively(); }

private slots:
  void initTestCase() {
    window = new MainWindow;
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
  }
  void cleanupTestCase() { window->setModified(false); delete window; }

  void eachLanguage_data() {
    QTest::addColumn<QString>("language");
    for ( const char *name : languages ) QTest::newRow(name) << QString(name);
  }

  void preferences_data() { eachLanguage_data(); }
  void preferences() {
    QFETCH(QString, language);
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); });
    // The names that these languages share with English
    const QStringList same{ "", "OK", "...", "Script Editor", "Reset" };
    QStringList english, now, again;
    Texts englishEntries, entries;
    inPreferences(window, [&](TopModPreferences *p) { english = textsOf(p); englishEntries = entriesOf(p); });
    QVERIFY(english.contains("Near Plane:") && english.contains("Shortcuts") && english.contains("Warm Light Color:"));
    QVERIFY(englishEntries.size() > 170);
    languageEntry(window, qPrintable(language))->trigger();
    QStringList cut;
    inPreferences(window, [&](TopModPreferences *p) {
      now = textsOf(p);
      entries = entriesOf(p);
      cut = cutIn(p, language);
    });
    QCOMPARE(now.size(), english.size());
    // Not in their order, which changes when the window is shown
    english.sort();
    QStringList left;
    for ( const QString& text : now ) if ( english.contains(text) && !same.contains(text) ) left << text;
    qInfo("the same as in English: %s", qPrintable(left.join(" | ")));
    QVERIFY2(left.size() <= 3, qPrintable(left.join(" | ")));
    // Without a font for its script, the text is only boxes, as wide as they happen to be
    if ( language == "Hindi" && QFontDatabase::families(QFontDatabase::Devanagari).isEmpty() )
      qWarning("No font here has the script of Hindi: the widths of its texts are NOT checked");
    else
      QVERIFY2(cut.isEmpty(), qPrintable(cut.join(" | ")));
    // The groups and the entries on the page Shortcuts: the same ones, in the language
    QCOMPARE(entries.keys(), englishEntries.keys());
    QStringList leftGroups, leftEntries;
    for ( auto i = entries.begin(); i != entries.end(); ++i )
      if ( i.value() == englishEntries[i.key()] ) (i.key().contains('/') ? leftEntries : leftGroups) << i.value();
    qInfo("groups and entries the same as in English: %s", qPrintable((leftGroups + leftEntries).join(" | ")));
    QVERIFY2(leftGroups.size() <= 1, qPrintable(leftGroups.join(" | ")));
    QVERIFY2(leftEntries.size() < 25 && !leftEntries.contains("Show Grid"), qPrintable(leftEntries.join(" | ")));
    for ( const QString& text : entries ) QVERIFY2(!QString(text).remove("A&M").contains('&') && !text.contains("..."), qPrintable(text));
    // And back
    window->setLanguageEnglish();
    inPreferences(window, [&](TopModPreferences *p) { again = textsOf(p); again.sort(); entries = entriesOf(p); });
    QCOMPARE(again, english);
    QCOMPARE(entries, englishEntries);
  }

  // As on a system with a wider font: the window grows
  void preferencesInAWideFont_data() { eachLanguage_data(); }
  void preferencesInAWideFont() {
    QFETCH(QString, language);
    if ( language == "Hindi" && QFontDatabase::families(QFontDatabase::Devanagari).isEmpty() ) QSKIP("no font here has the script of Hindi");
    TopModPreferences *preferences = window->findChild<TopModPreferences*>();
    const auto back = qScopeGuard([&]() { preferences->setFont(QFont()); window->setLanguageEnglish(); });
    QFont wide = preferences->font();
    wide.setStretch(150);
    preferences->setFont(wide);
    languageEntry(window, qPrintable(language))->trigger();
    QStringList cut;
    QSize size;
    inPreferences(window, [&](TopModPreferences *p) { cut = cutIn(p, language + "-wide"); size = p->size(); });
    qInfo("%d x %d", size.width(), size.height());
    QVERIFY2(cut.isEmpty(), qPrintable(cut.join(" | ")));
  }

  // The window fits on a small screen, such as that of GitHub's Macs, and on one where
  // the labels must wrap in any font
  void preferencesOnASmallScreen_data() {
    QTest::addColumn<QString>("language");
    QTest::addColumn<QSize>("room");
    QTest::addColumn<int>("stretch");
    for ( const QSize& room : { QSize(1024, 630), QSize(800, 480) } )
      for ( const int stretch : { 100, 150 } )
        for ( const QString& language : QStringList{ "English", "Spanish", "German", "French", "Italian", "Hindi" } )
          QTest::newRow(qPrintable(QString("%1, %2 x %3%4").arg(language).arg(room.width()).arg(room.height()).arg(stretch > 100 ? ", wide" : ""))) << language << room << stretch;
  }
  void preferencesOnASmallScreen() {
    QFETCH(QString, language);
    QFETCH(QSize, room);
    QFETCH(int, stretch);
    if ( language == "Hindi" && QFontDatabase::families(QFontDatabase::Devanagari).isEmpty() ) QSKIP("no font here has the script of Hindi");
    TopModPreferences *preferences = window->findChild<TopModPreferences*>();
    const auto back = qScopeGuard([&]() { preferences->setRoom(QSize()); preferences->setFont(QFont()); window->setLanguageEnglish(); });
    preferences->setRoom(room);
    QFont font = preferences->font();
    font.setStretch(stretch);
    preferences->setFont(font);
    languageEntry(window, qPrintable(language))->trigger();
    QStringList cut;
    QSize size;
    int wrapped = 0;
    inPreferences(window, [&](TopModPreferences *p) {
      size = p->size();
      cut = cutIn(p, QString("%1-%2-%3").arg(language).arg(room.width()).arg(stretch));
      for ( const QLabel *l : p->findChildren<QLabel*>() ) wrapped += l->height() >= l->sizeHint().height() + l->fontMetrics().height();
    });
    qInfo("%d x %d, %d labels wrapped", size.width(), size.height(), wrapped);
    // Two columns of long words, such as "Flächenschwerpunkte" in the wide font of macOS,
    // have no room there: such a page may scroll sideways too, and shows every text then
    if ( room.width() == 800 && stretch > 100 ) cut = cut.filter(QRegularExpression("^(?!.* scrolls sideways$)"));
    QVERIFY2(cut.isEmpty(), qPrintable(cut.join(" | ")));
    QVERIFY(size.width() <= room.width() && size.height() <= room.height());
  }

  // The language that was chosen is there at the next start; without one, English
  void isKept() {
    QTemporaryDir settings;
    const auto away = qScopeGuard([]() { forgetKeys(); });
    const QStringList order{ "", "German", "Hindi", "English", "" };
    for ( int i = 0; i < order.size(); i++ ) {
      Start s;
      start(s, settings.path(), order[i]);
      if ( QTest::currentTestFailed() ) return;
      const QString wanted = i == 0 || order[i - 1].isEmpty() ? QString("English") : order[i - 1];
      QCOMPARE(s.language, wanted);
      QCOMPARE(s.edit == "&Edit", wanted == "English");
      if ( wanted == "German" ) QCOMPARE(s.edit.remove('&'), QString("Bearbeiten"));
    }
    // A language that TopMod27 doesn't have, or no longer
    QSettings(settings.path() + "/TopMod27.ini", QSettings::IniFormat).setValue("Language", "tr");
    Start s;
    start(s, settings.path());
    if ( QTest::currentTestFailed() ) return;
    QCOMPARE(s.language, QString("English"));
    QCOMPARE(s.edit, QString("&Edit"));
  }

  // A key that is given in one language is there in all of them, and the others stay
  void keysAreKept_data() {
    QTest::addColumn<QString>("path");
    QTest::newRow("instead of the usual one") << "File Menu/Save &As...";
    QTest::newRow("none before") << "Edit Menu/&Clear Undo List";
    QTest::newRow("with a / in its name") << "High Genus Operations/Add Hole/Handle";
  }
  void keysAreKept() {
    QFETCH(QString, path);
    QTemporaryDir settings;
    const auto away = qScopeGuard([]() { forgetKeys(); });
    Start first;
    start(first, settings.path(), "German");
    if ( QTest::currentTestFailed() ) return;
    QVERIFY2(first.keys.contains(path), qPrintable(first.keys.keys().join('\n')));
    QVERIFY(first.has.isEmpty());

    Texts wanted = first.keys;
    wanted[path] = QKeySequence("Ctrl+Alt+Shift+F9").toString();
    // In German: gives the key. Then in German, and it changes to English; then in
    // English, to Hindi; and in Hindi.
    const struct { const char *language, *next; } starts[] = { { "German", "" }, { "German", "English" }, { "English", "Hindi" }, { "Hindi", "" } };
    QStringList shown;
    for ( int i = 0; i < 4; i++ ) {
      Start s;
      start(s, settings.path(), starts[i].next, i ? QString() : path);
      if ( QTest::currentTestFailed() ) return;
      QCOMPARE(s.language, QString(starts[i].language));
      if ( i == 0 ) { QCOMPARE(QKeySequence(s.typed), QKeySequence("Ctrl+Alt+Shift+F9")); sameKeys(s.keys, first.keys); if ( QTest::currentTestFailed() ) return; continue; }
      sameKeys(s.keys, wanted);
      if ( QTest::currentTestFailed() ) return;
      QCOMPARE(s.has.size(), 1);
      shown << s.shown;
    }
    // Its name is in the language of each start
    QCOMPARE(QSet<QString>(shown.begin(), shown.end()).size(), 3);
    // The file has it once, by its name in English
    QFile file(shortcutsFile());
    QDomDocument all;
    QVERIFY(file.open(QIODevice::ReadOnly) && all.setContent(&file));
    int times = 0;
    const QDomNodeList entries = all.elementsByTagName("action");
    QCOMPARE(entries.size(), wanted.size());
    for ( int i = 0; i < entries.size(); i++ ) {
      const QDomElement e = entries.at(i).toElement();
      if ( !e.attribute("shortcut").contains("F9") ) continue;
      times++;
      QCOMPARE(e.attribute("context") + "/" + e.attribute("name"), path);
    }
    QCOMPARE(times, 1);
  }

  // --- Keys that version 1.1 saved

private:
  using Entries = QList<QStringList>; // context, name and key
  // The file of 1.1, with these keys
  static void saveOld(const Entries& own) {
    QFile old(QString(TOPMOD_TEST_DATA) + "/shortcuts-1.1.xml");
    QDomDocument all;
    QVERIFY(old.open(QIODevice::ReadOnly) && all.setContent(&old));
    for ( const QStringList& o : own ) {
      QDomElement found;
      const QDomNodeList entries = all.elementsByTagName("action");
      for ( int i = 0; i < entries.size(); i++ ) {
        const QDomElement e = entries.at(i).toElement();
        if ( e.attribute("context") == o[0] && e.attribute("name") == o[1] ) found = e;
      }
      // Of the entries that 1.1 has, only those with a / were saved in another way
      QCOMPARE(found.isNull(), o[0].contains('/'));
      if ( found.isNull() ) {
        found = all.createElement("action");
        found.setAttribute("context", o[0]);
        found.setAttribute("name", o[1]);
        all.documentElement().appendChild(found);
      }
      found.setAttribute("shortcut", o[2]);
    }
    QVERIFY(QDir().mkpath(QFileInfo(shortcutsFile()).path()));
    QFile file(shortcutsFile());
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(all.toByteArray(1)) > 0);
  }
  static void saveLanguage(const QTemporaryDir& settings, const char *language) {
    QSettings(settings.path() + "/TopMod27.ini", QSettings::IniFormat).setValue("Language", language);
  }

private slots:
  // The first start with them is in German, and the next one in English
  void oldKeys() {
    QTemporaryDir settings;
    const auto away = qScopeGuard([]() { forgetKeys(); });
    saveLanguage(settings, "de");
    const QString r = "Remeshing";
    // The renamed entries of the Remeshing menu, some of the others, and one without its usual key
    const Entries own{ { r, "Catmull Clark", "Alt+F1" }, { r, "Loop Subdivision", "Alt+F2" }, { r, "Doo Sabin", "Alt+F3" },
      { r, "Doo Sabin BC", "Alt+F5" }, { r, "Doo Sabin BC New", "Alt+F6" }, { r, "Loop Style", "Alt+F7" }, { r, "Loop Style Remeshing", "Alt+F8" },
      { r, "Dual Loop Style Remeshing", "Alt+F9" }, { r, "Dual Loop Subdivision", "Alt+F10" }, { r, "Honeycomb", "Alt+F11" },
      { "File Menu", "Save &As...", "Ctrl+Alt+F1" }, { "Edit Menu", "&Clear Undo List", "Ctrl+Alt+F2" },
      { "High Genus Operations/Add Hole", "Handle", "Ctrl+Alt+F3" }, { "High Genus Operations/Add Hole", "Handle CV", "Ctrl+Alt+F5" } };
    const Texts now{ { "Catmull Clark", "Catmull-Clark" }, { "Loop Subdivision", "Loop" }, { "Doo Sabin", "Doo-Sabin" }, { "Doo Sabin BC", "Doo-Sabin BC" },
      { "Doo Sabin BC New", "Doo-Sabin BC New" }, { "Loop Style", "Loop Style with Twist" }, { "Loop Style Remeshing", "Loop Style" },
      { "Dual Loop Style Remeshing", "Dual Loop Style" }, { "Dual Loop Subdivision", "Dual Loop" } };
    saveOld(own);
    if ( QTest::currentTestFailed() ) return;
    // Every key of the file, by the name that its entry has now
    Texts wanted;
    QFile file(shortcutsFile());
    QDomDocument all;
    QVERIFY(file.open(QIODevice::ReadOnly) && all.setContent(&file));
    file.close();
    const QDomNodeList entries = all.elementsByTagName("action");
    for ( int i = 0; i < entries.size(); i++ ) {
      const QDomElement e = entries.at(i).toElement();
      const QString context = e.attribute("context"), name = e.attribute("name"), key = e.attribute("shortcut");
      if ( !key.isEmpty() ) wanted[context + "/" + (context == r ? now.value(name, name) : name)] = key;
    }
    // These two languages are no longer in the menu
    for ( const char *gone : { "Languages/Catalan", "Languages/Turkish" } ) QCOMPARE(wanted.remove(gone), 1);
#ifndef WITH_PYTHON
    QCOMPARE(wanted.remove("Window Menu/Script Editor"), 1);
#endif
    QVERIFY(wanted.size() > 70);
    for ( const char *language : { "German", "English", "English" } ) {
      Start s;
      start(s, settings.path(), "English");
      if ( QTest::currentTestFailed() ) return;
      QCOMPARE(s.language, QString(language));
      QCOMPARE(s.told, QStringList());
      QStringList wrong;
      for ( auto k = wanted.begin(); k != wanted.end(); ++k )
        if ( QKeySequence(s.keys.value(k.key())) != QKeySequence(k.value()) ) wrong << k.key() + ": " + s.keys.value(k.key(), "no entry") + ", not " + k.value();
      // No entry has one of the user's keys that isn't its own
      for ( auto k = s.keys.begin(); k != s.keys.end(); ++k )
        for ( const QStringList& o : own )
          if ( QKeySequence(k.value()) == QKeySequence(o[2]) && !wanted.contains(k.key()) ) wrong << k.key() + " has " + k.value();
      QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(" | ")));
    }
  }

  // The key that an old version saved for Add Hole/Handle, when that key isn't free
  void oldKeyOfAddHole_data() {
    QTest::addColumn<Entries>("own");
    QTest::addColumn<Texts>("wanted");
    QTest::addColumn<QStringList>("told"); // the key, who keeps it and who has none, in German
    const QString hole = "High Genus Operations/Add Hole", key = "Ctrl+Alt+F3";
    const QString name = "Loch/Henkel hinzuf\u00fcgen";
    QTest::newRow("usual key of another entry") << Entries{ { hole, "Handle", "Ctrl+S" } }
      << Texts{ { hole + "/Handle", "" }, { "File Menu/&Save", "Ctrl+S" } } << QStringList{ "Ctrl+S", "Speichern", name };
    QTest::newRow("own key of an entry before it") << Entries{ { hole, "Handle CV", key }, { "Edit Menu", "&Clear Undo List", key } }
      << Texts{ { hole + "/Handle CV", "" }, { "Edit Menu/&Clear Undo List", key } } << QStringList{ key, QString(), name };
    QTest::newRow("own key of an entry after it") << Entries{ { hole, "Handle", key }, { "Texturing Operations", "Tile Texturing", key } }
      << Texts{ { hole + "/Handle", "" }, { "Texturing Operations/Tile Texturing", key } } << QStringList{ key, QString(), name };
    QTest::newRow("own key of a renamed entry") << Entries{ { hole, "Handle", key }, { "Remeshing", "Catmull Clark", key } }
      << Texts{ { hole + "/Handle", "" }, { "Remeshing/Catmull-Clark", key } } << QStringList{ key, "Catmull-Clark", name };
    QTest::newRow("one key for both") << Entries{ { hole, "Handle", key }, { hole, "Handle CV", key } }
      << Texts{ { hole + "/Handle", key }, { hole + "/Handle CV", "" } } << QStringList{ key, name, name };
    QTest::newRow("no key any more") << Entries{ { hole, "Handle", "" } } << Texts{ { hole + "/Handle", "" } } << QStringList();
    QTest::newRow("a new one since then") << Entries{ { hole, "Handle", key }, { "High Genus Operations", "Add Hole/Handle", "Ctrl+Alt+F6" } }
      << Texts{ { hole + "/Handle", "Ctrl+Alt+F6" } } << QStringList();
  }
  void oldKeyOfAddHole() {
    QFETCH(Entries, own);
    QFETCH(Texts, wanted);
    QFETCH(QStringList, told);
    QTemporaryDir settings;
    const auto away = qScopeGuard([]() { forgetKeys(); });
    saveLanguage(settings, "de");
    saveOld(own);
    if ( QTest::currentTestFailed() ) return;
    for ( int time = 1; time <= 2; time++ ) {
      Start s;
      start(s, settings.path(), "English");
      if ( QTest::currentTestFailed() ) return;
      for ( auto k = wanted.begin(); k != wanted.end(); ++k ) {
        QVERIFY2(s.keys.contains(k.key()), qPrintable(k.key()));
        QVERIFY2(QKeySequence(s.keys[k.key()]) == QKeySequence(k.value()), qPrintable(k.key() + ": " + s.keys[k.key()]));
      }
      // Once, in the language of the program
      QCOMPARE(s.told.size(), time == 1 && !told.isEmpty() ? 1 : 0);
      for ( const QString& text : s.told ) {
        QVERIFY2(text.contains(QKeySequence(told[0]).toString(QKeySequence::NativeText)), qPrintable(text));
        QVERIFY2(text.contains(told[1]) && text.contains(told[2]), qPrintable(text));
        QVERIFY2(!text.contains("was the key of both"), qPrintable(text));
      }
    }
  }

  // --- The view

  // The names of the modes in its corner change at once
  void namesInTheView() {
    const auto back = qScopeGuard([&]() { window->setMode(MainWindow::NormalMode); window->setLanguageEnglish(); QCoreApplication::processEvents(); });
    GLWidget *view = window->getActive();
    const auto names = [&]() {
      QCoreApplication::processEvents();
      return QStringList{ view->modeString(), view->extrusionModeString(), view->getSelectionMaskString(), view->remeshingSchemeString() };
    };
    window->setLanguageEnglish();
    window->setMode(MainWindow::MultiSelectFace);
    window->setExtrusionMode(MainWindow::OctahedralExtrude);
    window->setRemeshingScheme(MainWindow::Honeycomb);
    const QStringList english = names();
    QCOMPARE(english, QStringList({ "Multi-Select Face", "Octahedral", "Faces", "Honeycomb" }));
    const QString englishTexts = "Mode: Multi-Select Face\nRemeshing Mode: Honeycomb\nExtrusion Mode: Octahedral\nSelection Mode: Faces";
    QCOMPARE(view->modeTexts(), englishTexts);
    for ( const char *language : languages ) {
      languageEntry(window, language)->trigger();
      const QStringList now = names();
      const auto in = [](const char *context, const char *text) { return QCoreApplication::translate(context, text); };
      QCOMPARE(now, QStringList({ in("MainWindow", "Multi-Select Face"), in("ExtrusionsMode", "Octahedral"), in("MainWindow", "Faces"), in("RemeshingMode", "Honeycomb") }));
      QVERIFY2(now[0] != english[0] && now[1] != english[1] && now[3] != english[3], language);
      // And what stands before them
      const QStringList lines = view->modeTexts().split('\n'), englishLines = englishTexts.split('\n');
      QCOMPARE(lines.size(), 4);
      const int nameIn[] = { 0, 3, 1, 2 };
      const char *const labels[] = { "Mode: %1", "Remeshing Mode: %1", "Extrusion Mode: %1", "Selection Mode: %1" };
      for ( int i = 0; i < 4; i++ ) {
        const QString label = in("GLWidget", labels[i]);
        QVERIFY2(label != labels[i], qPrintable(QString(language) + ": " + labels[i]));
        QCOMPARE(lines[i], label.arg(now[nameIn[i]]));
        QVERIFY(lines[i] != englishLines[i]);
      }
      // As when the mode is chosen in this language
      window->setMode(MainWindow::NormalMode);
      window->setMode(MainWindow::MultiSelectFace);
      window->setExtrusionMode(MainWindow::OctahedralExtrude);
      QCOMPARE(names(), now);
    }
    window->setLanguageEnglish();
    QCOMPARE(names(), english);
    QCOMPARE(view->modeTexts(), englishTexts);
  }

  // What the view says with QRhi if it can't draw, here with the API of another system.
  // Runs by itself, as qrhi.nographics.languages.
  void qrhiFailure() {
#ifdef TOPMOD_QRHI
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); QCoreApplication::processEvents(); });
    // German before it fails, then the others
    languageEntry(window, "German")->trigger();
    QCoreApplication::processEvents();
    QWidget other;
    other.setAttribute(Qt::WA_ShowWithoutActivating);
    RhiSurface broken(*window->getActive(), otherApi());
    broken.setParent(&other);
    broken.setGeometry(0, 0, 300, 200);
    other.resize(300, 200);
    broken.show();
    other.show();
    QTRY_VERIFY(broken.findChild<QLabel*>("rhiFailure"));
    const QLabel *said = broken.findChild<QLabel*>("rhiFailure");
#ifdef Q_OS_MACOS
    const char *const texts[] = { "TopMod27 can't show the model.", "Start it with --opengl." };
#else
    const char *const texts[] = { "TopMod27 can't show the model.", "Start it without --qrhi." };
#endif
    QStringList all;
    for ( const char *language : { "German", "Spanish", "French", "Italian", "Hindi", "English" } ) {
      languageEntry(window, language)->trigger();
      QCoreApplication::processEvents();
      for ( const char *text : texts ) {
        QVERIFY2(said->text().contains(QCoreApplication::translate("RhiSurface", text)), qPrintable(said->text()));
        QCOMPARE(said->text().contains(text), language == QString("English"));
      }
      all << said->text();
    }
    all.removeDuplicates();
    QCOMPARE(all.size(), 6);
#else
    QSKIP("built without QRhi");
#endif
  }

  // The quick command finds what the user types by its text, so no two commands that
  // have different names in English can have the same one in another language
  void quickCommand_data() { eachLanguage_data(); }
  void quickCommand() {
    QFETCH(QString, language);
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); });
    const CommandCompleter *command = window->findChild<CommandCompleter*>();
    QVERIFY(command);
    QCoreApplication::processEvents();
    const QStringList english = command->words();
    languageEntry(window, qPrintable(language))->trigger();
    QCoreApplication::processEvents();
    const QStringList now = command->words();
    QCOMPARE(now.size(), english.size());
    QVERIFY(now.size() > 100);
    int same = 0;
    QStringList wrong;
    for ( int i = 0; i < now.size(); i++ ) {
      same += now[i] == english[i];
      const int first = int(now.indexOf(now[i]));
      if ( english[first] != english[i] ) wrong << now[i] + ": " + english[first] + ", " + english[i];
    }
    QVERIFY2(same < 20, qPrintable(QString::number(same)));
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
  }
  // It runs the command of that text
  void quickCommandRuns() {
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); });
    CommandCompleter *command = window->findChild<CommandCompleter*>();
    QLineEdit *line = command->findChild<QLineEdit*>();
    // The line takes any end of the typing for a Return, also when it loses the focus
    struct KeepFocus : QObject {
      bool eventFilter(QObject *, QEvent *e) override { return e->type() == QEvent::FocusOut; }
    } keepFocus;
    line->installEventFilter(&keepFocus);
    for ( const char *language : { "English", "German", "Hindi" } ) {
      languageEntry(window, language)->trigger();
      QCoreApplication::processEvents();
      const QStringList words = command->words();
      const int wanted = int(words.size()) / 2;
      const WhenItWaits waits([&]() {
        // It hides when another program takes the focus while it opens
        if ( !line->isVisible() ) { command->show(); return false; }
        line->setText(words[wanted]);
        command->accept();
        return true;
      });
      QCOMPARE(command->exec(), int(words.indexOf(words[wanted])));
    }
  }

  // Every text has its translation, with the same places for what is filled in
  void everyText_data() {
    QTest::addColumn<QString>("name");
    for ( const char *name : { "de", "es", "fr", "hi", "it" } ) QTest::newRow(name) << QString(name);
  }
  void everyText() {
    QFETCH(QString, name);
    QFile file(QString(TOPMOD_LANG) + "/topmod_" + name + ".ts");
    QDomDocument all;
    QVERIFY(file.open(QIODevice::ReadOnly) && all.setContent(&file));
    const QDomNodeList messages = all.elementsByTagName("message");
    QVERIFY(messages.size() > 700);
    static const QRegularExpression place("%\\d");
    const auto places = [](const QString& text) {
      QStringList list;
      for ( auto i = place.globalMatch(text); i.hasNext(); ) list << i.next().captured();
      list.sort();
      return list;
    };
    for ( int i = 0; i < messages.size(); i++ ) {
      const QDomElement m = messages.at(i).toElement(), t = m.firstChildElement("translation");
      const QString source = m.firstChildElement("source").text();
      QVERIFY2(!t.text().isEmpty() && !t.hasAttribute("type"), qPrintable(source));
      QVERIFY2(places(source) == places(t.text()), qPrintable(source));
    }
  }
};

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
  const QString start = qEnvironmentVariable("TOPMOD_LANGUAGE_START");
  QTemporaryDir settings;
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, start.isEmpty() ? settings.path() : start);
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  if ( !start.isEmpty() ) return startOnce(argc, argv);
  QApplication app(argc, argv);
  GLWidget::settleFormat();
  LanguageTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "language_tests.moc"
