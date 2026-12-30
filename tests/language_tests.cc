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

// Opens the Preferences, as their entry of the menu does, and closes them after that
void inPreferences(const MainWindow *window, const std::function<void(TopModPreferences*)>& then) {
  QCoreApplication::processEvents();
  TopModPreferences *preferences = window->findChild<TopModPreferences*>();
  bool done = false;
  QTimer::singleShot(100, preferences, [&]() {
    then(preferences);
    done = true;
    preferences->reject();
  });
  preferences->display();
  if ( !done ) qFatal("the Preferences didn't stay open");
}

// ---- In the program that is started ----

void say(const QString& name, const QString& value) {
  printf("LANGUAGE %s\n", QJsonDocument(QJsonArray{ name, value }).toJson(QJsonDocument::Compact).constData());
}

// As a user does: a double click on the key, the new one on the keyboard, and OK.
// The entry is found by its group and name in English.
void giveKey(QTreeWidget *tree, const QString& path) {
  for ( QTreeWidgetItemIterator i(tree); *i; ++i ) {
    if ( (*i)->data(0, Qt::UserRole).toString() != path ) continue;
    QTimer::singleShot(100, tree, []() {
      QWidget *getter = QApplication::activeModalWidget();
      QLineEdit *line = getter ? getter->findChild<QLineEdit*>() : nullptr;
      if ( !line ) qFatal("no window for the key");
      QTest::keyClick(line, Qt::Key_F9, Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier);
      say("typed", line->text());
      getter->findChildren<QPushButton*>().first()->click();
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

  struct Start {
    QString language, edit, shown, typed;
    QStringList has;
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
    program.setProcessChannelMode(QProcess::MergedChannels);
    program.start(QCoreApplication::applicationFilePath(), QStringList());
    QVERIFY2(program.waitForFinished(120000), qPrintable(program.errorString()));
    const QByteArray all = program.readAll();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0, all.constData());
    for ( const QByteArray& line : all.split('\n') ) {
      if ( !line.startsWith("LANGUAGE ") ) continue;
      const QJsonArray said = QJsonDocument::fromJson(line.mid(9)).array();
      const QString name = said[0].toString(), value = said[1].toString();
      if ( name == "language" ) s.language += value;
      else if ( name == "edit" ) s.edit = value;
      else if ( name == "shown" ) s.shown += value;
      else if ( name == "typed" ) s.typed = value;
      else if ( name == "has" ) { if ( !s.has.contains(value) ) s.has << value; }
      else if ( name.startsWith("key ") ) s.keys[name.mid(4)] = value;
    }
    QVERIFY2(s.keys.size() > 150, all.constData());
  }
  static void sameKeys(const Texts& has, const Texts& wanted) {
    QCOMPARE(has.keys(), wanted.keys());
    QStringList wrong;
    for ( auto k = wanted.begin(); k != wanted.end(); ++k )
      if ( QKeySequence(has[k.key()]) != QKeySequence(k.value()) ) wrong << k.key() + ": " + has[k.key()] + ", not " + k.value();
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
      QTabWidget *tabs = p->findChild<QTabWidget*>();
      const QString pictures = qEnvironmentVariable("TOPMOD_PICTURES");
      for ( int i = 0; i < tabs->count(); i++ ) {
        tabs->setCurrentIndex(i);
        QApplication::processEvents();
        if ( !pictures.isEmpty() ) { QDir().mkpath(pictures); p->grab().save(QString("%1/preferences-%2-%3.png").arg(pictures, language).arg(i)); }
        // The window keeps its size: each text has the room that it needs
        for ( QWidget *w : tabs->widget(i)->findChildren<QWidget*>() )
          if ( w->isVisible() && (qobject_cast<QLabel*>(w) || qobject_cast<QAbstractButton*>(w)) && !w->property("text").toString().isEmpty() )
            if ( w->width() < w->minimumSizeHint().width() || !p->rect().contains(QRect(w->mapTo(p, QPoint()), w->size())) )
              cut << w->property("text").toString();
      }
      tabs->setCurrentIndex(0);
    });
    QCOMPARE(now.size(), english.size());
    // Not in their order, which changes when the window is shown
    english.sort();
    QStringList left;
    for ( const QString& text : now ) if ( english.contains(text) && !same.contains(text) ) left << text;
    qInfo("the same as in English: %s", qPrintable(left.join(" | ")));
    QVERIFY2(left.size() <= 3, qPrintable(left.join(" | ")));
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
    for ( const char *language : { "English", "German", "Hindi" } ) {
      languageEntry(window, language)->trigger();
      QCoreApplication::processEvents();
      const QStringList words = command->words();
      const int wanted = int(words.size()) / 2;
      QTimer::singleShot(100, command, [&]() {
        command->findChild<QLineEdit*>()->setText(words[wanted]);
        command->accept();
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
