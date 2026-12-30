// The Remeshing menu: its entries and their names, what each of them makes, and
// the keys that a user gave them under the names they had before.
//
// The checks of the keys start the program as main.cc does, in a process of its own:
// this same file, with TOPMOD_KEYS_START=<folder of the settings>.

#include <QtTest>
#include <QtWidgets>
#include <QtXml>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

#include "CommandCompleter.hh"
#include "MainWindow.hh"
#include "TopMod.hh"
#include "drawing_choice.hh"
#include "mesh_check.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

namespace {

class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
  int scheme() const { return remeshingscheme; }
};

// It isn't a child of the window
RemeshingMode *remeshingMode() {
  for ( QWidget *w : QApplication::allWidgets() )
    if ( RemeshingMode *r = qobject_cast<RemeshingMode*>(w) ) return r;
  qFatal("no RemeshingMode");
  return nullptr;
}

using Count = std::map<int, int>; // how many there are of each number

// Of a model: the faces by their number of sides, the vertices by their number of edges
struct Made {
  Count faces, vertices;
  int edges = 0;
};

Made countedIn(DLFLObject& mesh) {
  Made m;
  m.edges = int(mesh.num_edges());
  for ( auto f = mesh.beginFace(); f != mesh.endFace(); ++f ) m.faces[int((*f)->size())]++;
  for ( auto v = mesh.beginVertex(); v != mesh.endVertex(); ++v ) m.vertices[int((*v)->valence())]++;
  return m;
}

QByteArray text(const Count& c) {
  QStringList l;
  for ( const auto& p : c ) l << QString("%1x%2").arg(p.second).arg(p.first);
  return l.join(' ').toLatin1();
}

Count operator+(Count a, const Count& b) { for ( const auto& p : b ) a[p.first] += p.second; return a; }
Count twiceTheSides(const Count& c) { Count r; for ( const auto& p : c ) r[2*p.first] += p.second; return r; }
Count only(int sides, int count) { return { { sides, count } }; }

// The faces of the result, from the model before: its faces, vertices and edges.
// A face with n sides has n corners, which makes two for each edge.
using Rule = std::function<Count(const Made&)>;

const Rule aFaceForEachVertex = [](const Made& m) { return m.vertices; };
Rule each(int sides, int forEachEdge) { return [=](const Made& m) { return only(sides, forEachEdge*m.edges); }; }
Rule keepsFacesWith(int sides, int forEachEdge) { return [=](const Made& m) { return m.faces + only(sides, forEachEdge*m.edges); }; }
Count dooSabin(const Made& m) { return m.faces + only(4, m.edges) + m.vertices; }

struct Entry {
  const char *group;
  const char *name;
  int scheme; // -1: not a scheme
  Rule faces;
  int edgesAtEach; // vertex; 0: not the same at each
};

// Every operation that the menu had before is here once
const QList<Entry>& entries() {
  static const QList<Entry> all = {
    { "", "Dual", MainWindow::Dual, aFaceForEachVertex, 0 },

    { "Smooth", "Catmull-Clark", MainWindow::CatmullClark, each(4, 2), 0 },
    { "Smooth", "Loop", MainWindow::Loop, keepsFacesWith(3, 2), 0 },
    { "Smooth", "Doo-Sabin", MainWindow::DooSabin, dooSabin, 4 },
    { "Smooth", "Corner Cutting", MainWindow::CornerCutting, dooSabin, 4 },

    { "Make All Triangles", "Root-3", MainWindow::Root3, each(3, 2), 0 },
    { "Make All Triangles", "Triangulate", MainWindow::Triangulate, [](const Made& m) {
        int triangles = 0;
        for ( const auto& p : m.faces ) triangles += p.first == 3 ? p.second : p.first*p.second;
        return only(3, triangles); }, 0 },
    { "Make All Triangles", "Dual Vertex Truncation", MainWindow::DualVertexTrunc, each(3, 2), 0 },
    { "Make All Triangles", "Stellate", MainWindow::GlobalStellate, each(3, 2), 0 },
    { "Make All Triangles", "Double Stellate", MainWindow::Star, each(3, 6), 0 },
    { "Make All Triangles", "12.6.4", MainWindow::Generic1264, each(3, 4), 0 },
    { "Make All Triangles", "Fractal", MainWindow::Fractal, each(3, 4), 0 },

    { "Make All Quads", "Linear Vertex Insertion", MainWindow::LinearVertexInsertion, each(4, 2), 0 },
    { "Make All Quads", "Stellate with Edge Removal", MainWindow::ModifiedStellate, each(4, 1), 0 },
    { "Make All Quads", "Double Stellate (Quads)", MainWindow::ModifiedDoubleStellate, each(4, 3), 0 },

    { "Make All Pentagons", "Pentagonalization", MainWindow::Pentagonal, each(5, 2), 0 },
    { "Make All Pentagons", "Cubic Pentagonalization", MainWindow::CubicPentagonal, each(5, 2), 0 },

    { "Refine, Keep Face Type", "Loop Style", MainWindow::LoopStyle, keepsFacesWith(3, 2), 0 },
    { "Refine, Keep Face Type", "Loop Style with Twist", MainWindow::DualHexagonPreserving, keepsFacesWith(3, 2), 0 },
    { "Refine, Keep Face Type", "-", 0, {}, 0 },
    { "Refine, Keep Face Type", "Checkerboard", MainWindow::CheckerBoard, keepsFacesWith(4, 4), 0 },
    { "Refine, Keep Face Type", "Dual Checkerboard", MainWindow::DualCheckerBoard, keepsFacesWith(4, 4), 0 },
    { "Refine, Keep Face Type", "-", 0, {}, 0 },
    { "Refine, Keep Face Type", "Pentagon Preserving", MainWindow::PentagonPreserving, keepsFacesWith(5, 2), 0 },
    { "Refine, Keep Face Type", "-", 0, {}, 0 },
    { "Refine, Keep Face Type", "Dual Loop Style", MainWindow::Root4, keepsFacesWith(6, 1), 0 },
    // Not under "Same Edges at Every Vertex": on the octahedron the old vertices keep 4
    { "Refine, Keep Face Type", "Dual Loop", MainWindow::DualLoop, keepsFacesWith(6, 1), 0 },

    { "Same Edges at Every Vertex", "Honeycomb", MainWindow::Honeycomb, [](const Made& m) { return m.faces + twiceTheSides(m.vertices); }, 3 },
    { "Same Edges at Every Vertex", "Vertex Truncation", MainWindow::VertexTrunc, [](const Made& m) { return twiceTheSides(m.faces) + m.vertices; }, 3 },
    { "Same Edges at Every Vertex", "Dual 12.6.4", MainWindow::DualGeneric1264,
      [](const Made& m) { return twiceTheSides(m.faces) + twiceTheSides(m.vertices) + only(4, m.edges); }, 3 },
    { "Same Edges at Every Vertex", "-", 0, {}, 0 },
    { "Same Edges at Every Vertex", "Modified Corner Cutting", MainWindow::ModifiedCornerCutting, dooSabin, 4 },
    { "Same Edges at Every Vertex", "Simplest", MainWindow::Simplest, [](const Made& m) { return m.faces + m.vertices; }, 4 },
    { "Same Edges at Every Vertex", "-", 0, {}, 0 },
    { "Same Edges at Every Vertex", "Dual Pentagonalization", MainWindow::DualPentagonal,
      [](const Made& m) { return m.faces + m.vertices + only(3, 2*m.edges); }, 5 },

    { "Special", "Dome", MainWindow::Dome, [](const Made& m) {
        Count c = only(4, 56*m.edges);
        for ( const auto& p : m.faces ) c[4*p.first] += p.second;
        return c; }, 0 },
    { "Special", "Doo-Sabin BC", MainWindow::DooSabinBC, [](const Made& m) { return twiceTheSides(m.faces) + m.vertices + only(4, 2*m.edges); }, 0 },
    { "Special", "Doo-Sabin BC New", MainWindow::DooSabinBCNew, [](const Made& m) { return twiceTheSides(m.faces) + only(5, 2*m.edges); }, 0 },
    { "Special", "Dual Pentagon Preserving", MainWindow::DualPentagonPreserving,
      [](const Made& m) { return m.faces + only(3, 2*m.edges) + only(4, m.edges); }, 0 },
    { "Special", "Subdivide Face", -1, {}, 0 },

    { "", "-", 0, {}, 0 },
    { "", "Perform Remeshing", -1, {}, 0 },
  };
  return all;
}

Vector3d normalOf(DLFLFacePtr f) {
  Vector3d n(0, 0, 0);
  DLFLFaceVertexPtr c = f->front();
  do {
    n += c->getVertexCoords() % c->next()->getVertexCoords();
    c = c->next();
  } while ( c != f->front() );
  return n/std::sqrt(n*n);
}

// The largest angle, in degrees, by which the surface turns at an edge
double sharpest(DLFLObject& mesh) {
  double worst = 0;
  for ( auto e = mesh.beginEdge(); e != mesh.endEdge(); ++e ) {
    DLFLFacePtr a, b;
    (*e)->getFacePointers(a, b);
    worst = std::max(worst, std::acos(std::clamp(double(normalOf(a)*normalOf(b)), -1.0, 1.0))*180/M_PI);
  }
  return worst;
}

double volumeOf(DLFLObject& mesh) {
  double six = 0;
  for ( auto f = mesh.beginFace(); f != mesh.endFace(); ++f ) {
    const Vector3d p = (*f)->front()->getVertexCoords();
    for ( DLFLFaceVertexPtr c = (*f)->front()->next(); c->next() != (*f)->front(); c = c->next() )
      six += p*(c->getVertexCoords() % c->next()->getVertexCoords());
  }
  return std::abs(six)/6;
}

std::vector<Vector3d> placesOf(DLFLObject& mesh) {
  std::vector<Vector3d> places;
  for ( auto v = mesh.beginVertex(); v != mesh.endVertex(); ++v ) places.push_back((*v)->coords);
  return places;
}

bool has(const std::vector<Vector3d>& places, const Vector3d& p) {
  return std::any_of(places.begin(), places.end(), [&](const Vector3d& q) { return (p - q)*(p - q) < 1e-10; });
}

// ---- In the program that is started ----

void say(const QString& name, const QString& value) {
  printf("KEYS %s\n", QJsonDocument(QJsonArray{ name, value }).toJson(QJsonDocument::Compact).constData());
}

// Starts the program and says which entry has which key, and what the user is told
int startOnce(int argc, char **argv) {
  TopMod app(argc, argv);
  MainWindow *window = app.getMainWindow();
  int result = 1;
  const auto look = [&]() {
    QList<QAction*> actions = remeshingMode()->findChildren<QAction*>();
    for ( QAction *a : window->findChildren<QAction*>(Qt::FindDirectChildrenOnly) )
      if ( a->text() == "Perform Remeshing" || a->text() == "Dome Extrusion" ) actions << a;
    for ( QAction *a : actions ) say(a->text(), a->shortcut().toString(QKeySequence::PortableText));
    int boxes = 0;
    for ( QMessageBox *box : window->findChildren<QMessageBox*>() ) {
      if ( !box->isVisible() ) continue;
      boxes++;
      say("told", box->text());
      say("waits for the answer", box->isModal() ? "yes" : "no");
      const QString picture = qEnvironmentVariable("TOPMOD_KEYS_PICTURE");
      if ( !picture.isEmpty() ) box->grab().save(picture);
      box->button(QMessageBox::Ok)->click();
    }
    say("boxes", QString::number(boxes));
    fflush(stdout);
    result = 0;
    app.quit();
  };
  // The program tells it with a timer of 0 ms. This one starts after that, or both would
  // be due together when the first picture takes long, in any order.
  QTimer::singleShot(0, window, [&]() { QTimer::singleShot(300, window, look); });
  app.exec();
  return result;
}

} // namespace

// ---- The tests ----

class RemeshingTests : public QObject {
  Q_OBJECT

  Window *window;
  RemeshingMode *mode;

  // Found when the program is in English
  QMenu *remeshing = nullptr;
  QMenu *menu() {
    for ( QAction *a : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( !remeshing && a->menu() && a->text().remove('&') == "Remeshing" ) remeshing = a->menu();
    if ( !remeshing ) qFatal("no menu Remeshing");
    return remeshing;
  }

  // The entries of the menu, in its order, without the lines between them
  QList<QAction*> actionsOf(QMenu *in) {
    QList<QAction*> all;
    for ( QAction *a : in->actions() )
      if ( a->menu() ) all << actionsOf(a->menu());
      else if ( !a->isSeparator() ) all << a;
    return all;
  }
  QAction *entry(const QString& name) {
    for ( QAction *a : actionsOf(menu()) ) if ( a->text() == name ) return a;
    qFatal("no entry %s", qPrintable(name));
    return nullptr;
  }

  void open(const QString& model) {
    window->setModified(false);
    QVERIFY(window->openFile(QString(TOPMOD_MODELS) + "/" + model));
    QVERIFY(window->mesh().num_faces() > 0);
  }
  // As a user does: the entry, and then Perform Remeshing
  void perform(const QString& name) {
    entry(name)->trigger();
    entry("Perform Remeshing")->trigger();
    const std::vector<std::string> wrong = meshcheck::problems(window->mesh());
    QVERIFY2(wrong.empty(), wrong.empty() ? "" : wrong.front().c_str());
  }

  // The number to the right of a text in the options of an entry
  QDoubleSpinBox *option(const QString& name, const QString& text) {
    entry(name)->trigger();
    for ( QWidget *page : QApplication::allWidgets() ) {
      if ( page->windowTitle() != name || !page->layout() ) continue;
      QGridLayout *grid = qobject_cast<QGridLayout*>(page->layout());
      for ( QLabel *label : page->findChildren<QLabel*>() )
        if ( grid && label->text() == text ) {
          int row, column, rows, columns;
          grid->getItemPosition(grid->indexOf(label), &row, &column, &rows, &columns);
          return qobject_cast<QDoubleSpinBox*>(grid->itemAtPosition(row, column + 1)->widget());
        }
    }
    qFatal("%s has no option %s", qPrintable(name), qPrintable(text));
    return nullptr;
  }

private slots:
  void initTestCase() {
    window = new Window;
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    mode = remeshingMode();
  }
  void cleanupTestCase() { window->setModified(false); delete window; QDir(keysFolder()).removeRecursively(); }

  // --- The menu

  void menuIs() {
    QStringList is, wanted;
    const std::function<void(QMenu*, const QString&)> walk = [&](QMenu *in, const QString& group) {
      for ( QAction *a : in->actions() )
        if ( a->menu() ) walk(a->menu(), a->text());
        else is << group + ": " + (a->isSeparator() ? QString("-") : a->text());
    };
    walk(menu(), QString());
    for ( const Entry& e : entries() ) wanted << QString("%1: %2").arg(e.group, e.name);
    // Before Perform Remeshing there is a line only if there was one
    if ( !is.contains(": -") ) wanted.removeAll(": -");
    QCOMPARE(is.join('\n'), wanted.join('\n'));
  }

  void everyNameOnce() {
    for ( bool french : { false, true } ) {
      if ( french ) { window->setLanguageFrench(); window->retranslateUi(); }
      const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); window->retranslateUi(); });
      QCOMPARE(menu()->title(), QString(french ? "Remaillage" : "Remeshing"));
      QStringList names;
      for ( QAction *a : actionsOf(menu()) ) names << a->text().remove('&').toLower();
      QCOMPARE(names.size(), 36);
      QStringList twice = names;
      for ( const QString& name : QSet<QString>(names.begin(), names.end()) ) twice.removeOne(name);
      QVERIFY2(twice.isEmpty(), qPrintable(twice.join(", ")));
    }
  }

  // Each scheme that the program knows can be chosen. Two of them are the same operation.
  void everySchemeIsThere() {
    QSet<int> chosen;
    int schemes = 0;
    for ( const Entry& e : entries() ) {
      if ( !e.faces ) continue;
      entry(e.name)->trigger();
      QCOMPARE(window->scheme(), e.scheme);
      chosen << e.scheme;
      schemes++;
    }
    QCOMPARE(schemes, 34);
    QCOMPARE(chosen.size(), 34);
    entry("Subdivide Face")->trigger();
    QCOMPARE(window->getMode(), MainWindow::SubdivideFace);
  }

  void toolbarHasTheOrderOfTheMenu() {
    QToolBar *bar = nullptr;
    for ( QToolBar *b : window->findChildren<QToolBar*>() ) if ( b->windowTitle() == "Remeshing Tools" ) bar = b;
    QVERIFY(bar);
    QStringList names, wanted;
    for ( QAction *a : bar->actions() ) if ( !a->isSeparator() ) names << a->text();
    for ( QAction *a : actionsOf(menu()) ) wanted << a->text();
    if ( !names.contains("Perform Remeshing") ) wanted.removeAll("Perform Remeshing");
    QCOMPARE(names.join('\n'), wanted.join('\n'));
  }

  // The view and the options have the name in the menu, also after a change of language
  void sameNameEverywhere() {
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); window->retranslateUi(); });
    for ( bool french : { false, true } ) {
      if ( french ) {
        entry("Double Stellate")->trigger();
        window->setLanguageFrench();
        window->retranslateUi();
        QCOMPARE(window->getActive()->remeshingSchemeString(), QString("Pointe Double"));
      }
      for ( QAction *a : actionsOf(menu()) ) {
        if ( a->parent() != mode ) continue;
        a->trigger();
        if ( window->getMode() == MainWindow::SubdivideFace ) { window->setMode(MainWindow::NormalMode); continue; }
        QCOMPARE(window->getActive()->remeshingSchemeString(), a->text());
        QStringList titles;
        for ( QDockWidget *d : window->findChildren<QDockWidget*>() ) titles << d->windowTitle();
        QVERIFY2(!titles.filter(QRegularExpression(" - " + QRegularExpression::escape(a->text()) + "$")).isEmpty(), qPrintable(a->text() + ": " + titles.join(", ")));
      }
    }
    // Not in the menu, but scripts and tests have used it: the operation of Dual Loop Style
    window->setLanguageEnglish();
    window->retranslateUi();
    window->setRemeshingScheme(MainWindow::HexagonPreserving);
    QCOMPARE(window->getActive()->remeshingSchemeString(), QString("Dual Loop Style"));
  }

  // --- The tips

  void tipsSayWhatItMakes() {
    QSet<QString> tips;
    QMap<QAction*, QString> english;
    for ( const Entry& e : entries() ) {
      QAction *a = e.name == QString("-") ? nullptr : entry(e.name);
      if ( !a || a->parent() != mode ) continue;
      const QString tip = a->statusTip();
      QVERIFY2(tip.size() > 20 && tip.endsWith('.') && !tip.contains(" Mode"), qPrintable(tip));
      QCOMPARE(a->toolTip(), a->text() + ": " + tip);
      QVERIFY2(!tips.contains(tip), qPrintable(tip));
      tips << tip;
      english[a] = tip;
      // What a group promises is what the tip begins with
      const QString group = e.group;
      if ( group.startsWith("Make All ") ) QVERIFY2(tip.startsWith("Only " + group.mid(9).toLower() + ":"), qPrintable(tip));
      if ( group.startsWith("Same Edges") ) QVERIFY2(tip.startsWith(QString("%1 edges at every vertex.").arg(e.edgesAtEach)), qPrintable(tip));
      if ( group == "Smooth" ) QVERIFY2(tip.startsWith("Rounds the model"), qPrintable(tip));
    }
    QCOMPARE(tips.size(), 35);
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); window->retranslateUi(); });
    window->setLanguageFrench();
    window->retranslateUi();
    for ( auto it = english.begin(); it != english.end(); ++it )
      QVERIFY2(it.key()->statusTip() != it.value() && it.key()->toolTip().startsWith(it.key()->text() + " : "), qPrintable(it.value()));
  }

  void quickCommandsFindTheNames() {
#ifdef QCOMPLETER
    CommandCompleter *commands = window->findChild<CommandCompleter*>();
    QVERIFY(commands);
    QCompleter *completer = commands->findChild<QCompleter*>();
    QVERIFY(completer);
    QStringList names;
    for ( QAction *a : mode->findChildren<QAction*>() ) names << a->text();
    QCOMPARE(names.size(), 35);
    names << "Catmull" << "loop s" << "doo-sabin bc n" << "Dual Loop S";
    for ( const QString& name : names ) {
      completer->setCompletionPrefix(name);
      QStringList found;
      for ( int i = 0; completer->setCurrentRow(i); i++ ) found << completer->currentCompletion();
      QVERIFY2(!found.filter(QRegularExpression("^" + QRegularExpression::escape(name) + ".*: ", QRegularExpression::CaseInsensitiveOption)).isEmpty(),
               qPrintable(name + ": " + found.join(" | ")));
    }
    completer->setCompletionPrefix("Catmull");
    QCOMPARE(completer->completionCount(), 1);
    QVERIFY(completer->currentCompletion().startsWith("Catmull-Clark: "));
#else
    QSKIP("built without the quick commands");
#endif
  }

  // --- What each entry makes

  void makes_data() {
    QTest::addColumn<int>("which");
    QTest::addColumn<QString>("model");
    // The first four have 3 edges at every vertex; the octahedron has 4
    for ( const char *model : { "cube", "tetrahedron", "dodecahedron", "soccerball", "octahedron" } )
      for ( int i = 0; i < entries().size(); i++ )
        if ( entries()[i].faces )
          QTest::newRow(qPrintable(QString("%1, %2").arg(entries()[i].name, model))) << i << QString("%1.obj").arg(model);
  }
  void makes() {
    QFETCH(int, which);
    QFETCH(QString, model);
    const Entry& e = entries()[which];
    open(model);
    if ( QTest::currentTestFailed() ) return;
    const Made before = countedIn(window->mesh());
    perform(e.name);
    if ( QTest::currentTestFailed() ) return;
    const Made after = countedIn(window->mesh());
    QCOMPARE(text(after.faces), text(e.faces(before)));
    if ( e.edgesAtEach )
      QVERIFY2(after.vertices.size() == 1 && after.vertices.begin()->first == e.edgesAtEach, text(after.vertices).constData());
    if ( e.scheme == MainWindow::Dual ) QCOMPARE(text(after.vertices), text(before.faces));
    const QMap<QString, int> all = { { "Make All Triangles", 3 }, { "Make All Quads", 4 }, { "Make All Pentagons", 5 } };
    if ( all.contains(e.group) )
      QVERIFY2(after.faces.size() == 1 && after.faces.begin()->first == all[e.group], text(after.faces).constData());
  }

  void refines_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("sides");
    int sides = 3;
    const QMap<int, QStringList> models = { { 3, { "tetrahedron.obj", "octahedron.obj" } }, { 4, { "cube.obj" } }, { 5, { "dodecahedron.obj" } }, { 6, { "donuthexa1.obj" } } };
    for ( const Entry& e : entries() ) {
      if ( !QString(e.group).startsWith("Refine") ) continue;
      if ( !e.faces ) { sides++; continue; }
      for ( const QString& model : models[sides] )
        QTest::newRow(qPrintable(QString("%1, %2").arg(e.name, model))) << QString(e.name) << model << sides;
    }
  }
  // A model that has only this kind of face gets more of them, and no others
  void refines() {
    QFETCH(QString, name);
    QFETCH(QString, model);
    QFETCH(int, sides);
    open(model);
    if ( QTest::currentTestFailed() ) return;
    const Made before = countedIn(window->mesh());
    QVERIFY2(before.faces.size() == 1 && before.faces.begin()->first == sides, text(before.faces).constData());
    perform(name);
    if ( QTest::currentTestFailed() ) return;
    const Made after = countedIn(window->mesh());
    QVERIFY2(after.faces.size() == 1 && after.faces.begin()->first == sides, text(after.faces).constData());
    QVERIFY(after.faces.begin()->second > before.faces.begin()->second);
  }

  void rounds_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("rounds");
    for ( const Entry& e : entries() )
      if ( e.group == QString("Smooth") ) QTest::newRow(e.name) << QString(e.name) << true;
    QTest::newRow("Cubic Pentagonalization") << "Cubic Pentagonalization" << true;
    QTest::newRow("Dual Loop") << "Dual Loop" << true;
    // These keep the shape of the cube
    for ( const char *name : { "Linear Vertex Insertion", "Pentagonalization", "Loop Style" } ) QTest::newRow(name) << name << false;
  }
  // The edges of the cube, where the surface turned by 90 degrees
  void rounds() {
    QFETCH(QString, name);
    QFETCH(bool, rounds);
    open("cube.obj");
    if ( QTest::currentTestFailed() ) return;
    const double volume = volumeOf(window->mesh());
    QVERIFY(std::abs(sharpest(window->mesh()) - 90) < 0.01);
    double last = 90;
    for ( int time = 1; time <= 2; time++ ) {
      perform(name);
      if ( QTest::currentTestFailed() ) return;
      const double now = sharpest(window->mesh());
      if ( rounds ) QVERIFY2(now < last - 10, qPrintable(QString("time %1: %2").arg(time).arg(now)));
      else {
        QVERIFY2(std::abs(now - 90) < 0.01, qPrintable(QString::number(now)));
        QVERIFY(std::abs(volumeOf(window->mesh()) - volume) < 1e-6*volume);
      }
      last = now;
    }
  }

  // Dual Vertex Truncation: "those of Root-3, with the old corners where they were"
  void dualVertexTruncationKeepsTheCorners() {
    std::vector<Vector3d> before, after[2];
    for ( int i = 0; i < 2; i++ ) {
      open("cube.obj");
      if ( QTest::currentTestFailed() ) return;
      before = placesOf(window->mesh());
      perform(i ? "Root-3" : "Dual Vertex Truncation");
      if ( QTest::currentTestFailed() ) return;
      after[i] = placesOf(window->mesh());
    }
    QCOMPARE(after[0].size(), after[1].size());
    for ( const Vector3d& p : before ) QVERIFY(has(after[0], p));
    QVERIFY(!has(after[1], before.front()));
  }

  void triangulateLeavesTriangles() {
    open("octahedron.obj");
    if ( QTest::currentTestFailed() ) return;
    const std::vector<Vector3d> before = placesOf(window->mesh());
    perform("Triangulate");
    if ( QTest::currentTestFailed() ) return;
    QCOMPARE(window->mesh().num_faces(), 8u);
    for ( const Vector3d& p : placesOf(window->mesh()) ) QVERIFY(has(before, p));
  }

  void options_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("page");
    QTest::addColumn<QString>("option");
    QTest::addColumn<double>("low");
    QTest::addColumn<double>("high");
    QTest::addColumn<int>("more"); // the volume with the high value: 1 larger, -1 smaller, 0 either
    QTest::newRow("a smaller Alpha cuts off more") << "Corner Cutting" << "Corner Cutting" << "Alpha:" << 0.4 << 0.9 << 1;
    QTest::newRow("a larger Thickness cuts off more") << "Modified Corner Cutting" << "Modified Corner Cutting" << "Thickness:" << 0.1 << 0.4 << -1;
    QTest::newRow("Dual Loop Style has Twist") << "Dual Loop Style" << "Dual Loop Style" << "Twist:" << 0.0 << 0.3 << 0;
    QTest::newRow("Dual Loop Style has Weight") << "Dual Loop Style" << "Dual Loop Style" << "Weight:" << 0.2 << 0.8 << 0;
    QTest::newRow("Loop Style with Twist has Twist") << "Loop Style with Twist" << "Loop Style with Twist" << "Twist:" << 0.0 << 0.3 << 0;
    QTest::newRow("Loop Style with Twist has Weight") << "Loop Style with Twist" << "Loop Style with Twist" << "Weight:" << 0.2 << 0.8 << 0;
    QTest::newRow("12.6.4 has Offset") << "12.6.4" << "12.6.4" << "Offset:" << 0.3 << 0.9 << 0;
    QTest::newRow("Dual 12.6.4 has Offset") << "Dual 12.6.4" << "Dual 12.6.4" << "Offset:" << 0.3 << 0.9 << 0;
  }
  // What the tips say of the options
  void options() {
    QFETCH(QString, name);
    QFETCH(QString, page);
    QFETCH(QString, option);
    QFETCH(double, low);
    QFETCH(double, high);
    QFETCH(int, more);
    QDoubleSpinBox *box = this->option(page, option);
    const double usual = box->value();
    const auto back = qScopeGuard([&]() { box->setValue(usual); });
    double volume[2];
    std::vector<Vector3d> places[2];
    for ( int i = 0; i < 2; i++ ) {
      open("cube.obj");
      if ( QTest::currentTestFailed() ) return;
      box->setValue(i ? high : low);
      QCOMPARE(box->value(), i ? high : low);
      perform(name);
      if ( QTest::currentTestFailed() ) return;
      volume[i] = volumeOf(window->mesh());
      places[i] = placesOf(window->mesh());
    }
    if ( more ) QVERIFY2((volume[1] - volume[0])*more > 0.1, qPrintable(QString("%1 %2").arg(volume[0]).arg(volume[1])));
    else QVERIFY(std::any_of(places[0].begin(), places[0].end(), [&](const Vector3d& p) { return !has(places[1], p); }));
  }

  void oneValueInTwoBoxes_data() {
    QTest::addColumn<QString>("one");
    QTest::addColumn<QString>("other");
    QTest::addColumn<QString>("option");
    QTest::newRow("Offset") << "12.6.4" << "Dual 12.6.4" << "Offset:";
    QTest::newRow("Twist") << "Dual Loop Style" << "Loop Style with Twist" << "Twist:";
    QTest::newRow("Weight") << "Dual Loop Style" << "Loop Style with Twist" << "Weight:";
  }
  // Two operations use the same value: both boxes show it, from the start
  void oneValueInTwoBoxes() {
    QFETCH(QString, one);
    QFETCH(QString, other);
    QFETCH(QString, option);
    QDoubleSpinBox *a = this->option(one, option), *b = this->option(other, option);
    QVERIFY(a != b);
    const double usual = a->value();
    QCOMPARE(b->value(), usual);
    a->setValue(0.42);
    QCOMPARE(b->value(), 0.42);
    b->setValue(usual);
    QCOMPARE(a->value(), usual);
  }
  // What the box shows at the start is what the operation uses
  void offsetIsWhatIsUsed() {
    QDoubleSpinBox *box = option("12.6.4", "Offset:");
    QCOMPARE(box->value(), 0.7);
    std::vector<Vector3d> places[2];
    for ( int i = 0; i < 2; i++ ) {
      open("cube.obj");
      if ( QTest::currentTestFailed() ) return;
      if ( i ) { box->setValue(0.5); box->setValue(0.7); }
      perform("Dual 12.6.4");
      if ( QTest::currentTestFailed() ) return;
      places[i] = placesOf(window->mesh());
    }
    for ( const Vector3d& p : places[0] ) QVERIFY(has(places[1], p));
  }

  // --- The keys that a user gave to the entries, in the file of version 1.1

private:
  using Keys = QMap<QString, QString>; // of an entry
  struct Start {
    Keys keys;
    QStringList told;
  };

  static QString shortcutsFile() {
    // Where the started program has it, in test mode
    return keysFolder() + "/TopMod27/shortcuts_en_us.xml";
  }
  // A folder of this test program alone: the same tests of another build may run now
  static QString keysOwner() { return QString("topmod27-keys-%1").arg(QCoreApplication::applicationPid()); }
  static QString keysFolder() { return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/" + keysOwner(); }
  // As the Preferences of version 1.1 write it: shortcuts-1.1.xml is such a file, without own keys
  static void saveKeys(const Keys& keys, const QString& context = "Remeshing") {
    QFile old(QString(TOPMOD_TEST_DATA) + "/shortcuts-1.1.xml");
    QVERIFY(old.open(QIODevice::ReadOnly | QIODevice::Text));
    QString all = QString::fromUtf8(old.readAll());
    for ( auto it = keys.begin(); it != keys.end(); ++it ) {
      const QString entry = QString("<action context=\"%1\" default=\"\" name=\"%2\"").arg(context, it.key());
      QCOMPARE(all.count(entry + "/>"), 1);
      all.replace(entry + "/>", entry + " shortcut=\"" + it.value() + "\"/>");
    }
    QVERIFY(QDir().mkpath(QFileInfo(shortcutsFile()).path()));
    QFile file(shortcutsFile());
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write(all.toUtf8());
  }
  static void start(Start& s) {
    QTemporaryDir settings;
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("TOPMOD_KEYS_START", settings.path());
    environment.insert("TOPMOD_KEYS_OWNER", keysOwner());
    program.setProcessEnvironment(environment);
    program.setProcessChannelMode(QProcess::MergedChannels);
    program.start(QCoreApplication::applicationFilePath(), QStringList());
    QVERIFY2(program.waitForFinished(120000), qPrintable(program.errorString()));
    const QByteArray all = program.readAll();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0, all.constData());
    QString boxes;
    for ( const QByteArray& line : all.split('\n') ) {
      if ( !line.startsWith("KEYS ") ) continue;
      const QJsonArray said = QJsonDocument::fromJson(line.mid(5)).array();
      const QString name = said[0].toString(), value = said[1].toString();
      if ( name == "told" ) s.told << value;
      else if ( name == "waits for the answer" ) QCOMPARE(value, QString("no"));
      else if ( name == "boxes" ) boxes = value;
      else if ( !value.isEmpty() ) s.keys[name] = value;
    }
    QCOMPARE(boxes, QString::number(s.told.size()));
  }

private slots:
  void keys_data() {
    QTest::addColumn<Keys>("saved");
    QTest::addColumn<Keys>("wanted");       // Perform Remeshing has Ctrl+R if it isn't here
    QTest::addColumn<QStringList>("told");  // the entries, and the key, of which the user is told
    const QStringList nothing;
    QTest::newRow("no own keys") << Keys{} << Keys{} << nothing;
    QTest::newRow("every new name")
      << Keys{ { "Catmull Clark", "Alt+F1" }, { "Loop Subdivision", "Alt+F2" }, { "Doo Sabin", "Alt+F3" }, { "Doo Sabin BC", "Alt+F5" },
               { "Doo Sabin BC New", "Alt+F6" }, { "Loop Style", "Alt+F7" }, { "Loop Style Remeshing", "Alt+F8" }, { "Dual Loop Style", "Alt+F9" },
               { "Dual Loop Subdivision", "Alt+F10" }, { "Double Stellate", "Alt+F11" }, { "Honeycomb", "Alt+F12" } }
      << Keys{ { "Catmull-Clark", "Alt+F1" }, { "Loop", "Alt+F2" }, { "Doo-Sabin", "Alt+F3" }, { "Doo-Sabin BC", "Alt+F5" },
               { "Doo-Sabin BC New", "Alt+F6" }, { "Loop Style with Twist", "Alt+F7" }, { "Loop Style", "Alt+F8" }, { "Dual Loop Style", "Alt+F9" },
               { "Dual Loop", "Alt+F10" }, { "Double Stellate", "Alt+F11" }, { "Honeycomb", "Alt+F12" } } << nothing;
    QTest::newRow("the entry that went away")
      << Keys{ { "Dual Loop Style Remeshing", "Alt+F1" } } << Keys{ { "Dual Loop Style", "Alt+F1" } } << nothing;
    QTest::newRow("both Dual Loop Style, one key")
      << Keys{ { "Dual Loop Style Remeshing", "Alt+F1" }, { "Dual Loop Style", "Alt+F1" } } << Keys{ { "Dual Loop Style", "Alt+F1" } } << nothing;
    QTest::newRow("both Dual Loop Style, two keys")
      << Keys{ { "Dual Loop Style Remeshing", "Alt+F1" }, { "Dual Loop Style", "Alt+F2" } } << Keys{ { "Dual Loop Style", "Alt+F2" } }
      << QStringList{ "\"Dual Loop Style\" and \"Dual Loop Style Remeshing\" are one entry now", "Alt+F2", "Alt+F1" };
    // As Preferences wrote it: Perform Remeshing keeps its key in the file
    QTest::newRow("the usual key of another entry")
      << Keys{ { "Loop Style Remeshing", "Ctrl+R" } } << Keys{ { "Loop Style", "Ctrl+R" }, { "Perform Remeshing", "" } }
      << QStringList{ "both \"Loop Style\" and \"Perform Remeshing\". \"Loop Style\" keeps it", "Ctrl+R" };
    QTest::newRow("one key for two entries")
      << Keys{ { "Loop Style Remeshing", "Alt+F1" }, { "Doo Sabin", "Alt+F1" } } << Keys{ { "Doo-Sabin", "Alt+F1" } }
      << QStringList{ "both \"Doo-Sabin\" and \"Loop Style\". \"Doo-Sabin\" keeps it", "Alt+F1" };
  }
  // At the first start, and at the next one: then nobody is told again, and "Loop Style",
  // which was the name of another entry before, keeps its key.
  void keys() {
    QFETCH(Keys, saved);
    QFETCH(Keys, wanted);
    QFETCH(QStringList, told);
    if ( !wanted.contains("Perform Remeshing") ) wanted["Perform Remeshing"] = "Ctrl+R";
    wanted.removeIf([](Keys::iterator it) { return it.value().isEmpty(); });
    saveKeys(saved);
    if ( QTest::currentTestFailed() ) return;
    const auto away = qScopeGuard([]() { QFile::remove(shortcutsFile()); });
    for ( int time = 1; time <= 3; time++ ) {
      Start s;
      start(s);
      if ( QTest::currentTestFailed() ) return;
      QCOMPARE(s.keys, wanted);
      QCOMPARE(s.told.size(), time == 1 && !told.isEmpty() ? 1 : 0);
      for ( const QString& t : s.told )
        for ( const QString& part : told ) {
          // A Mac shows its own signs for the keys
          const QString shown = part.contains('"') ? part : QKeySequence(part).toString(QKeySequence::NativeText);
          QVERIFY2(t.contains(shown), qPrintable(t));
        }
    }
  }

  // The user's other keys are as they were
  void keepsTheOtherKeys() {
    saveKeys({ { "Catmull Clark", "Alt+F1" } });
    if ( QTest::currentTestFailed() ) return;
    const auto away = qScopeGuard([]() { QFile::remove(shortcutsFile()); });
    const auto read = [](const QString& name) {
      QMap<QString, QString> keys;
      QFile file(name);
      QDomDocument all;
      if ( !file.open(QIODevice::ReadOnly) || !all.setContent(&file) ) return keys;
      const QDomNodeList actions = all.elementsByTagName("action");
      for ( int i = 0; i < actions.size(); i++ ) {
        const QDomElement a = actions.at(i).toElement();
        if ( a.attribute("context") != "Remeshing" ) keys[a.attribute("context") + "/" + a.attribute("name")] = a.attribute("shortcut");
      }
      return keys;
    };
    const auto before = read(shortcutsFile());
    QVERIFY(before.size() > 100);
    Start s;
    start(s);
    if ( QTest::currentTestFailed() ) return;
    QCOMPARE(read(shortcutsFile()), before);
  }

  void tellsInFrench() {
    window->setLanguageFrench();
    const auto back = qScopeGuard([&]() { window->setLanguageEnglish(); });
    const auto shown = [](const char *text) { return QCoreApplication::translate("QShortcutManager", text); };
    QVERIFY(shown("%1 was the key of both \"%2\" and \"%3\". \"%2\" keeps it, and \"%3\" has no key now.").contains("raccourci"));
    QVERIFY(shown("\"%1\" and \"%2\" are one entry now, \"%1\". It keeps the key %3, and %4 is free.").contains("raccourci"));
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
  const QString start = qEnvironmentVariable("TOPMOD_KEYS_START");
  QTemporaryDir settings;
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, start.isEmpty() ? settings.path() : start);
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  if ( !start.isEmpty() ) {
    QCoreApplication::setOrganizationName(qEnvironmentVariable("TOPMOD_KEYS_OWNER")); // a part of the folder of the keys
    return startOnce(argc, argv);
  }
  QApplication app(argc, argv);
  GLWidget::settleFormat();
  RemeshingTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "remeshing_tests.moc"
