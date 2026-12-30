// The light: what TopMod27 starts with, and what Preferences saves and gives back.
//
// Each check starts the program as main.cc does, in a process of its own and with
// its own settings: this same file, with TOPMOD_LIGHT_START=<folder of the settings>.

#include <QtTest>
#include <QtWidgets>

#include <cstdio>

#include "ColorDialog.hh"
#include "DLFLLighting.hh"
#include "TopMod.hh"
#include "TopModPreferences.hh"
#include "drawing_choice.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

namespace {

// ---- In the program that is started ----

// What the program keeps to itself
struct Mesh : MainWindow { static DLFLObject& of(MainWindow *w) { return w->*(&Mesh::object); } };
struct ViewLight : GLWidget { static PointLight& of(GLWidget *v) { return v->*(&ViewLight::plight); } };

std::vector<RGBColor> cornerColors(DLFLObject& mesh) {
  std::vector<RGBColor> colors;
  for ( auto f = mesh.beginFace(); f != mesh.endFace(); ++f ) {
    DLFLFaceVertexPtrArray corners;
    (*f)->getCorners(corners);
    for ( DLFLFaceVertexPtr c : corners ) colors.push_back(c->color);
  }
  return colors;
}

struct Page {
  TopModPreferences *preferences;

  // What is to the right of a text on the page Colors
  template <class T> T *besides(const char *text) const {
    for ( QLabel *label : preferences->findChildren<QLabel*>() )
      if ( label->text() == text )
        for ( QGridLayout *grid : label->parentWidget()->findChildren<QGridLayout*>() ) {
          const int at = grid->indexOf(label);
          if ( at < 0 ) continue;
          int row, column, rows, columns;
          grid->getItemPosition(at, &row, &column, &rows, &columns);
          if ( QLayoutItem *item = grid->itemAtPosition(row, column + 1) ) return dynamic_cast<T*>(item->widget());
        }
    qFatal("Preferences has no %s", text);
    return nullptr;
  }
  ColorButton *warm() const { return besides<ColorButton>("Warm Light Color:"); }
  ColorButton *cool() const { return besides<ColorButton>("Cool Light Color:"); }
  QDoubleSpinBox *intensity() const { return besides<QDoubleSpinBox>("Light Intensity:"); }
  void press(const char *text) const {
    for ( QPushButton *b : preferences->findChildren<QPushButton*>() )
      if ( b->text() == text ) { b->click(); return; }
    qFatal("Preferences has no button %s", text);
  }

  // Clicks the button of a color. In the window that opens, chooses the color and
  // clicks OK or Cancel.
  static void choose(ColorButton *button, const QColor& color, QDialogButtonBox::StandardButton end) {
    bool answered = false;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&]() {
      QColorDialog *dialog = qobject_cast<QColorDialog*>(QApplication::activeModalWidget());
      if ( !dialog || answered ) return;
      answered = true;
      dialog->setCurrentColor(color);
      dialog->findChild<QDialogButtonBox*>()->button(end)->click();
    });
    timer.start(20);
    button->click();
    if ( !answered ) qFatal("no color window");
  }

  void step(const QString& s) const {
    const QString what = s.section('=', 0, 0), value = s.section('=', 1);
    if ( what == "warm" ) choose(warm(), QColor(value), QDialogButtonBox::Ok);
    else if ( what == "cool" ) choose(cool(), QColor(value), QDialogButtonBox::Ok);
    else if ( what == "cancel-warm" ) choose(warm(), QColor(value), QDialogButtonBox::Cancel);
    else if ( what == "cancel-cool" ) choose(cool(), QColor(value), QDialogButtonBox::Cancel);
    else if ( what == "intensity" ) intensity()->setValue(value.toDouble());
    else press(qPrintable(what)); // Reset, OK or Cancel
  }
};

void say(const char *name, const QString& value) { printf("LIGHT %s: %s\n", name, qPrintable(value)); }
QString numbers(double a, double b, double c) { return QString("%1 %2 %3").arg(a, 0, 'f', 6).arg(b, 0, 'f', 6).arg(c, 0, 'f', 6); }

// Starts the program, with the model of the command line if there is one. Does
// the steps in Preferences. Then says what the light is in the view, in Preferences
// and on the model, and keeps a picture.
int startOnce(int argc, char **argv) {
  TopMod app(argc, argv);
  MainWindow *window = app.getMainWindow();
  GLWidget *view = window->getActive();
  DLFLObject& mesh = Mesh::of(window);
  int result = 1;
  QTimer::singleShot(0, window, [&]() {
    const bool opens = app.arguments().size() > 1;
    if ( !QTest::qWaitFor([&]() { return view->isValid() && (!opens || mesh.num_faces() > 0); }, 60000) ) qFatal("the program doesn't start");
    if ( !opens ) window->loadCube();
    view->setFixedSize(600, 300);
    if ( !QTest::qWaitFor([&]() { return view->size() == QSize(600, 300); }, 10000) ) qFatal("the view doesn't get its size");

    const Page page = { window->findChild<TopModPreferences*>() };
    const QStringList steps = qEnvironmentVariable("TOPMOD_LIGHT_STEPS").split(' ', Qt::SkipEmptyParts);
    if ( !steps.isEmpty() ) {
      QTimer::singleShot(100, page.preferences, [&]() { for ( const QString& s : steps ) page.step(s); });
      page.preferences->display(); // until the last step closes it
    }

    const PointLight& light = ViewLight::of(view);
    say("position", numbers(light.position[0], light.position[1], light.position[2]));
    say("warm", numbers(light.warmcolor.r, light.warmcolor.g, light.warmcolor.b));
    say("cool", numbers(light.coolcolor.r, light.coolcolor.g, light.coolcolor.b));
    say("intensity", QString::number(light.intensity, 'f', 6));
    say("page warm", page.warm()->color().name());
    say("page cool", page.cool()->color().name());
    say("page intensity", QString::number(page.intensity()->value(), 'f', 1));
    const QImage picture = view->grabFramebuffer();
    if ( !picture.save(qEnvironmentVariable("TOPMOD_LIGHT_PICTURE")) ) qFatal("can't keep the picture");
    // The model as it was drawn, and as this light makes it
    const std::vector<RGBColor> drawn = cornerColors(mesh);
    PointLight same(light);
    computeLighting(&mesh, NULL, &same);
    const std::vector<RGBColor> right = cornerColors(mesh);
    double worst = 0;
    for ( size_t i = 0; i < drawn.size(); i++ )
      worst = std::max({ worst, std::abs(drawn[i].r - right[i].r), std::abs(drawn[i].g - right[i].g), std::abs(drawn[i].b - right[i].b) });
    say("corners", QString::number(drawn.size()));
    say("corners differ by", QString::number(worst, 'f', 6));
    fflush(stdout);
    window->setModified(false);
    if ( qEnvironmentVariableIsSet("TOPMOD_LIGHT_CLOSE") ) window->close();
    result = 0;
    app.quit();
  });
  app.exec();
  return result;
}

} // namespace

// ---- The tests ----

class LightTests : public QObject {
  Q_OBJECT

  struct Light {
    QColor warm, cool;
    double intensity;
  };
  // Warm (1, 1, 0.6), cool (0.2, 0.2, 0.4): written out, not taken from the program
  const Light usual = { QColor(255, 255, 153), QColor(51, 51, 102), 2.0 };
  const Light own = { QColor(230, 40, 60), QColor(10, 90, 140), 1.3 };
  const QColor oldWarm = QColor(255, 250, 226), oldCool = QColor(27, 26, 23);

  using Said = QMap<QString, QString>;
  struct Start {
    QProcess program;
    QString picture;
    Said said;
    QByteArray all;
  };

  // Not finished yet, so that two can run beside each other
  static void start(Start& s, const QString& settings, const QString& model = QString(), const QString& steps = QString(), bool close = false, const QStringList& options = {}) {
    static int n = 0;
    s.picture = settings + QString("/picture%1.png").arg(++n);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("TOPMOD_LIGHT_START", settings);
    environment.insert("TOPMOD_LIGHT_STEPS", steps);
    environment.insert("TOPMOD_LIGHT_PICTURE", s.picture);
    if ( close ) environment.insert("TOPMOD_LIGHT_CLOSE", "1");
    s.program.setProcessEnvironment(environment);
    s.program.setProcessChannelMode(QProcess::MergedChannels);
    s.program.start(QCoreApplication::applicationFilePath(), options + (model.isEmpty() ? QStringList() : QStringList(model)));
  }
  static void finish(Start& s) {
    QVERIFY2(s.program.waitForFinished(120000), qPrintable(s.program.errorString()));
    const QByteArray all = s.all = s.program.readAll();
    QVERIFY2(s.program.exitStatus() == QProcess::NormalExit && s.program.exitCode() == 0, all.constData());
    for ( const QString& line : QString::fromUtf8(all).split('\n') )
      if ( line.startsWith("LIGHT ") ) s.said[line.mid(6).section(": ", 0, 0)] = line.section(": ", 1).trimmed();
  }

  static QString numbersOf(const QColor& c) { return numbers(c.red()/255.0, c.green()/255.0, c.blue()/255.0); }
  // The view, the page of Preferences and the model all have this light
  static void hasLight(const Said& said, const Light& light) {
    QCOMPARE(said["position"], numbers(50, 25, 0));
    QCOMPARE(said["warm"], numbersOf(light.warm));
    QCOMPARE(said["cool"], numbersOf(light.cool));
    QCOMPARE(said["intensity"], QString::number(light.intensity, 'f', 6));
    QCOMPARE(said["page warm"], light.warm.name());
    QCOMPARE(said["page cool"], light.cool.name());
    QCOMPARE(said["page intensity"], QString::number(light.intensity, 'f', 1));
    QVERIFY(said["corners"].toInt() >= 24);
    QCOMPARE(said["corners differ by"], QString("0.000000"));
  }
  static void write(const QString& folder, const QVariant& warm, const QVariant& cool, const QVariant& intensity) {
    QSettings settings(folder + "/TopMod27.ini", QSettings::IniFormat);
    if ( warm.isValid() ) settings.setValue("Colors/WarmLightColor", warm);
    if ( cool.isValid() ) settings.setValue("Colors/CoolLightColor", cool);
    if ( intensity.isValid() ) settings.setValue("Colors/LightIntensity", intensity);
  }
  static QString stepsFor(const Light& l) { return QString("warm=%1 cool=%2 intensity=%3").arg(l.warm.name(), l.cool.name()).arg(l.intensity); }

private slots:
  void startsWith_data() {
    QTest::addColumn<QVariant>("warm");
    QTest::addColumn<QVariant>("cool");
    QTest::addColumn<QVariant>("intensity");
    QTest::addColumn<QColor>("warmLight");
    QTest::addColumn<QColor>("coolLight");
    QTest::addColumn<double>("lightIntensity");
    const QVariant none;
    QTest::newRow("nothing saved") << none << none << none << usual.warm << usual.cool << 2.0;
    QTest::newRow("the old defaults") << QVariant(oldWarm) << QVariant(oldCool) << QVariant(2.0) << usual.warm << usual.cool << 2.0;
    QTest::newRow("the new defaults") << QVariant(usual.warm) << QVariant(usual.cool) << QVariant(2.0) << usual.warm << usual.cool << 2.0;
    QTest::newRow("own warm color") << QVariant(own.warm) << QVariant(oldCool) << QVariant(2.0) << own.warm << usual.cool << 2.0;
    QTest::newRow("own cool color") << QVariant(oldWarm) << QVariant(own.cool) << QVariant(2.0) << usual.warm << own.cool << 2.0;
    QTest::newRow("almost the old defaults") << QVariant(QColor(255, 250, 225)) << QVariant(QColor(27, 26, 24)) << none << QColor(255, 250, 225) << QColor(27, 26, 24) << 2.0;
    // Each old default is one only for its own color
    QTest::newRow("the old defaults, swapped") << QVariant(oldCool) << QVariant(oldWarm) << none << oldCool << oldWarm << 2.0;
    QTest::newRow("own intensity") << none << none << QVariant(3.7) << usual.warm << usual.cool << 3.7;
    QTest::newRow("no light") << none << none << QVariant(0.0) << usual.warm << usual.cool << 0.0;
    QTest::newRow("all three") << QVariant(own.warm) << QVariant(own.cool) << QVariant(own.intensity) << own.warm << own.cool << own.intensity;
    QTest::newRow("unreadable") << QVariant(QColor()) << QVariant("?") << QVariant("?") << usual.warm << usual.cool << 2.0;
    QTest::newRow("too much light") << none << none << QVariant(99.0) << usual.warm << usual.cool << 10.0;
  }
  // Once with a model that is opened later, and once with a file that is opened at the start
  void startsWith() {
    QFETCH(QVariant, warm);
    QFETCH(QVariant, cool);
    QFETCH(QVariant, intensity);
    QFETCH(QColor, warmLight);
    QFETCH(QColor, coolLight);
    QFETCH(double, lightIntensity);
    QTemporaryDir folders[2];
    Start starts[2];
    for ( int i = 0; i < 2; i++ ) {
      write(folders[i].path(), warm, cool, intensity);
      start(starts[i], folders[i].path(), i ? QString(TOPMOD_MODELS) + "/cube.obj" : QString());
    }
    for ( Start& s : starts ) { finish(s); if ( QTest::currentTestFailed() ) return; }
    for ( Start& s : starts ) { hasLight(s.said, { warmLight, coolLight, lightIntensity }); if ( QTest::currentTestFailed() ) return; }
  }

  // It says so, and starts as usual, with the model
  void unknownOption() {
    QTemporaryDir folder;
    Start s;
    start(s, folder.path(), QString(TOPMOD_MODELS) + "/cube.obj", QString(), false, { "--qhri", "-psn_0_12345" });
    finish(s);
    if ( QTest::currentTestFailed() ) return;
    QVERIFY2(s.all.contains("doesn't know the option --qhri and starts without it"), s.all.constData());
    QCOMPARE(s.all.count("doesn't know the option"), 1);
    hasLight(s.said, usual);
  }

  void keepsTheChoice_data() {
    QTest::addColumn<bool>("close");
    QTest::newRow("OK") << false;
    QTest::newRow("OK, and the window closed") << true;
  }
  // What is chosen shows at once, and the next start has it, with the same picture
  void keepsTheChoice() {
    QFETCH(bool, close);
    QTemporaryDir folder;
    Start first, next, untouched;
    start(untouched, folder.path());
    finish(untouched);
    if ( QTest::currentTestFailed() ) return;
    start(first, folder.path(), QString(), stepsFor(own) + " OK", close);
    finish(first);
    if ( QTest::currentTestFailed() ) return;
    hasLight(first.said, own);
    if ( QTest::currentTestFailed() ) return;
    start(next, folder.path());
    finish(next);
    if ( QTest::currentTestFailed() ) return;
    hasLight(next.said, own);
    if ( QTest::currentTestFailed() ) return;
    QVERIFY(!QImage(next.picture).isNull());
    QCOMPARE(QImage(next.picture), QImage(first.picture));
    QVERIFY(QImage(next.picture) != QImage(untouched.picture));
  }

  // Cancel in the color window
  void cancelKeepsTheColor() {
    QTemporaryDir folder;
    write(folder.path(), own.warm, own.cool, own.intensity);
    Start first, next;
    start(first, folder.path(), QString(), "cancel-warm=#00ff00 cancel-cool=#00ff00 OK");
    finish(first);
    if ( QTest::currentTestFailed() ) return;
    hasLight(first.said, own);
    if ( QTest::currentTestFailed() ) return;
    start(next, folder.path());
    finish(next);
    if ( QTest::currentTestFailed() ) return;
    hasLight(next.said, own);
  }

  void restoresTheDefaults_data() {
    QTest::addColumn<bool>("saved");
    QTest::newRow("of a saved light") << true;
    QTest::newRow("of a light just chosen") << false;
  }
  // The button Reset: in Preferences, in the view and at the next start
  void restoresTheDefaults() {
    QFETCH(bool, saved);
    QTemporaryDir folder;
    if ( saved ) write(folder.path(), own.warm, own.cool, own.intensity);
    Start first, next;
    start(first, folder.path(), QString(), (saved ? QString() : stepsFor(own)) + " Reset OK");
    finish(first);
    if ( QTest::currentTestFailed() ) return;
    hasLight(first.said, usual);
    if ( QTest::currentTestFailed() ) return;
    start(next, folder.path());
    finish(next);
    if ( QTest::currentTestFailed() ) return;
    hasLight(next.said, usual);
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  const QString start = qEnvironmentVariable("TOPMOD_LIGHT_START");
  if ( start.isEmpty() ) {
    QCoreApplication app(argc, argv);
    LightTests tests;
    return QTest::qExec(&tests, argc, argv);
  }
  // As in main.cc of the program
  wantDrawing();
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

#include "light_tests.moc"
