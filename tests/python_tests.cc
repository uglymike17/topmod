// The script editor and the dlfl module, run in the window as a user would:
// type a script, press Ctrl+Return, and look at the history and the model.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include "MainWindow.hh"
#include "DLFLScriptEditor.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

// Reaches the mesh, which MainWindow keeps to itself
class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
};

class PythonTests : public QObject {
  Q_OBJECT

  Window *window;
  DLFLScriptEditor *editor;
  Editor *input;
  QTextEdit *history;
  QTemporaryDir dir;

  // Types the text into the script editor and runs it. Returns what the
  // history window shows afterwards that it didn't show before.
  QString run(const QString& text) {
    const QString before = history->toPlainText();
    input->setPlainText(text);
    QTest::keyClick(input, Qt::Key_Return, Qt::ControlModifier);
    QCoreApplication::processEvents();
    const QString after = history->toPlainText();
    return after.startsWith(before) ? after.mid(before.size()) : after;
  }

  int faces() { return int(window->mesh().num_faces()); }
  int vertices() { return int(window->mesh().num_vertices()); }

private slots:
  void initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(dir.isValid());
    window = new Window();
    window->resize(1000, 800);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    editor = window->findChild<DLFLScriptEditor*>();
    QVERIFY(editor);
    input = editor->findChild<Editor*>();
    QVERIFY(input);
    for ( QTextEdit *edit : editor->findChildren<QTextEdit*>() )
      if ( edit != input ) history = edit;
    QVERIFY(history);
  }

  void init() {
    window->setModified(false);
    window->clearUndoList();
    window->loadCube();
    window->getActive()->clearSelected();
  }

  void cleanupTestCase() { window->setModified(false); delete window; }

  // Python 3 starts in the window, with the dlfl module in it
  void startsPython() {
    const QString text = history->toPlainText();
    QVERIFY2(text.contains("Python 3."), qPrintable(text));
    QVERIFY2(text.contains("from dlfl import *"), qPrintable(text));
  }

  void runsACommand() {
    QCOMPARE(faces(), 6);
    run("dual()");
    QCOMPARE(faces(), 8);
    QCOMPARE(vertices(), 6);
  }

  void showsWhatAScriptPrints() {
    const QString out = run("print(len(faces(False)))");
    QVERIFY2(out.contains("6"), qPrintable(out));
  }

  // A true or false value may be anything Python can tell true from false
  void takesAnyTruthValue() {
    const QString out = run("dual(None)");
    QVERIFY2(!out.contains("Error"), qPrintable(out));
    QCOMPARE(faces(), 8);
    run("subdivideFace(faces(False)[0], [])"); // one triangle into three
    QCOMPARE(faces(), 8 - 1 + 3);
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  // Report a failed runtime check as text instead of in a message box
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  // As in main.cc of the program
  QSurfaceFormat format;
  format.setVersion(2, 1);
  format.setDepthBufferSize(24);
  QSurfaceFormat::setDefaultFormat(format);
#ifdef Q_OS_WIN
  QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
#endif
  // Leave the user's own settings alone
  QTemporaryDir settings;
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
  QApplication app(argc, argv);
  PythonTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "python_tests.moc"
