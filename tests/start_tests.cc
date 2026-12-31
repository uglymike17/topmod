// What draws the model, by the options of the command line and by what the computer can.
//
// starts() starts the program as main.cc does, in a process of its own and with its own
// settings: this same file, with TOPMOD_DRAWING_START=<folder of the settings>.

#include <QtTest>
#include <QtWidgets>

#include <cstdio>

#include "GLWidget.hh"
#include "ShaderDrawing.hh"
#include "TopMod.hh"
#ifdef TOPMOD_QRHI
#include "RhiSurface.hh"
#endif

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

Q_DECLARE_METATYPE(TopMod::Drawing)

namespace {

const TopMod::Drawing opengl = TopMod::OpenGL, old = TopMod::OldOpenGL, rhi = TopMod::Rhi;

// ---- In the program that is started: what it draws with, once the cube is in the picture

int startOnce(int argc, char **argv) {
  TopMod app(argc, argv);
  MainWindow *window = app.getMainWindow();
  GLWidget *view = window->getActive();
  int result = 1;
  QTimer::singleShot(0, window, [&]() {
    if ( !QTest::qWaitFor([&]() { return view->isValid(); }, 60000) ) qFatal("the view draws nothing");
    window->loadCube();
    const QImage picture = view->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
    const QRgb back = picture.pixel(picture.width() - 5, 5);
    int drawn = 0;
    for ( int y = 0; y < picture.height(); y++ )
      for ( int x = 0; x < picture.width(); x++ ) drawn += picture.pixel(x, y) != back;
    const char *with = "QRhi";
    if ( !GLWidget::usesRhi() ) with = dynamic_cast<ShaderDrawing*>(view->getDrawing()) ? "OpenGL" : "old OpenGL";
    int boxes = 0;
    for ( QWidget *w : QApplication::topLevelWidgets() ) boxes += w->isVisible() && qobject_cast<QMessageBox*>(w);
    printf("START with: %s\nSTART has OpenGL: %d\nSTART boxes: %d\nSTART drawn: %d\n", with, view->context() != nullptr, boxes, drawn > picture.width()*picture.height()/200);
    fflush(stdout);
    window->setModified(false);
    result = 0;
    app.quit();
  });
  app.exec();
  return result;
}

} // namespace

// ---- The tests ----

class StartTests : public QObject {
  Q_OBJECT

private slots:
  // For every system, on each of them
  void chooses_data() {
    QTest::addColumn<QStringList>("options");
    QTest::addColumn<TopMod::Drawing>("onMac");
    QTest::addColumn<TopMod::Drawing>("elsewhere");
    QTest::addColumn<QStringList>("contradiction");
    const QStringList none;
    const auto row = [](const QStringList& options, TopMod::Drawing onMac, TopMod::Drawing elsewhere, const QStringList& contradiction) {
      QTest::newRow(qPrintable(options.isEmpty() ? QString("nothing") : options.join(' '))) << options << onMac << elsewhere << contradiction;
    };
    row({}, rhi, opengl, none);
    row({ "model.obj" }, rhi, opengl, none);
    row({ "--opengl", "model.obj" }, opengl, opengl, none);
    row({ "--opengl", "--opengl" }, opengl, opengl, none);
    row({ "--old-drawing" }, old, old, none);
    row({ "--new-drawing" }, rhi, opengl, none);
    row({ "--qrhi" }, rhi, rhi, none);
    // Whichever comes first
    row({ "--qrhi", "--opengl" }, opengl, opengl, { "--opengl", "--qrhi" });
    row({ "--opengl", "--qrhi" }, opengl, opengl, { "--opengl", "--qrhi" });
    row({ "--qrhi", "--old-drawing" }, old, old, { "--old-drawing", "--qrhi" });
    row({ "--opengl", "--old-drawing" }, old, old, { "--old-drawing", "--opengl" });
    row({ "--qrhi", "--opengl", "--old-drawing" }, old, old, { "--old-drawing", "--opengl", "--qrhi" });
    // Not options: a script and a model
    row({ "--script", "--opengl" }, rhi, opengl, none);
    row({ "--script", "file.py", "--opengl" }, opengl, opengl, none);
    row({ "--", "--old-drawing" }, rhi, opengl, none);
  }
  void chooses() {
    QFETCH(QStringList, options);
    QFETCH(TopMod::Drawing, onMac);
    QFETCH(TopMod::Drawing, elsewhere);
    QFETCH(QStringList, contradiction);
    QStringList said{ "from before" };
    QCOMPARE(TopMod::drawingFor(QStringList("topmod27") + options, &said, rhi), onMac);
    QCOMPARE(said, contradiction);
    QCOMPARE(TopMod::drawingFor(QStringList("topmod27") + options, &said, opengl), elsewhere);
    QCOMPARE(said, contradiction);
#ifdef Q_OS_MACOS
    QCOMPARE(TopMod::usualDrawing, rhi);
#else
    QCOMPARE(TopMod::usualDrawing, opengl);
#endif
  }

  void starts_data() {
    QTest::addColumn<QStringList>("options");
    QTest::addColumn<bool>("noDevice"); // as on a computer where QRhi has no Metal or Direct3D
    QTest::addColumn<QString>("contradiction");
    QTest::newRow("nothing") << QStringList() << false << "";
    QTest::newRow("--opengl") << QStringList("--opengl") << false << "";
    QTest::newRow("--old-drawing") << QStringList("--old-drawing") << false << "";
    QTest::newRow("--qrhi") << QStringList("--qrhi") << false << "";
    QTest::newRow("--qrhi --opengl") << QStringList{ "--qrhi", "--opengl" } << false << "--opengl, --qrhi. TopMod27 uses --opengl.";
    QTest::newRow("--qrhi --old-drawing") << QStringList{ "--qrhi", "--old-drawing" } << false << "--old-drawing, --qrhi. TopMod27 uses --old-drawing.";
    QTest::newRow("nothing, not possible") << QStringList() << true << "";
    QTest::newRow("--qrhi, not possible") << QStringList("--qrhi") << true << "";
    QTest::newRow("--opengl, not possible") << QStringList("--opengl") << true << "";
  }
  void starts() {
    QFETCH(QStringList, options);
    QFETCH(bool, noDevice);
    QFETCH(QString, contradiction);
    const bool usuallyRhi = TopMod::usualDrawing == rhi;
#ifdef TOPMOD_QRHI
    const bool possible = !noDevice;
    const QByteArray why = "can't be used on this computer";
#else
    const bool possible = false;
    const QByteArray why = "this TopMod27 was built without QRhi";
#endif
    const TopMod::Drawing asked = TopMod::drawingFor(QStringList("topmod27") + options);
    const QString with = asked == old ? "old OpenGL" : asked == rhi && possible ? "QRhi" : "OpenGL";

    QTemporaryDir folder;
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("TOPMOD_DRAWING_START", folder.path());
    if ( noDevice ) environment.insert("TOPMOD_QRHI_API", "none");
    // tests/CMakeLists.txt sets this for the Mesa of GitHub's Windows machines, which then
    // gives OpenGL 3.3 to everyone, also to the old drawing. gui.old runs without it, too.
    if ( asked == old ) environment.remove("MESA_GL_VERSION_OVERRIDE");
    program.setProcessEnvironment(environment);
    program.start(QCoreApplication::applicationFilePath(), options);
    QVERIFY2(program.waitForFinished(120000), qPrintable(program.errorString()));
    const QByteArray out = program.readAllStandardOutput(), said = program.readAllStandardError();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0, (out + said).constData());
    QMap<QString, QString> is;
    for ( const QString& line : QString::fromUtf8(out).split('\n') )
      if ( line.startsWith("START ") ) is[line.mid(6).section(": ", 0, 0)] = line.section(": ", 1).trimmed();
    QCOMPARE(is["with"], with);
    QCOMPARE(is["drawn"], QString("1"));
    if ( with != "QRhi" ) QCOMPARE(is["has OpenGL"], QString("1"));

#ifdef Q_OS_MACOS
    const QByteArray api = "QRhi: Metal on ";
#elif defined(Q_OS_WIN)
    const QByteArray api = "QRhi: Direct3D 11 on ";
#else
    const QByteArray api = "QRhi: OpenGL on ";
#endif
    QVERIFY2(said.contains(api) == (with == "QRhi"), said.constData());
    QCOMPARE(said.contains("contradict each other"), !contradiction.isEmpty());
    QVERIFY2(said.contains(contradiction.toUtf8()), said.constData());
    // If it isn't possible: without a message box, unless the user asked for it
    const bool fellBack = asked == rhi && !possible;
    QVERIFY2(said.contains(why) == fellBack, said.constData());
    QCOMPARE(said.contains("TopMod27 draws with OpenGL instead of Metal: "), fellBack && usuallyRhi);
    QCOMPARE(said.contains("--qrhi isn't possible: "), fellBack && !usuallyRhi);
    QCOMPARE(is["boxes"], QString::number(fellBack && !usuallyRhi));
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  const QString start = qEnvironmentVariable("TOPMOD_DRAWING_START");
  if ( start.isEmpty() ) {
    QCoreApplication app(argc, argv);
    StartTests tests;
    return QTest::qExec(&tests, argc, argv);
  }
  // As in main.cc of the program
  QStringList arguments;
  for ( int i = 0; i < argc; i++ ) arguments << QString::fromLocal8Bit(argv[i]);
  QSurfaceFormat::setDefaultFormat(GLWidget::surfaceFormat(TopMod::drawingFor(arguments) != old));
#ifdef Q_OS_WIN
  QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
#endif
  // Leave the user's own settings alone
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, start);
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  return startOnce(argc, argv);
}

#include "start_tests.moc"
