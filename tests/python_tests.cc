// The script editor and the dlfl module, run in the window as a user would:
// type a script, press Ctrl+Return, and look at the history and the model.

// Python comes first
#include "PythonInclude.hh"
#include "DLFLModule.hh"

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <cmath>
#include <functional>
#include <map>
#include <memory>

#include "GeneratorOptions.hh"
#include "MainWindow.hh"
#include "drawing_choice.hh"
#include "DLFLScriptEditor.hh"
#include "mesh_check.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

// A call of the window's own code, to compare with a command
using MeshCall = std::function<void(DLFLObject*, DLFLFacePtr)>;

class Window;
// A tool of the window
using WindowTool = std::function<void(Window*)>;

// Reaches the mesh, which MainWindow keeps to itself
class Window : public MainWindow {
  // The tests change the values of the tools
  friend class PythonTests;
public:
  DLFLObject& mesh() { return object; }
  size_t undoSteps() { return undoList.size(); }
  // A fresh cube to start from: without the question about the changes that
  // the last script made
  void loadCube() { setModified(false); MainWindow::loadCube(); }
  // Ends a click of the current tool, after the selection that the press made
  void release() {
    QMouseEvent event(QEvent::MouseButtonRelease, QPointF(), QPointF(), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    mouseReleaseEvent(&event);
  }
  // Selects a face as a click does
  void select(DLFLFacePtr fp) {
    getActive()->setSelectedFace(fp);
    num_sel_faces = int(getActive()->numSelectedFaces());
  }
  static int selectedFaces() { return num_sel_faces; }
};

// Counts how often a widget paints
class PaintCounter : public QObject {
public:
  int count = 0;
  explicit PaintCounter(QWidget *widget) { widget->installEventFilter(this); }
  bool eventFilter(QObject *, QEvent *event) override {
    if ( event->type() == QEvent::Paint ) count++;
    return false;
  }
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

  // Runs a command in the script editor and returns the dlfl.error it
  // raises, or whatever else it shows: the lines of the history that start
  // with "# ", without the command itself
  QString errorOf(const QString& command) {
    QString code = "try:\n  " + QString(command).replace("\n", "\n  ") + "\nexcept error as e:\n  print('dlfl.error:', e)\n";
    code.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n");
    QStringList shown;
    for ( const QString& line : run("exec(\"" + code + "\")").split('\n') )
      if ( line.startsWith("# ") ) shown << line.mid(2);
    return shown.join('\n');
  }

  // Runs Python without the script editor, as without the window, and
  // returns the error, or an empty text
  static QString errorOutsideTheWindow(const char *code) {
    PyDLFL::useGUI(false);
    DLFL::DLFLObject *window = PyDLFL::object();
    PyDLFL::setObject(nullptr);
    PyObject *globals = PyDict_New();
    PyDict_SetItemString(globals, "__builtins__", PyEval_GetBuiltins());
    PyObject *dlfl = PyImport_ImportModule("dlfl");
    PyDict_SetItemString(globals, "dlfl", dlfl);
    Py_XDECREF(dlfl);
    PyObject *result = PyRun_String(code, Py_file_input, globals, globals);
    QString error;
    if ( !result ) {
      PyObject *type, *value, *trace;
      PyErr_Fetch(&type, &value, &trace);
      PyObject *name = PyObject_GetAttrString(type, "__name__");
      PyObject *text = PyObject_Str(value);
      error = QString::fromUtf8(PyUnicode_AsUTF8(name)) + ": " + QString::fromUtf8(PyUnicode_AsUTF8(text));
      Py_XDECREF(name); Py_XDECREF(text);
      Py_XDECREF(type); Py_XDECREF(value); Py_XDECREF(trace);
    }
    Py_XDECREF(result);
    Py_DECREF(globals);
    PyDLFL::setObject(window);
    PyDLFL::useGUI(true);
    return error;
  }

  // Where the vertices are, in order, rounded so that the same mesh gives the
  // same list
  QStringList points(int decimals = 6) {
    const QString zero = QString::number(0.0, 'f', decimals);
    QStringList list;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) {
      const Vector3d p = (*v)->getCoords();
      list << QString::asprintf("%.*f %.*f %.*f", decimals, p[0], decimals, p[1], decimals, p[2]).replace("-" + zero, zero);
    }
    list.sort();
    return list;
  }

  int faces() { return int(window->mesh().num_faces()); }
  int vertices() { return int(window->mesh().num_vertices()); }

  // The IDs of the mesh in their order. A model read again gets new IDs, in
  // the same order.
  struct Ids { QList<uint> faces, edges, vertices; };
  Ids ids() {
    Ids list;
    DLFLObject& mesh = window->mesh();
    for ( auto f = mesh.beginFace(); f != mesh.endFace(); ++f ) list.faces << (*f)->getID();
    for ( auto e = mesh.beginEdge(); e != mesh.endEdge(); ++e ) list.edges << (*e)->getID();
    for ( auto v = mesh.beginVertex(); v != mesh.endVertex(); ++v ) list.vertices << (*v)->getID();
    return list;
  }

  // A command with the IDs of one mesh, for the same mesh read again. Each
  // letter of kinds says what the next whole number in the command is: f for
  // a face, e for an edge, v for a vertex and - for a number to keep.
  static QString renumber(const QString& command, const QString& kinds, const Ids& from, const Ids& to) {
    static const QRegularExpression number("(?<![\\d.])\\d+(?![\\d.])");
    QString result;
    qsizetype done = 0;
    int k = 0;
    for ( const QRegularExpressionMatch& m : number.globalMatch(command) ) {
      const QChar kind = k < kinds.size() ? kinds[k] : QChar('-');
      k++;
      const uint id = m.captured().toUInt();
      const QList<uint>& a = kind == 'f' ? from.faces : kind == 'e' ? from.edges : from.vertices;
      const QList<uint>& b = kind == 'f' ? to.faces : kind == 'e' ? to.edges : to.vertices;
      QString replacement = m.captured();
      if ( kind != '-' && a.indexOf(id) >= 0 ) replacement = QString::number(b[a.indexOf(id)]);
      result += command.mid(done, m.capturedStart() - done) + replacement;
      done = m.capturedEnd();
    }
    return result + command.mid(done);
  }

  // The values of the tools that the rows below change
  static QList<double*> toolNumbers() {
    return { &Window::weight_factor, &Window::twist_factor, &Window::corner_cutting_alpha,
             &Window::vertex_cutting_offset, &Window::pentagonal_offset, &Window::pentagonal_scale,
             &Window::dual1264_scale_factor, &Window::checkerboard_thickness, &Window::star_offset,
             &Window::fractal_offset, &Window::substellate_height, &Window::substellate_curve,
             &Window::domeLength_factor, &Window::domeScale_factor, &Window::dooSabinBCnewScale_factor,
             &Window::dooSabinBCnewLength_factor, &Window::loopLength_factor, &Window::crust_thickness,
             &Window::crust_scale_factor };
  }
  static QList<bool*> toolFlags() {
    return { &Window::doo_sabin_check, &Window::accurate_dual, &Window::delete_edge_cleanup };
  }

  // Runs one of the example scripts in topmodx/scripts, as Execute File
  // does, and returns what the history shows of it
  QString runScript(const QString& name) {
    const QString before = history->toPlainText();
    editor->runFile(QString(TOPMOD_SCRIPTS) + "/" + name);
    return history->toPlainText().mid(before.size());
  }


  // What is wrong with the model of a generator, or nothing. It must be
  // closed, and all its faces must look outwards: each edge has two faces that
  // go along it in opposite directions, and each part has a positive volume.
  // parts is how many parts it must have; 0 for any number.
  QString modelProblem(int parts) {
    DLFLObject& o = window->mesh();
    const std::vector<std::string> problems = meshcheck::problems(o);
    if ( !problems.empty() ) return QString::fromStdString(problems.front());
    if ( DLFL::countOpenEdges(o) ) return "open edges";
    std::map<std::pair<DLFLVertexPtr, DLFLVertexPtr>, int> sides;
    std::map<DLFLVertexPtr, DLFLVertexPtr> parent;
    const auto root = [&parent](DLFLVertexPtr v) {
      if ( !parent.count(v) ) parent[v] = v;
      while ( parent[v] != v ) v = parent[v] = parent[parent[v]];
      return v;
    };
    std::vector<std::pair<DLFLVertexPtr, double>> volumes;
    for ( auto f = o.beginFace(); f != o.endFace(); ++f ) {
      DLFLFaceVertexPtrArray corners;
      (*f)->getCorners(corners);
      if ( corners.size() < 3 ) return "a face with less than 3 corners";
      double volume = 0;
      for ( size_t i = 0; i < corners.size(); i++ ) {
        const DLFLVertexPtr a = corners[i]->vertex, b = corners[(i + 1) % corners.size()]->vertex;
        if ( ++sides[{ a, b }] > 1 ) return "an edge with two faces in the same direction";
        parent[root(a)] = root(b);
        volume += corners[0]->vertex->coords * (a->coords % b->coords);
      }
      volumes.push_back({ corners[0]->vertex, volume });
    }
    for ( const auto& side : sides )
      if ( !sides.count({ side.first.second, side.first.first }) ) return "an edge with one face";
    std::map<DLFLVertexPtr, double> volumeOfPart;
    for ( const auto& v : volumes ) volumeOfPart[root(v.first)] += v.second;
    for ( const auto& v : volumeOfPart )
      if ( v.second <= 0 ) return "a part whose faces look inwards";
    if ( parts && int(volumeOfPart.size()) != parts ) return QString("%1 parts").arg(volumeOfPart.size());
    return QString();
  }

  // TOPMOD_GENERATOR_PART=2/4, for example, runs the second of four parts of the
  // rows of a test, so that four programs can share them
  static bool inThisPart(int row) {
    const QStringList part = qEnvironmentVariable("TOPMOD_GENERATOR_PART", "1/1").split('/');
    const int number = part.value(0).toInt(), parts = part.value(1).toInt();
    if ( number < 1 || number > parts ) qFatal("TOPMOD_GENERATOR_PART is not a number of parts such as 2/4");
    return row % parts == number - 1;
  }

  // What is wrong with the model after it is saved as OBJ, STL, PLY and OFF and
  // opened again, or nothing
  QString fileProblem() {
    DLFLObject& o = window->mesh();
    for ( const QString type : { "obj", "stl", "ply", "off" } ) {
      const QString name = dir.filePath("generated." + type);
      const std::string file = name.toStdString();
      if ( type == "obj" ) {
        if ( !DLFL::writeObjectFile(&o, file.c_str()) ) return "obj isn't written";
        const std::unique_ptr<DLFLObject> back(DLFL::readObjectFile(file.c_str()));
        if ( !back || back->num_faces() != o.num_faces() || back->num_vertices() != o.num_vertices() ) return "obj: another model";
        if ( DLFL::countOpenEdges(*back) ) return "obj: open edges";
        continue;
      }
      if ( !(type == "stl" ? window->saveFileSTL(name) : MeshFile::write(file, o)) ) return type + " isn't written";
      MeshFile::Mesh mesh;
      const std::string error = MeshFile::read(file, mesh);
      if ( !error.empty() ) return type + ": " + QString::fromStdString(error);
      if ( mesh.report.openEdges ) return QString("%1: %2 open edges").arg(type).arg(mesh.report.openEdges);
      if ( type != "stl" && int(mesh.faces.size()) != faces() ) return type + ": other faces";
    }
    return QString();
  }

  QMenu *menuCalled(const QString& title) {
    for ( const QAction *a : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( a->text().remove('&') == title ) return a->menu();
    return nullptr;
  }

  // Whether the history shows an error
  static bool hasError(const QString& shown) {
    static const QRegularExpression error("^# (Traceback|\\S*(Error|error|Exception)\\b)", QRegularExpression::MultilineOption);
    return shown.contains(error);
  }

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

  // dual() takes the accurate method, as the window does by default, and
  // dual(False) the other one. That one makes a new model, which has only the
  // default material. The points are the same: no method rounds them.
  void dualIsAccurateByDefault() {
    auto load = [this]() {
      window->setModified(false);
      window->loadDodecahedron();
      window->mesh().addMaterial(RGBColor(1, 0, 0));
    };
    load();
    DLFL::createDual(&window->mesh(), true);
    const QStringList accurate = points(9);
    const size_t materials = window->mesh().num_materials();
    load();
    DLFL::createDual(&window->mesh(), false);
    QCOMPARE(points(9), accurate);
    QCOMPARE(window->mesh().num_materials(), size_t(1));
    QVERIFY(materials > 1);
    for ( const char *command : { "dual()", "dual(True)", "dual(False)" } ) {
      load();
      const QString out = run(command);
      QVERIFY2(!hasError(out), qPrintable(out));
      QCOMPARE(points(9), accurate);
      QCOMPARE(window->mesh().num_materials(), QString(command) == "dual(False)" ? size_t(1) : materials);
    }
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

  // A wrong ID or name raises dlfl.error, and the model stays as it was
  void saysWhatIsWrong_data() {
    QTest::addColumn<QString>("command");
    QTest::addColumn<QString>("error");
    const QString f = "faces(False)[0]", e = "edges(False)[0]", v = "verts(False)[0]";
    const QString c = "corners(False)[0]", d = "corners(False)[-1]";
    QTest::newRow("deleteEdge") << "deleteEdge(999999)" << "There is no edge 999999";
    QTest::newRow("collapseEdge") << "collapseEdge(-1)" << "There is no edge -1";
    QTest::newRow("subdivideEdge") << "subdivideEdge(999999)" << "There is no edge 999999";
    QTest::newRow("subdivideEdge into 1") << "subdivideEdge(1, " + e + ")" << "An edge can't be divided into 1 pieces";
    QTest::newRow("insertEdge") << "insertEdge((999999, 0), " + c + ")" << "There is no face 999999";
    QTest::newRow("insertEdge vertex") << "insertEdge((" + f + ", 999999), " + c + ")" << "has no corner at vertex 999999";
    QTest::newRow("removeVertex") << "removeVertex(999999)" << "There is no vertex 999999";
    QTest::newRow("removeVertex with edges") << "removeVertex(" + v + ")" << "has edges: only a vertex on its own can be removed";
    QTest::newRow("createFace") << "createFace([(0,0,0), (1,0,0)])" << "A face needs at least 3 points";
    QTest::newRow("walk") << "walk(999999)" << "There is no face 999999";
    QTest::newRow("cornerWalk") << "cornerWalk(999999)" << "There is no face 999999";
    QTest::newRow("next") << "next((999999, 0))" << "There is no face 999999";
    QTest::newRow("prev") << "prev((" + f + ", 999999))" << "has no corner at vertex 999999";
    QTest::newRow("getCorner") << "getCorner(999999, " + f + ")" << "There is no edge 999999";
    QTest::newRow("getCorner off the face") << "getCorner(cornerInfo(" + d + ")['edge'], " + f + ")" << "is not on face";
    QTest::newRow("saveCorner") << "saveCorner((999999, 0))" << "There is no face 999999";
    QTest::newRow("restoreCorner") << "restoreCorner(999999)" << "There is no corner 999999";
    QTest::newRow("vertexInfo") << "vertexInfo(999999)" << "There is no vertex 999999";
    QTest::newRow("vertexEdges") << "vertexEdges(999999)" << "There is no vertex 999999";
    QTest::newRow("edgeInfo") << "edgeInfo(999999)" << "There is no edge 999999";
    QTest::newRow("faceInfo") << "faceInfo(999999)" << "There is no face 999999";
    QTest::newRow("cornerInfo") << "cornerInfo((999999, 0))" << "There is no face 999999";
    QTest::newRow("extrude") << "extrude('cubical', 999999)" << "There is no face 999999";
    QTest::newRow("subdivideFace") << "subdivideFace(999999)" << "There is no face 999999";
    QTest::newRow("subdivideFaces") << "subdivideFaces([" + f + ", 999999])" << "There is no face 999999";
    QTest::newRow("connectEdges") << "connectEdges((999999, " + f + "), (" + e + ", " + f + "))" << "There is no edge 999999";
    QTest::newRow("connectCorners") << "connectCorners(" + c + ", (999999, 0))" << "There is no face 999999";
    QTest::newRow("connectCorners way") << "connectCorners(" + c + ", " + d + ", 1, -1, 'duel')" << "Unknown way to connect: \"duel\"";
    QTest::newRow("connectFaces") << "connectFaces(" + f + ", 999999)" << "There is no face 999999";
    QTest::newRow("connectFaces segments") << "connectFaces(" + f + ", faces(False)[1], 0)" << "Can't connect with 0 segments";
    QTest::newRow("addHandle") << "addHandle('spline', " + c + ", " + d + ", 5)" << "Unknown handle \"spline\"";
    QTest::newRow("addHandle corner") << "addHandle('bezier', " + c + ", (999999, 0), 5)" << "There is no face 999999";
    QTest::newRow("rind") << "rind([999999], False, 0.1)" << "There is no face 999999";
    QTest::newRow("column") << "column(0.1, 2)" << "A column needs at least 4 sides, not 2";
    QTest::newRow("move") << "move([999999], (1, 0, 0))" << "There is no vertex 999999";
    QTest::newRow("kill") << "kill(999)" << "There is no model 999";
    QTest::newRow("kill the window's") << "kill(0)" << "The model of the window can't be killed";
    QTest::newRow("switch") << "switch(999)" << "There is no model 999";
  }

  void saysWhatIsWrong() {
    QFETCH(QString, command);
    QFETCH(QString, error);
    const QString out = errorOf(command);
    QVERIFY2(out.startsWith("dlfl.error: ") && out.contains(error), qPrintable(out));
    QCOMPARE(faces(), 6);
    QCOMPARE(vertices(), 8);
  }

  // Two points in the same place: there is no joint for the columns there
  void columnsThatDontFitChangeNothing() {
    DLFLObject& o = *PyDLFL::object();
    DLFLVertexPtr a, b;
    (*o.beginEdge())->getVertexPointers(a, b);
    a->coords = b->coords;
    const std::string before = meshcheck::exactly(o);
    const size_t steps = window->undoSteps();
    window->setModified(false);
    const QString out = errorOf("column(0.1, 4)");
    QVERIFY2(out.startsWith(QString("dlfl.error: ") + DLFL::noColumnsText), qPrintable(out));
    QVERIFY(meshcheck::exactly(o) == before);
    QCOMPARE(window->undoSteps(), steps);
    QVERIFY(!window->isModified());
  }

  // The checks let through what is right
  void doesWhatIsRight() {
    QVERIFY(errorOf("print(len(subdivideEdge(edges(False)[0])))").contains("1"));
    QCOMPARE(vertices(), 9);
    const QString out = errorOf("v = createVertex((5, 0, 0))[1]; removeVertex(v)");
    QVERIFY2(out.isEmpty(), qPrintable(out));
    QCOMPARE(vertices(), 9);
    QCOMPARE(faces(), 6);
  }

  // The four corners of edgeInfo() are corners of the model: A and D at the
  // two ends of the edge, B and C after them on their faces
  // The points and normals of the info functions, on the cube around 0
  void infoGivesThePoints() {
    const QString script =
      "bad = []\n"
      "for e in edges(False):\n"
      "  i = edgeInfo(e)\n"
      "  a = vertexInfo(i['cornerA'][1])['coords']\n"
      "  d = vertexInfo(i['cornerD'][1])['coords']\n"
      "  if any(abs(i['midpoint'][k] - (a[k] + d[k]) / 2) > 1e-9 for k in range(3)): bad.append(('midpoint', e))\n"
      "  if abs(sum(n * n for n in i['normal']) - 1) > 1e-9: bad.append(('edge normal', e))\n"
      "for f in faces(False):\n"
      "  i = faceInfo(f)\n"
      "  c, n = i['centroid'], i['normal']\n"
      "  if sum(1 for x in c if abs(x) > 1e-9) != 1: bad.append(('centroid', f))\n"
      "  if abs(sum(x * x for x in n) - 1) > 1e-9 or sum(c[k] * n[k] for k in range(3)) <= 0: bad.append(('face normal', f))\n"
      "print(bad or 'ok')";
    QCOMPARE(errorOf(script), QString("ok"));
  }

  void edgeInfoGivesItsCorners() {
    const QString out = errorOf(
      "for e in edges(False):\n"
      "    i = edgeInfo(e)\n"
      "    for c in 'ABCD': cornerInfo(i['corner' + c])\n"
      "    assert i['cornerA'][1] != i['cornerD'][1], i\n"
      "    assert i['cornerB'][1] == i['cornerA'][1] and i['cornerC'][1] == i['cornerD'][1], i\n"
      "    assert next(i['cornerA']) == i['cornerC'] and next(i['cornerD']) == i['cornerB'], i\n"
      // Halfway between the normals of its two faces. The cube is around the origin.
      "    n, m = i['normal'], i['midpoint']\n"
      "    assert all(abs(n[k] - m[k] / sum(x * x for x in m) ** 0.5) < 1e-9 for k in range(3)), i\n"
      "print('checked', len(edges(False)))");
    QCOMPARE(out, QString("checked 12"));
  }

  // deleteEdge() removes a vertex that it leaves on its own, unless cleanup
  // is False. The three edges of a vertex of the cube leave it so.
  void deleteEdgeCleansUp_data() {
    QTest::addColumn<QString>("arguments");
    QTest::addColumn<int>("vertices");
    QTest::addColumn<int>("faces");
    QTest::newRow("default") << "" << 7 << 4;
    QTest::newRow("True") << ", True" << 7 << 4;
    QTest::newRow("False") << ", False" << 8 << 5;
  }

  void deleteEdgeCleansUp() {
    QFETCH(QString, arguments);
    QFETCH(int, vertices);
    QFETCH(int, faces);
    const QString out = errorOf("for e in vertexEdges(verts(False)[0]): deleteEdge(e" + arguments + ")");
    QVERIFY2(out.isEmpty(), qPrintable(out));
    QCOMPARE(this->vertices(), vertices);
    QCOMPARE(this->faces(), faces);
  }

  // A scheme is found by its whole name, and takes the numbers it is given
  void subdivideTakesTheNumbers() {
    run("subdivide('vertex-cut', 0.1)");
    const QStringList given = points();
    window->loadCube();
    run("subdivide('vertex-cut')");
    const QStringList standard = points();
    window->loadCube();
    DLFL::vertexCuttingSubdivide(&window->mesh(), 0.1);
    QCOMPARE(given, points());
    QVERIFY(given != standard);

    window->loadCube();
    run("subdivide('root4', 0.2, 0.3)");
    const QStringList two = points();
    window->loadCube();
    DLFL::root4Subdivide(&window->mesh(), 0.2, 0.3);
    QCOMPARE(two, points());
  }

  void subdivideSaysWhatIsWrong_data() {
    QTest::addColumn<QString>("command");
    QTest::addColumn<QString>("error");
    QTest::newRow("part of a name") << "subdivide('l')" << "Unknown scheme \"l\"; the schemes are loop, checker,";
    QTest::newRow("longer") << "subdivide('loops')" << "Unknown scheme \"loops\"";
    QTest::newRow("last") << "subdivide('root')" << "Unknown scheme \"root\"";
    QTest::newRow("too many") << "subdivide('loop', 1)" << "subdivide(\"loop\") takes 0 numbers, not 1";
    QTest::newRow("too many 2") << "subdivide('checker', 0.1, 0.2)" << "subdivide(\"checker\") takes 1 numbers, not 2";
  }

  void subdivideSaysWhatIsWrong() {
    QFETCH(QString, command);
    QFETCH(QString, error);
    const QString out = errorOf(command);
    QVERIFY2(out.startsWith("dlfl.error: " + error), qPrintable(out));
    QCOMPARE(faces(), 6);
  }

  // Every scheme of the list, by its name
  void subdivideKnowsEveryScheme_data() {
    QTest::addColumn<QString>("scheme");
    for ( const char *scheme : { "loop", "checker", "simplest", "vertex-cut", "pentagon",
                                 "pentagon-preserve", "honeycomb", "doo-sabin", "doo-sabin-bc",
                                 "doo-sabin-bc-new", "corner-cut", "modified-corner-cut", "root4",
                                 "catmull-clark", "star", "sqrt3", "fractal", "stellate",
                                 "double-stellate", "dome", "dual-12.6.4", "loop-style",
                                 "linear-vertex", "allfaces", "root3" } )
      QTest::newRow(scheme) << QString(scheme);
  }

  void subdivideKnowsEveryScheme() {
    QFETCH(QString, scheme);
    const QString out = errorOf("subdivide('" + scheme + "')");
    QVERIFY2(out.isEmpty(), qPrintable(out));
    QVERIFY(faces() != 6 || points().size() != 8);
  }

  // On a model with open edges, which have a face on one side only, a command
  // either works or says that it needs a closed model: then nothing changes
  void openModels_data() {
    QTest::addColumn<QString>("command");
    QTest::addColumn<bool>("refused");
    const QSet<QString> works = { "loop", "checker", "pentagon", "pentagon-preserve", "honeycomb", "corner-cut", "modified-corner-cut",
                                  "catmull-clark", "star", "dual-12.6.4" };
    for ( const char *scheme : { "loop", "checker", "simplest", "vertex-cut", "pentagon",
                                 "pentagon-preserve", "honeycomb", "doo-sabin", "doo-sabin-bc",
                                 "doo-sabin-bc-new", "corner-cut", "modified-corner-cut", "root4",
                                 "catmull-clark", "star", "sqrt3", "fractal", "stellate",
                                 "double-stellate", "dome", "dual-12.6.4", "loop-style",
                                 "linear-vertex", "allfaces", "root3" } )
      QTest::newRow(scheme) << QString("subdivide('%1')").arg(scheme) << !works.contains(scheme);
    for ( const char *command : { "dual()", "dual(False)", "deleteEdge(E)", "collapseEdge(E)", "extrude('octa', F)",
                                  "rind([], True, 0.9)", "rind([F], False, 0.1)", "wireframe()", "column(0.1, 4)" } )
      QTest::newRow(command) << QString(command) << true;
    for ( const char *command : { "subdivideEdge(E)", "subdivideEdge(3, E)", "subdivideFace(F)", "subdivideFaces([F, G])",
                                  "insertEdge(C[0], C[2])", "connectEdges((E, F), (e, G))", "connectCorners(C[0], D[0])",
                                  "connectCorners(C[0], D[0], 1, -1, 'dual')", "connectFaces(F, G)",
                                  "addHandle('hermite', C[0], D[0], 3)", "addHandle('bezier', C[0], D[0], 3)",
                                  "extrude('cubical', F)", "extrude('doo-sabin', F)", "extrude('dodeca', F)", "extrude('icosa', F)",
                                  "extrude('stellate', F)", "extrude('double-stellate', F)", "createVertex((0, 0, 5))",
                                  "createFace([(0, 0, 5), (1, 0, 5), (0, 1, 5)])", "move(verts(False), (1, 0, 0))",
                                  "scale((2, 2, 2))", "translate((1, 0, 0))" } )
      QTest::newRow(command) << QString(command) << false;
  }

  // When the window can't keep the undo step, no command changes the model, also
  // not the next one after a script has caught the error
  void noMemoryForUndo() {
    const auto count = [this]() { return window->mesh().num_vertices(); };
    const size_t vertices = count(), steps = window->undoSteps();
    int asked = 0;
    window->mScriptEditor->setChangeHook([&asked]() { asked++; return QString("no memory"); });
    const QString error = errorOf("createVertex((0, 0, 5))");
    run("try:\n  createVertex((0, 0, 5))\nexcept error:\n  pass\ntry:\n  scale((2, 2, 2))\nexcept error:\n  pass\n");
    window->mScriptEditor->setChangeHook([this]() { return window->scriptChanging(); });
    QCOMPARE(error, QString("dlfl.error: no memory"));
    QCOMPARE(asked, 3);
    QCOMPARE(count(), vertices);
    QCOMPARE(window->undoSteps(), steps);
    run("createVertex((0, 0, 5))");
    QCOMPARE(count(), vertices + 1);
    QCOMPARE(window->undoSteps(), steps + 1);
  }

  void openModels() {
    QFETCH(QString, command);
    QFETCH(bool, refused);
    const QString text = "This tool needs a closed model, and this one has open edges: 8. An open edge has a face on one side only.";
    const QString name = dir.filePath("sheet.obj");
    QFile file(name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("v 0 0 0\nv 1 0 0\nv 2 0 0\nv 0 1 0\nv 1 1 0\nv 2 1 0\nv 0 2 0\nv 1 2 0\nv 2 2 0\n"
               "f 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 5 6 9 8\n");
    file.close();
    const auto snapshot = [this]() {
      StringStream mesh, materials;
      window->mesh().writeDLFL(mesh, materials);
      return mesh.str() + materials.str();
    };
    // Two faces, an edge and the corners of each
    const QString names = "F, G = %1faces(%2)[0], %1faces(%2)[3]\nC, D = %1cornerWalk(F), %1cornerWalk(G)\n"
                          "E, e = %1walk(F)[1][0], %1walk(G)[1][1]\n";
    window->setModified(false);
    QVERIFY(window->openFile(name));
    if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) box->button(QMessageBox::Ok)->click(); // it has open edges
    window->clearUndoList();
    window->showModified(false);
    run(names.arg("", "False"));
    QCOMPARE(window->undoSteps(), size_t(0));
    const std::string before = snapshot();
    const QString error = errorOf(command);
    if ( refused ) {
      QCOMPARE(error, "dlfl.error: " + text);
      QVERIFY(snapshot() == before);
      QCOMPARE(window->undoSteps(), size_t(0));
      QVERIFY(!window->isModified());
    } else
      QVERIFY2(!error.contains("rror"), qPrintable(error));
    QVERIFY(!window->getActive()->grabFramebuffer().isNull());
    window->undo();

    // Without the window
    QString code = "from dlfl import *\nload(r'" + name + "')\n" + names.arg("", "") + command + "\n";
    QCOMPARE(errorOutsideTheWindow(code.toUtf8().constData()), refused ? "error: " + text : QString());
  }

  // Each extrusion takes the same values as in the window and gives the same
  // mesh as the window's own call
  void extrudeAsTheWindowDoes_data() {
    using Call = MeshCall;
    QTest::addColumn<QString>("command");
    QTest::addColumn<Call>("call");
    QTest::newRow("cubical") << "extrude('cubical', f, 1.5, 2, 10, 0.8)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFace(o, f, 1.5, 2, 10.0, 0.8); });
    QTest::newRow("doo-sabin") << "extrude('doo-sabin', f, 1.5, 2, 10, 0.8)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFaceDS(o, f, 1.5, 2, 10.0, 0.8); });
    QTest::newRow("octa") << "extrude('octa', f, 1.5, 2, 10, 0.8, True)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeDualFace(o, f, 1.5, 2, 10.0, 0.8, true); });
    QTest::newRow("dodeca") << "extrude('dodeca', f, 30, 2, 0.4, 0.9, 1.1, True)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFaceDodeca(o, f, 30, 2, 0.4, 0.9, 1.1, true); });
    QTest::newRow("dodeca defaults") << "extrude('dodeca', f)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFaceDodeca(o, f, 40, 1, 0.5, 1.0, 1.0, false); });
    QTest::newRow("icosa") << "extrude('icosa', f, 60, 2, 0.4, 0.6, 0.9)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFaceIcosa(o, f, 60, 2, 0.4, 0.6, 0.9); });
    QTest::newRow("icosa defaults") << "extrude('icosa', f)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::extrudeFaceIcosa(o, f, 50, 1, 0.5, 0.7, 0.8); });
    QTest::newRow("stellate") << "extrude('stellate', f, 0.7)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::stellateFace(o, f, 0.7); });
    QTest::newRow("double-stellate") << "extrude('double-stellate', f, 0.7)"
      << Call([](DLFLObject *o, DLFLFacePtr f) { DLFL::doubleStellateFace(o, f, 0.7); });
  }

  void extrudeAsTheWindowDoes() {
    QFETCH(QString, command);
    QFETCH(MeshCall, call);
    const QString out = errorOf("f = faces(False)[0]\nr = " + command + "\nassert r is None or faceInfo(r)");
    QVERIFY2(out.isEmpty(), qPrintable(out));
    const QStringList script = points();
    const int scriptFaces = faces();
    window->loadCube();
    call(&window->mesh(), *window->mesh().beginFace());
    QCOMPARE(scriptFaces, faces());
    QCOMPARE(script, points());
  }

  void extrudeSaysWhatIsWrong_data() {
    QTest::addColumn<QString>("command");
    QTest::addColumn<QString>("error");
    QTest::newRow("name") << "extrude('cube', faces(False)[0])" << "dlfl.error: Unknown extrusion \"cube\"";
    QTest::newRow("part of a name") << "extrude('cub', faces(False)[0])" << "dlfl.error: Unknown extrusion \"cub\"";
    QTest::newRow("times") << "extrude('cubical', faces(False)[0], 1, 0)" << "dlfl.error: Can't extrude 0 times";
    QTest::newRow("too many") << "extrude('stellate', faces(False)[0], 1, 2)" << "extrude() takes at most 1 argument";
  }

  void extrudeSaysWhatIsWrong() {
    QFETCH(QString, command);
    QFETCH(QString, error);
    const QString out = errorOf(command);
    QVERIFY2(out.contains(error), qPrintable(out));
    QCOMPARE(faces(), 6);
  }

  // kill() deletes a model that load() read, and leaves the window's model and
  // the IDs of the others alone
  void killLeavesTheWindowsModel() {
    // The window's model is model 0
    QVERIFY(errorOf("kill(0)").startsWith("dlfl.error: The model of the window can't be killed"));
    QCOMPARE(errorOf("print(len(faces(False)))"), QString("6"));

    const QString models = TOPMOD_MODELS;
    const QString script =
      "a = dlfl.load(r'" + models + "/cube.obj')\n"
      "b = dlfl.load(r'" + models + "/tetrahedron.obj')\n"
      "dlfl.kill(a)\n"
      "n = len(dlfl.faces())\n" // the tetrahedron is still the model
      "dlfl.switch(b)\n"
      "dlfl.kill(b)\n"
      "try:\n"
      "  dlfl.faces()\n"
      "except dlfl.error as e:\n"
      "  raise Exception('%d faces, then %s' % (n, e))\n";
    QCOMPARE(errorOutsideTheWindow(qPrintable(script)),
             QString("Exception: 4 faces, then There is no model: load() one first"));
    const QString killed = "a = dlfl.load(r'" + models + "/cube.obj')\ndlfl.kill(a)\ndlfl.switch(a)\n";
    QVERIFY(errorOutsideTheWindow(qPrintable(killed)).startsWith("error: There is no model "));
    QCOMPARE(faces(), 6);
    QCOMPARE(errorOf("print(len(faces(False)))"), QString("6"));
  }

  // CommandReference.html describes each function of the module, and no other
  void referenceListsEveryCommand() {
    QFile file(TOPMOD_REFERENCE);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString page = QString::fromUtf8(file.readAll());
    static const QRegularExpression entry("<a name=\"(\\w+)\"><span class=\"fn\">\\1</span>");
    QStringList described;
    for ( const QRegularExpressionMatch& m : entry.globalMatch(page) ) described << m.captured(1);
    described.sort();
    const QString functions = errorOf("import dlfl\nprint(' '.join(sorted(n for n in dir(dlfl) if callable(getattr(dlfl, n)) and n != 'error' and not n.startswith('_'))))");
    QCOMPARE(described.join(' '), functions);
  }

  // printObject() prints in the history, as print() does
  void printObjectShowsInTheHistory() {
    QCOMPARE(errorOf("printObject()"), QString("Number of vertices : 8\nNumber of faces : 6\nNumber of edges : 12\n"
                                               "Number of materials : 1\nGenus : 0"));
  }

  void centroidOfVertices() {
    QCOMPARE(errorOf("print('%.3f %.3f %.3f' % centroid(verts(False)))"), QString("0.000 0.000 0.000"));
    QCOMPARE(errorOf("v = verts(False)[0]; print(centroid([v]) == vertexInfo(v)['coords'])"), QString("True"));
    QVERIFY(errorOf("centroid([])").startsWith("dlfl.error: No vertices"));
    QVERIFY(errorOf("centroid([999999])").startsWith("dlfl.error: There is no vertex 999999"));
  }

  // Text is UTF-8, also in the names of files
  void readsFileNamesAsUtf8() {
    const QString name = dir.filePath(QString::fromUtf8("w\xC3\xBCrfel.obj")); // würfel
    QCOMPARE(errorOf("save(r'" + name + "')"), QString());
    QVERIFY(QFile::exists(name));
    const QString script = "dlfl.load(r'" + name + "')\nraise Exception(len(dlfl.faces()))\n";
    QCOMPARE(errorOutsideTheWindow(script.toUtf8().constData()), QString("Exception: 6"));
    // A name can't hold the character 0, which would end it early
    QVERIFY(errorOf("save('a\\0b.obj')").contains("embedded null character"));
  }

  // Without the window and before load(), there is no model to change
  void saysWhenThereIsNoModel_data() {
    QTest::addColumn<QString>("command");
    for ( const char *command : { "faces()", "edges()", "verts()", "corners()", "dual()",
                                  "subdivide('loop')", "printObject()", "save('x.obj')",
                                  "translate((1, 0, 0))", "freezeTrans()", "wireframe()",
                                  "insertEdge((0, 0), (1, 1))", "vertexInfo(0)" } )
      QTest::newRow(command) << QString(command);
  }

  void saysWhenThereIsNoModel() {
    QFETCH(QString, command);
    const QString error = errorOutsideTheWindow(qPrintable("dlfl." + command));
    QCOMPARE(error, QString("error: There is no model: load() one first"));
  }

  // The whole text runs as one script, so that blocks, blank lines and
  // lines that go on work as in a file
  void runsTheWholeTextAsOneScript() {
    const QString out = run("n = 0\nfor f in faces(False):\n\n    n += 1\nif n == 6:\n    print('six',\n          n)\nelse:\n    print('not six')\n");
    QVERIFY2(out.endsWith("\n# six 6\n"), qPrintable(out));
  }

  // A single expression shows its value, as at the Python prompt
  void showsTheValueOfAnExpression() {
    QCOMPARE(run("1 + 1"), QString("\n1 + 1\n# 2\n"));
    QCOMPARE(run("'cube'"), QString("\n'cube'\n# 'cube'\n"));
    QCOMPARE(run("x = 3"), QString("\nx = 3\n"));
    QCOMPARE(run("x * 2"), QString("\nx * 2\n# 6\n"));
    QCOMPARE(run("len(faces(False))"), QString("\nlen(faces(False))\n# 6\n"));
    QCOMPARE(run("None"), QString("\nNone\n"));
  }

  // An error shows in the history with its line, and the script stops there
  void showsErrorsWithTheirLine() {
    const QString out = run("a = 1\nb = 2\nfaceInfo(999999)\nprint('after')\n");
    QVERIFY2(out.contains("line 3"), qPrintable(out));
    QVERIFY2(out.contains("\n# dlfl.error: There is no face 999999\n"), qPrintable(out));
    QVERIFY2(!out.contains("# after"), qPrintable(out));
    const QString syntax = run("a = 1\nif a\n  print(a)\n");
    QVERIFY2(syntax.contains("line 2") && syntax.contains("# SyntaxError"), qPrintable(syntax));
    QCOMPARE(run("1 + 1"), QString("\n1 + 1\n# 2\n"));
  }

  // exit() ends the script, never TopMod27, and input() doesn't wait
  void exitEndsOnlyTheScript_data() {
    QTest::addColumn<QString>("script");
    QTest::newRow("exit") << "exit()";
    QTest::newRow("quit") << "quit()";
    QTest::newRow("sys.exit") << "import sys\nsys.exit(0)";
    QTest::newRow("SystemExit") << "raise SystemExit";
  }

  void exitEndsOnlyTheScript() {
    QFETCH(QString, script);
    const QString out = run(script + "\nprint('after')\n");
    QVERIFY2(out.endsWith("\n# exit() ends the script; TopMod27 stays open\n"), qPrintable(out));
    QVERIFY2(!out.contains("# after"), qPrintable(out));
    QCOMPARE(run("1 + 1"), QString("\n1 + 1\n# 2\n"));
  }

  void exitShowsItsMessage() {
    const QString out = run("import sys\nsys.exit('bye')");
    QVERIFY2(out.endsWith("\n# bye\n# exit() ends the script; TopMod27 stays open\n"), qPrintable(out));
    const QString input = run("input()");
    QVERIFY2(input.contains("# EOFError"), qPrintable(input));
  }

  // One run is one undo step, and a run that changes nothing is none
  void oneRunIsOneUndoStep() {
    run("subdivide('catmull-clark')");
    QCOMPARE(faces(), 24);
    QVERIFY(window->isModified());
    run("subdivide('catmull-clark')\nsubdivide('catmull-clark')");
    QCOMPARE(faces(), 384);
    run("print(len(faces(False)))");
    window->undo();
    QCOMPARE(faces(), 24);
    window->undo();
    QCOMPARE(faces(), 6);
  }

  // translate(), scale() and freezeTrans() do what the boxes under Transforms and their
  // button do, and the boxes show it
  void scriptsTransformAsTheBoxes() {
    const auto boxes = window->mBasicsMode->mTransformsWidget->findChildren<QDoubleSpinBox*>();
    QCOMPARE(boxes.size(), 6);
    const auto has = [&](const QList<double>& values) {
      const DLFLObject& o = *PyDLFL::object();
      for ( int i = 0; i < 6; i++ ) {
        QCOMPARE(boxes[i]->value(), values[i]);
        QCOMPARE(i < 3 ? o.position[i] : o.scale_factor[i - 3], values[i]);
        QCOMPARE(i < 3 ? DLFLObject::tr.transform[i][3] : DLFLObject::tr.transform[i - 3][i - 3], values[i]);
      }
    };
    const QList<double> none = { 0, 0, 0, 1, 1, 1 }, a = { 1.5, -2, 0.125, 2, 1, 0.5 };
    DLFLObject& o = *PyDLFL::object();
    const std::string cube = meshcheck::exactly(o);
    // With the boxes and the button
    for ( int i = 0; i < 6; i++ ) boxes[i]->setValue(a[i]);
    window->freezeTransforms();
    const std::string frozen = meshcheck::exactly(o);
    window->undo();
    QVERIFY(meshcheck::exactly(o) == cube);
    has(a);
    for ( int i = 0; i < 6; i++ ) boxes[i]->setValue(none[i]);
    // With a script, in two runs and in one
    const size_t steps = window->undoSteps();
    run("translate((1.5, -2, 0.125))\nscale((2, 1, 0.5))");
    has(a);
    run("freezeTrans()");
    has(none);
    QVERIFY(meshcheck::exactly(o) == frozen);
    QCOMPARE(window->undoSteps(), steps + 2);
    QVERIFY(window->isModified());
    window->undo();
    has(a);
    QVERIFY(meshcheck::exactly(o) == cube);
    window->undo();
    has(none);
    run("translate((1.5, -2, 0.125))\nscale((2, 1, 0.5))\nfreezeTrans()\nfreezeTrans()");
    has(none);
    QVERIFY(meshcheck::exactly(o) == frozen);
    window->undo();
    has(none);
    QVERIFY(meshcheck::exactly(o) == cube);
    // Further than a box goes
    run("translate((500, 0, 0))\nscale((20, 1, 0.01))");
    has({ 500, 0, 0, 20, 1, 0.01 });
    window->undo();
    has(none);
    QCOMPARE(boxes[0]->maximum(), 100.0);
  }

  // The limits of the thicknesses follow what a script makes, also after load() in the same run
  void limitsFollowAScript() {
    const QDoubleSpinBox *box = window->mHighgenusMode->mColumnModelingWidget->findChildren<QDoubleSpinBox*>().value(0);
    QVERIFY(box);
    QCOMPARE(box->maximum(), 2.0);
    run("scale((500, 1, 1))\nfreezeTrans()");
    QCOMPARE(box->maximum(), 1000.0);
    QCOMPARE(box->singleStep(), 1.0);
    window->undo();
    QCOMPARE(box->maximum(), 2.0);
    run("load(r'" + QString(TOPMOD_MODELS) + "/cube.obj')\nscale((1, 20, 1))\nfreezeTrans()");
    QCOMPARE(box->maximum(), 40.0);
    window->undo();
    QCOMPARE(box->maximum(), 2.0);
  }

  // load() reads the file into the window, in the same undo step as the
  // rest of the script
  void loadAsksTheWindow() {
    const QString name = QString(TOPMOD_MODELS) + "/tetrahedron.obj";
    const QString out = run("f = r'" + name + "'\nprint(load(f), len(faces(False)))\nsubdivide('catmull-clark')\n");
    QVERIFY2(out.contains("\n# 0 4\n"), qPrintable(out));
    QCOMPARE(faces(), 12);
    QVERIFY(window->windowFilePath().endsWith("tetrahedron.obj") || window->windowTitle().contains("tetrahedron"));
    window->undo();
    QCOMPARE(faces(), 6);
  }

  // load() doesn't ask about unsaved changes, as File > Open does: the run of
  // the script is the undo step, and an undo gives back the name too
  void loadDoesntAsk() {
    run("subdivide('catmull-clark')");
    QCOMPARE(faces(), 24);
    QVERIFY(window->isModified());
    QStringList asked;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&asked] {
      if ( QWidget *box = QApplication::activeModalWidget() ) { asked << box->windowTitle(); box->close(); }
    });
    timer.start(50);
    const QString out = run("load(r'" + QString(TOPMOD_MODELS) + "/tetrahedron.obj')");
    QVERIFY2(!hasError(out), qPrintable(out));
    QVERIFY2(asked.isEmpty(), qPrintable(asked.join('\n')));
    QCOMPARE(faces(), 4);
    QCOMPARE(window->curFile, QString("tetrahedron.obj"));
    window->undo();
    QCOMPARE(faces(), 24);
    QCOMPARE(window->curFile, QString("cube.obj"));
  }

  // createMesh() replaces the model, as one undo step with the rest of the script
  void createMeshReplacesTheModel() {
    const QString pyramid = "[(-1,0,-1), (1,0,-1), (1,0,1), (-1,0,1), (0,1.5,0)], [(0,1,2,3), (1,0,4), (2,1,4), (3,2,4), (0,3,4)]";
    const size_t steps = window->undoSteps();
    const QString out = run("subdivide('doo-sabin')\nprint(createMesh(" + pyramid + "))\nprint(len(verts(False)), len(edges(False)), len(faces(False)))\nextrude('cubical', faces(False)[0])\n");
    QVERIFY2(out.contains("\n# 0\n") && out.contains("5 8 5"), qPrintable(out));
    QCOMPARE(faces(), 9);
    QCOMPARE(meshcheck::problems(window->mesh()).size(), size_t(0));
    QVERIFY(window->isModified());
    QCOMPARE(window->undoSteps(), steps + 1);
    window->undo();
    QCOMPARE(faces(), 6);
    window->redo();
    QCOMPARE(faces(), 9);
    // Any kind of list, and the number of open edges
    QCOMPARE(errorOf("print(createMesh(([x, y, 0.5] for y in range(3) for x in range(3)), iter([(0,1,4,3), [1,2,5,4]])))"), QString("6"));
    // The current model without the window, and a new one when there is none
    const QString script = "print = lambda *a: None\nn = dlfl.createMesh(" + pyramid + ")\nraise Exception(n, len(dlfl.faces()))\n";
    QCOMPARE(errorOutsideTheWindow(script.toUtf8().constData()), QString("Exception: (0, 5)"));
  }

  // The example of the reference page works as it stands there
  void createMeshExample() {
    QFile file(TOPMOD_REFERENCE);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QRegularExpressionMatch m = QRegularExpression("<pre>(createMesh.*?)</pre>", QRegularExpression::DotMatchesEverythingOption)
      .match(QString::fromUtf8(file.readAll()));
    QVERIFY(m.hasMatch());
    QCOMPARE(errorOf("print(" + m.captured(1).remove('\r') + ")"), QString("0"));
    QCOMPARE(faces(), 5);
  }

  void createMeshSaysWhatIsWrong_data() {
    QTest::addColumn<QString>("arguments");
    QTest::addColumn<QString>("error");
    const QString three = "[(0,0,0),(1,0,0),(0,1,0)], ";
    QTest::newRow("no points") << "5, [(0,1,2)]" << "dlfl.error: The points are not a list";
    QTest::newRow("no faces") << three + "None" << "dlfl.error: The faces are not a list";
    QTest::newRow("empty") << "[], []" << "dlfl.error: ";
    QTest::newRow("two numbers") << "[(0,0,0),(1,0)], [(0,1,2)]" << "dlfl.error: Point 1 is not three numbers";
    QTest::newRow("a word") << "[(0,0,0),(1,0,'x')], [(0,1,2)]" << "dlfl.error: Point 1 is not three numbers";
    QTest::newRow("not a number") << "[(0,0,0),(1,0,0),(0,float('nan'),0)], [(0,1,2)]" << "dlfl.error: Point 2";
    QTest::newRow("too large to be a float") << "[(0,0,10**400),(1,0,0),(0,1,0)], [(0,1,2)]" << "dlfl.error: Point 0";
    QTest::newRow("a fraction") << three + "[(0,1,2.0)]" << "dlfl.error: Face 0 is not a list of point numbers";
    QTest::newRow("a face that is a number") << three + "[(0,1,2),3]" << "dlfl.error: Face 1 is not a list of point numbers";
    QTest::newRow("a point that isn't there") << three + "[(0,1,3)]" << "dlfl.error: Face 0 uses point 3";
    QTest::newRow("negative") << three + "[(0,1,-1)]" << "dlfl.error: Face 0 uses point -1";
    QTest::newRow("huge") << three + "[(0,1,10**30)]" << "dlfl.error: Face 0 has a point number that is too large";
    QTest::newRow("two corners") << three + "[(0,1)]" << "dlfl.error: Face 0";
    QTest::newRow("three faces at an edge") << "[(0,0,0),(1,0,0),(0,1,0),(0,0,1),(0,-1,0)], [(0,1,2),(1,0,3),(0,1,4)]" << "dlfl.error: ";
    QTest::newRow("opposite directions") << "[(0,0,0),(1,0,0),(0,1,0),(0,-1,0)], [(0,1,2),(0,1,3)]" << "dlfl.error: ";
    QTest::newRow("one list") << "[(0,0,0)]" << "\nTypeError: ";
    QTest::newRow("the script's own error") << "(1/0 for i in [1]), []" << "\nZeroDivisionError: ";
  }

  void createMeshSaysWhatIsWrong() {
    QFETCH(QString, arguments);
    QFETCH(QString, error);
    const size_t steps = window->undoSteps();
    const QString told = errorOf("createMesh(" + arguments + ")");
    // Other errors end a traceback
    QVERIFY2(error.startsWith('\n') ? told.contains(error) : told.startsWith(error), qPrintable(told));
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified());
    QCOMPARE(window->undoSteps(), steps);
  }

  // surface() makes what gyroid.py and voronoi.py made in Python, which are
  // kept for this: the same faces, and points that differ in the last digits
  // only
  void surfaceAsInPython_data() {
    QTest::addColumn<QString>("script");
    QTest::addColumn<QString>("changes");
    QTest::newRow("gyroid") << "gyroid" << "";
    QTest::newRow("gyroid ball") << "gyroid" << "SHAPE='ball',RESOLUTION=25";
    QTest::newRow("voronoi") << "voronoi" << "RESOLUTION=40";
  }

  void surfaceAsInPython() {
    QFETCH(QString, script);
    QFETCH(QString, changes);
    // Runs the script's own functions, but with this surface() besides
    const QString code = QString(R"(
text = open(r'%1/python/%2.py').read()
old = {}
exec(text[:text.rindex('make()')], old)
old.update(dict(%3))
own, seen = old['surface'], []
def both(values, n, crossing):
    points, faces = own(values, n, crossing)
    new = [dlfl.surface(v, (n, n, n), 0.5, (1, 2, 3), crossing=crossing) for v in (values, array('d', values))]
    assert new[0] == new[1]
    if '%2' == 'voronoi': assert new[0] == dlfl.surface(values, [n]*3, 0.5, [1, 2, 3])
    def same(new, points, faces):
        assert [list(f) for f in new[1]] == faces and len(points) == len(new[0])
        assert max(abs(q[k] - (p[k]*0.5 + 1 + k)) for p, q in zip(points, new[0]) for k in range(3)) < 1e-12
    same(new[0], points, faces)
    same(dlfl.surface(values, (n, n, n), 0.5, (1, 2, 3), True, crossing), *old['largest_part'](points, faces))
    seen.append(len(faces))
    return points, faces
old['surface'] = both
old['%2']()
raise Exception('the same, %d faces' % seen[0])
)").arg(TOPMOD_TEST_DATA, script, changes);
    const QString error = errorOutsideTheWindow(("import dlfl\nfrom array import array\n" + code).toUtf8().constData());
    QVERIFY2(QRegularExpression("^Exception: the same, \\d{4,} faces$").match(error).hasMatch(), qPrintable(error));
  }

  void surfaceSaysWhatIsWrong_data() {
    QTest::addColumn<QString>("arguments");
    QTest::addColumn<QString>("error");
    const QString grid = "(3,3,3), 1, (0,0,0)", values = "[1]*13 + [-1] + [1]*13, ";
    QTest::newRow("no list") << "5, " + grid << "dlfl.error: The values are not a list";
    QTest::newRow("a word") << "[1]*26 + ['x'], " + grid << "dlfl.error: Value 26 is not a number";
    QTest::newRow("nan") << "[1]*26 + [float('nan')], " + grid << "dlfl.error: Value 26 is not a number";
    QTest::newRow("too few") << "[1]*26, " + grid << "dlfl.error: A grid of 3 x 3 x 3 points needs as many values; there are 26";
    QTest::newRow("array of floats") << "__import__('array').array('f', [1]*26), " + grid << "dlfl.error: A grid of 3 x 3 x 3";
    QTest::newRow("array of doubles") << "__import__('array').array('d', [1]*26), " + grid << "dlfl.error: A grid of 3 x 3 x 3";
    QTest::newRow("open") << "[-1]*27, " + grid << "dlfl.error: Value 0, on the outside of the grid, is negative";
    QTest::newRow("two sizes") << values + "(3,9), 1, (0,0,0)" << "dlfl.error: The size is not three";
    QTest::newRow("negative size") << values + "(-3,-3,3), 1, (0,0,0)" << "dlfl.error: The size is not three";
    QTest::newRow("a fraction") << values + "(3,3,3.5), 1, (0,0,0)" << "dlfl.error: The size is not three";
    QTest::newRow("flat") << "[1]*18, (3,3,2), 1, (0,0,0)" << "dlfl.error: The grid is 3 x 3 x 2 points";
    QTest::newRow("cell") << values + "(3,3,3), 0, (0,0,0)" << "dlfl.error: The size of a cell";
    QTest::newRow("position") << values + "(3,3,3), 1, (0,0)" << "dlfl.error: The position is not";
    QTest::newRow("crossing") << values + grid + ", crossing=3" << "dlfl.error: The crossing is not a function";
    QTest::newRow("a crossing that is no number") << values + grid + ", crossing=lambda i, a: 'x'" << "dlfl.error: The crossing after grid point";
    QTest::newRow("the script's own error") << values + grid + ", crossing=lambda i, a: 1/0" << "\nZeroDivisionError: ";
  }

  void surfaceSaysWhatIsWrong() {
    QFETCH(QString, arguments);
    QFETCH(QString, error);
    const QString told = errorOf("surface(" + arguments + ")");
    QVERIFY2(error.startsWith('\n') ? told.contains(error) : told.startsWith(error), qPrintable(told));
    QCOMPARE(errorOf("print([len(l) for l in surface([1]*13 + [-1] + [1]*13, (3,3,3), 1, (0,0,0))], surface([1]*27, (3,3,3), 1, (0,0,0)))"), QString("[6, 8] ([], [])"));
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified());
  }

  // tubes() makes the bars that voronoi.py made in Python: the same shape
  void tubesAsInPython() {
    const char *code = R"(
import dlfl
text = open(r')" TOPMOD_TEST_DATA R"(/python/voronoi.py').read()
old = {}
exec(text[:text.rindex('make()')], old)
points, faces = old['voronoi']()
r, size = old['RADIUS'], old['SIZE']
new = dlfl.tubes([(a, b, r) for a, b in old['frame_edges'](size/2 - r)], size/old['RESOLUTION'], blend=0)
assert [list(f) for f in new[1]] == faces and len(points) == len(new[0])
raise Exception('%d faces, %.0e apart' % (len(faces), max(abs(a - b) for p, q in zip(points, new[0]) for a, b in zip(p, q))))
)";
    const QString error = errorOutsideTheWindow(code);
    const QRegularExpressionMatch m = QRegularExpression("^Exception: (\\d{4,}) faces, (\\S+) apart$").match(error);
    QVERIFY2(m.hasMatch() && m.captured(2).toDouble() < 1e-9, qPrintable(error));
  }

  void tubesSaysWhatIsWrong_data() {
    QTest::addColumn<QString>("arguments");
    QTest::addColumn<QString>("error");
    const QString line = "[((0,0,0),(1,0,0),0.2)], ";
    const QString shape = "dlfl.error: Line 0 is not two points (x, y, z) and one or two radiuses";
    QTest::newRow("no list") << "5, 1" << "dlfl.error: The lines are not a list";
    QTest::newRow("empty") << "[], 1" << "dlfl.error: There are no lines";
    QTest::newRow("no radius") << "[((0,0,0),(1,0,0))], 0.1" << shape;
    QTest::newRow("a flat point") << "[((0,0,0),(1,0),1)], 0.1" << shape;
    QTest::newRow("a word") << "[((0,0,0),(1,0,0),1,'x')], 0.1" << shape;
    QTest::newRow("too thin") << line + "0.25" << "dlfl.error: Line 0 is too thin for this grid: its radius is 0.2, and a cell 0.25. Use a radius of at least 0.25";
    QTest::newRow("cell") << line + "0" << "dlfl.error: The size of a cell";
    QTest::newRow("blend") << line + "0.1, 'much'" << "dlfl.error: The rounding is not a number";
    QTest::newRow("negative blend") << line + "0.1, -1" << "dlfl.error: The rounding must be 0 or more";
  }

  void tubesSaysWhatIsWrong() {
    QFETCH(QString, arguments);
    QFETCH(QString, error);
    const QString told = errorOf("tubes(" + arguments + ")");
    QVERIFY2(told.startsWith(error), qPrintable(told));
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified());
  }

  // The examples of the reference page work as they stand there
  void referenceExamples_data() {
    QTest::addColumn<QString>("command");
    QTest::addColumn<int>("faces");
    QTest::newRow("surface") << "surface" << 842;
    QTest::newRow("tubes") << "tubes" << 1398;
    QTest::newRow("values") << "values" << 6;
  }

  void referenceExamples() {
    QFETCH(QString, command);
    QFile file(TOPMOD_REFERENCE);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString page = QString::fromUtf8(file.readAll()).section("<a name=\"" + command + "\">", 1);
    const QString code = page.section("<pre>", 1, 1).section("</pre>", 0, 0).replace("&lt;", "<").replace("&gt;", ">").replace("&amp;", "&");
    run(code);
    QTEST(faces(), "faces");
    QCOMPARE(DLFL::countOpenEdges(window->mesh()), size_t(0));
  }

  // values() gives the defaults, or what the window sets. The example of the
  // reference page has a value of each type.
  void valuesOfAGenerator() {
    QFile file(TOPMOD_REFERENCE);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString script = QString::fromUtf8(file.readAll()).section("<a name=\"values\">", 1).section("<pre>", 1, 1).section("</pre>", 0, 0);
    Shapes::Description description;
    bool found = false;
    QCOMPARE(QString::fromStdString(Shapes::readDescription(script.toStdString(), description, found)), QString());
    QVERIFY(found);
    QCOMPARE(QString::fromStdString(description.group), QString("Structural"));
    QCOMPARE(int(description.values.size()), 4);
    run(script);
    const QString print = "print(values(GENERATOR))";
    QCOMPARE(errorOf(print), QString("{'shape': 'Box', 'height': 1.5, 'sides': 4, 'turned': False}"));
    // The window reads what the script reads
    Shapes::Settings settings = description.standard();
    const auto unset = qScopeGuard([]() { PyDLFL::setValues(nullptr); });
    PyDLFL::setValues(&settings);
    QCOMPARE(errorOf(print), QString("{'shape': 'Box', 'height': 1.5, 'sides': 4, 'turned': False}"));
    settings["shape"] = std::string("Pyramid");
    settings["sides"] = 7;
    settings["turned"] = 1;
    settings["other"] = 3; // of another script
    PyDLFL::setValues(&settings);
    QCOMPARE(errorOf(print), QString("{'shape': 'Pyramid', 'height': 1.5, 'sides': 7, 'turned': True}"));
    run("make()");
    QCOMPARE(faces(), 8);
    QCOMPARE(meshcheck::problems(window->mesh()).size(), size_t(0));
    settings["sides"] = 2;
    PyDLFL::setValues(&settings);
    QCOMPARE(errorOf("values(GENERATOR)"), QString("dlfl.error: Sides must be from 3 to 100, not 2"));
    PyDLFL::setValues(nullptr);
    QCOMPARE(errorOf(print), QString("{'shape': 'Box', 'height': 1.5, 'sides': 4, 'turned': False}"));
    run("make()");
    QCOMPARE(faces(), 6);

    QCOMPARE(errorOf("values(5)"), QString("dlfl.error: GENERATOR is not a { } with \"values\""));
    QCOMPARE(errorOf("values({'values': [{'name': 'a'}]})"), QString("dlfl.error: Value 1 (\"a\") has no \"label\""));
    QVERIFY(errorOf("values({'values': [{'name': print}]})").startsWith("dlfl.error: GENERATOR has something in it"));
    QVERIFY(errorOf("values({5: []})").startsWith("dlfl.error: GENERATOR has a name that is not a text"));
    QVERIFY(errorOf("values({'values': 10**400})").startsWith("dlfl.error: GENERATOR has a number that is too large"));
    QVERIFY(errorOf("a = []; a.append(a); values({'values': a})").startsWith("dlfl.error: GENERATOR has something in it"));
  }

  // The scripts in scripts/generators, as they are
  void generators_data() {
    QTest::addColumn<QString>("name");
    int row = 0;
    bool any = false;
    for ( const QString& name : QDir(TOPMOD_SCRIPTS "/generators").entryList({ "*.py" }, QDir::Files, QDir::Name) )
      if ( inThisPart(row++) ) {
        QTest::newRow(qPrintable(name)) << name;
        any = true;
      }
    if ( !any ) QSKIP("More parts than generators");
  }

  void generators() {
    QFETCH(QString, name);
    std::string first;
    for ( int run = 0; run < 2; run++ ) {
      window->loadCube();
      const size_t steps = window->undoSteps();
      QElapsedTimer timer;
      timer.start();
      window->runScript(TOPMOD_SCRIPTS "/generators/" + name);
      qInfo("%s: %.1f s, %d faces", qPrintable(name), timer.elapsed()/1000.0, faces());
      const QString shown = history->toPlainText().section('\n', -3);
      QVERIFY2(shown.contains(" 0 open edges"), qPrintable(shown));
      QVERIFY(faces() > 1000 && faces() < 60000);
      QCOMPARE(window->undoSteps(), steps + 1);

      // The same model each time
      StringStream mesh, materials;
      window->mesh().writeDLFL(mesh, materials);
      if ( run == 0 ) { first = mesh.str(); continue; }
      QVERIFY2(mesh.str() == first, "the second run gives another model");
    }

    QCOMPARE(modelProblem(1), QString());
    QCOMPARE(fileProblem(), QString());

    // One undo step
    window->undo();
    QCOMPARE(faces(), 6);
    // The commands still have their names in the script editor
    QCOMPARE(errorOf("print(len(faces(False)), len(edges(False)), len(verts(False)))"), QString("6 12 8"));
  }

  // The generators make the shape that they made before surface() was in C++
  void generatorsAsBefore_data() {
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("now");
    QTest::newRow("gyroid") << "gyroid.py" << "tpms.py";
    QTest::newRow("voronoi") << "voronoi.py" << "voronoi.py";
  }

  void generatorsAsBefore() {
    QFETCH(QString, before);
    QFETCH(QString, now);
    std::vector<Vector3d> points[2];
    std::vector<std::vector<size_t>> corners[2];
    const QString files[2] = { TOPMOD_TEST_DATA "/python/" + before, TOPMOD_SCRIPTS "/generators/" + now };
    for ( int i = 0; i < 2; i++ ) {
      window->loadCube();
      window->runScript(files[i]);
      QVERIFY(faces() > 1000);
      std::map<DLFLVertexPtr, size_t> number;
      DLFLObject& o = window->mesh();
      for ( auto v = o.beginVertex(); v != o.endVertex(); ++v ) { number[*v] = points[i].size(); points[i].push_back((*v)->coords); }
      for ( auto f = o.beginFace(); f != o.endFace(); ++f ) {
        DLFLFaceVertexPtrArray around;
        (*f)->getCorners(around);
        corners[i].push_back({});
        for ( const DLFLFaceVertexPtr c : around ) corners[i].back().push_back(number[c->vertex]);
      }
    }
    QVERIFY(corners[0] == corners[1]);
    QCOMPARE(points[0].size(), points[1].size());
    for ( size_t i = 0; i < points[0].size(); i++ ) QVERIFY(norm(points[0][i] - points[1][i]) < 1e-9);
  }

  // The script of the package tests, which runs the generators of the package;
  // here those of the source
  void packageCheck() {
    const QString out = dir.filePath("check.json");
    qputenv("TOPMOD_CHECK_RESULT", QFile::encodeName(out));
    run("import sys, os\nold_prefix = sys.prefix\nsys.prefix = os.path.dirname(r'" TOPMOD_SCRIPTS "')\n"
        "os.environ['TOPMOD_CHECK_RESULT'] = r'" + out + "'\n");
    window->runScript(TOPMOD_PACKAGE_CHECK);
    const QString shown = history->toPlainText().right(1500);
    run("sys.prefix = old_prefix");
    QFile file(out);
    QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(shown));
    const QJsonObject result = QJsonDocument::fromJson(file.readAll()).object();
    const QStringList names = QDir(TOPMOD_SCRIPTS "/generators").entryList({ "*.py" }, QDir::Files, QDir::Name);
    QVERIFY(names.size() >= 5);
    QCOMPARE(result["generators"].toVariant().toStringList(), names);
    for ( const QString& name : names ) {
      const QJsonObject made = result["made"].toObject()[name].toObject();
      QVERIFY2(!made.contains("error"), qPrintable(name + ": " + made["error"].toString()));
      QCOMPARE(made["open_edges"].toInt(-1), 0);
      QVERIFY(made["faces"].toInt() > 50);
      QCOMPARE(made["faces"].toInt(), made["made"].toInt());
    }
  }

  // The Generators menu lists the scripts of its folder and runs one: it asks
  // about unsaved changes first, and one Undo brings the old model back
  void generatorsMenu() {
    QMenu *menu = nullptr;
    for ( const QAction *a : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( a->text().remove('&') == "Generators" ) menu = a->menu();
    QVERIFY(menu);
    const auto texts = [menu]() {
      QStringList list;
      for ( const QAction *a : menu->actions() ) list << a->text();
      return list;
    };
    // The test program has no scripts next to it
    QCOMPARE(texts(), QStringList("No generators found"));
    QVERIFY(!menu->actions().first()->isEnabled());

    QVERIFY(QDir(dir.path()).mkpath("generators"));
    const auto write = [&](const QString& name, const QByteArray& text) {
      QFile file(dir.filePath("generators/" + name));
      return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
    };
    QVERIFY(write("a_tetra.py", "from dlfl import *\ncreateMesh([(0,0,0),(1,0,0),(0,1,0),(0,0,1)], [(0,2,1),(0,1,3),(1,2,3),(0,3,2)])\nsubdivideFace(faces(False)[0], 0)\n"));
    QVERIFY(write("Broken.py", "from dlfl import *\ncreateMesh([(0,0,0)], [(0,1,2)])\n"));
    QVERIFY(write("readme.txt", "not a script"));
    window->setGeneratorsFolder(dir.filePath("generators"));
    QCOMPARE(texts(), QStringList({ "A tetra", "Broken" }));
    QVERIFY(write("later.py", "from dlfl import *\n"));
    emit menu->aboutToShow();
    QCOMPARE(texts(), QStringList({ "A tetra", "Broken", "Later" }));

    // Unsaved changes: Cancel keeps everything, No goes on
    QCOMPARE(errorOf("subdivide('doo-sabin')"), QString());
    QVERIFY(window->isModified());
    const int before = faces();
    const size_t steps = window->undoSteps();
    int asked = 0;
    QMessageBox::StandardButton answer = QMessageBox::Cancel;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&]() {
      if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) { asked++; box->button(answer)->click(); }
    });
    timer.start(20);
    menu->actions()[0]->trigger();
    QCOMPARE(asked, 1);
    QCOMPARE(faces(), before);
    QCOMPARE(window->undoSteps(), steps);
    answer = QMessageBox::No;
    menu->actions()[0]->trigger();
    QCOMPARE(asked, 2);
    QCOMPARE(faces(), 6); // 3 triangles in place of one of 4
    QCOMPARE(int(window->mesh().num_vertices()), 5);
    QVERIFY(!QApplication::overrideCursor());
    // The faces, and the shortcut for the edges that is set in the Preferences
    const auto told = [this]() { return static_cast<QMainWindow*>(window)->statusBar()->currentMessage(); };
    QCOMPARE(told(), QString("The model has 6 faces. W hides the edges"));
    // A name of its own, which Save asks about, and one undo step
    QCOMPARE(window->curFile, QString("a_tetra.obj"));
    QVERIFY(window->isModified());
    QVERIFY(!window->hasOwnFile());
    QCOMPARE(window->undoSteps(), steps + 1);
    window->undo();
    QCOMPARE(faces(), before);
    QCOMPARE(window->curFile, QString("cube.obj"));
    QAction *edges = nullptr;
    for ( QAction *a : window->findChildren<QAction*>() ) if ( a->text().remove('&') == "Show Wireframe" ) edges = a;
    QVERIFY(edges && edges->isChecked());
    const QKeySequence w = edges->shortcut();
    edges->setShortcut(QKeySequence("Ctrl+Alt+7"));
    menu->actions()[0]->trigger();
    QCOMPARE(told(), "The model has 6 faces. " + QKeySequence("Ctrl+Alt+7").toString(QKeySequence::NativeText) + " hides the edges");
    edges->setShortcut(w);
    edges->trigger(); // hides them
    menu->actions()[0]->trigger();
    QCOMPARE(told(), QString("The model has 6 faces. W shows the edges"));
    edges->trigger();
    edges->setShortcut(QKeySequence());
    menu->actions()[0]->trigger();
    QCOMPARE(told(), QString("The model has 6 faces"));
    edges->setShortcut(w);
    for ( int i = 0; i < 3; i++ ) window->undo();
    QCOMPARE(faces(), before);
    static_cast<QMainWindow*>(window)->statusBar()->clearMessage();

    // A generator that fails changes nothing, and the next script isn't one
    window->setModified(false);
    asked = 0;
    menu->actions()[1]->trigger();
    QCOMPARE(asked, 0);
    QVERIFY2(!told().contains("faces"), qPrintable(told()));
    QCOMPARE(faces(), before);
    QVERIFY(!window->isModified());
    QVERIFY2(history->toPlainText().section('\n', -4).contains("dlfl.error") || history->toPlainText().section('\n', -4).contains("error: Face 0"), qPrintable(history->toPlainText().section('\n', -6)));
    QCOMPARE(errorOf("dual()"), QString());
    QCOMPARE(window->curFile, QString("cube.obj"));
    window->setGeneratorsFolder(QString());
  }

  // The generators as they are, from the menu to the model
  void createsFromTheMenu() {
    window->setGeneratorsFolder(TOPMOD_SCRIPTS "/generators");
    QMenu *menu = menuCalled("Generators");
    QVERIFY(menu);
    QStringList texts;
    for ( const QAction *group : menu->actions() ) {
      QVERIFY(group->menu());
      for ( const QAction *a : group->menu()->actions() ) texts << group->text() + ": " + a->text();
    }
    QCOMPARE(texts, QStringList({ "Mathematical: Fractals", "Mathematical: Minimal Surfaces", "Growth: Branching", "Structural: Lattice", "Structural: Voronoi Frame" }));
    const size_t steps = window->undoSteps();
    menu->actions()[0]->menu()->actions()[0]->trigger();
    QCOMPARE(faces(), 6);
    QWidget *page = window->mToolOptionsStackedWidget->currentWidget();
    page->findChild<QSpinBox*>("level")->setValue(2);
    QPushButton *create = nullptr;
    for ( QPushButton *b : page->findChildren<QPushButton*>() ) if ( b->text() == "Create" ) create = b;
    QVERIFY(create);
    create->click();
    QCOMPARE(faces(), 1056);
    page->findChild<QComboBox*>("fractal")->setCurrentText("Sierpinski tetrahedron");
    page->findChild<QCheckBox*>("joined")->setChecked(true);
    create->click();
    QCOMPARE(faces(), 154);
    QCOMPARE(window->undoSteps(), steps + 2);
    QCOMPARE(window->curFile, QString("fractals.obj"));
    window->undo();
    QCOMPARE(faces(), 1056);
    window->undo();
    QCOMPARE(faces(), 6);
    window->mToolOptionsDockWidget->hide();
    window->setGeneratorsFolder(QString());
  }

  // The generators of TopMod27 in every language; the script gets its own words
  void generatorsInEveryLanguage() {
    const auto back = qScopeGuard([this]() { window->setGeneratorsFolder(QString()); window->setLanguageEnglish(); });
    const QDir folder(QString(TOPMOD_SCRIPTS) + "/generators");
    const QStringList names = folder.entryList({ "*.py" }, QDir::Files);
    QCOMPARE(names.size(), 5);
    QSet<QString> used, known;
    for ( const char *text : generatorTexts() ) known << text;
    // Choosing each of them makes its page, which has its texts
    window->setModified(false);
    window->setGeneratorsFolder(folder.path());
    QMenu *menu = nullptr;
    for ( const QAction *a : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( a->text().remove('&') == "Generators" ) menu = a->menu();
    QVERIFY(menu);
    const auto choices = [menu]() {
      QList<QAction*> list;
      for ( QMenu *m : menu->findChildren<QMenu*>(Qt::FindDirectChildrenOnly) ) list << m->actions();
      return list;
    };
    QCOMPARE(choices().size(), 5);
    QDockWidget *dock = nullptr;
    GeneratorOptions *page = nullptr;
    for ( const char *title : { "Branching", "Fractals", "Lattice", "Voronoi Frame", "Minimal Surfaces" } ) {
      for ( QAction *a : choices() ) if ( a->text() == title ) { a->trigger(); break; }
      page = nullptr;
      for ( GeneratorOptions *p : window->findChildren<GeneratorOptions*>() ) if ( p->isVisible() ) page = p;
      QVERIFY2(page && page->windowTitle() == title, title);
      const Shapes::Description d = page->description();
      std::vector<std::string> texts{ d.title, d.group, d.help };
      for ( const Shapes::Value& v : d.values ) {
        texts.insert(texts.end(), { v.label, v.help });
        texts.insert(texts.end(), v.choices.begin(), v.choices.end());
      }
      for ( const std::string& text : texts ) if ( !text.empty() ) used << QString::fromStdString(text);
    }
    // GeneratorTexts.cc has these, and no others
    QCOMPARE(QStringList((used - known).values()).join('\n'), QString());
    QCOMPARE(QStringList((known - used).values()).join('\n'), QString());

    for ( QWidget *w = page; w && !dock; w = w->parentWidget() ) dock = qobject_cast<QDockWidget*>(w);
    QVERIFY(dock);
    const struct { void (MainWindow::*choose)(); const char *surface, *shell; } languages[] = {
      { &MainWindow::setLanguageGerman, "Minimalfl\xc3\xa4" "chen", "Schale" }, { &MainWindow::setLanguageSpanish, "Superficies m\xc3\xadnimas", "C\xc3\xa1scara" },
      { &MainWindow::setLanguageFrench, "Surfaces minimales", "Coque" }, { &MainWindow::setLanguageItalian, "Superfici minime", "Guscio" },
      { &MainWindow::setLanguageHindi, nullptr, nullptr } };
    // The last page was made in English, and changes with the language
    QComboBox *style = nullptr;
    for ( QComboBox *box : page->findChildren<QComboBox*>() ) if ( box->findText("Shell") >= 0 ) style = box;
    QVERIFY(style);
    style->setCurrentIndex(1);
    const auto settings = page->settings();
    for ( const auto& language : languages ) {
      (window->*language.choose)();
      QCoreApplication::processEvents();
      QStringList same;
      for ( const QString& text : used ) if ( generatorText(text.toStdString()) == text ) same << text;
      QVERIFY2(same.size() <= 10, qPrintable(same.join(" | ")));
      for ( const QString& text : same ) QVERIFY2(text.size() < 12, qPrintable(text));
      QCOMPARE(page->windowTitle(), generatorText("Minimal Surfaces"));
      QVERIFY2(dock->windowTitle().endsWith(generatorText("Minimal Surfaces")), qPrintable(dock->windowTitle()));
      QCOMPARE(style->itemText(0), generatorText("Shell"));
      if ( language.surface ) { QCOMPARE(page->windowTitle(), QString::fromUtf8(language.surface)); QCOMPARE(style->itemText(0), QString::fromUtf8(language.shell)); }
      QVERIFY(style->itemText(0) != "Shell");
      // What is chosen, and what the script gets
      QCOMPARE(style->currentIndex(), 1);
      QVERIFY(page->settings() == settings);
      // The menu, when it opens
      emit menu->aboutToShow();
      QStringList titles;
      for ( QAction *a : choices() ) titles << a->text();
      QCOMPARE(titles.size(), 5);
      for ( const char *title : { "Minimal Surfaces", "Fractals", "Branching", "Lattice", "Voronoi Frame" } )
        QVERIFY2(titles.contains(generatorText(title)), title);
      QCOMPARE(menu->findChild<QMenu*>("Growth")->title(), generatorText("Growth"));
    }
    window->setLanguageEnglish();
    QCoreApplication::processEvents();
    QCOMPARE(page->windowTitle(), QString("Minimal Surfaces"));
    QCOMPARE(style->itemText(0), QString("Shell"));
  }

  // The menu in groups, by what the scripts say: the known groups first, then
  // others, and scripts without one under a line
  void generatorGroups() {
    QTemporaryDir folder;
    const auto write = [&](const QString& name, const QString& entries) {
      QFile file(folder.filePath(name));
      return file.open(QIODevice::WriteOnly) && file.write(("# " + name + "\nGENERATOR = {" + entries + "}\n").toUtf8()) > 0;
    };
    QMenu *menu = menuCalled("Generators");
    QVERIFY(menu);
    const auto texts = [](const QMenu *of) {
      QStringList list;
      for ( const QAction *a : of->actions() ) list << (a->isSeparator() ? "-" : a->text());
      return list;
    };
    QVERIFY(write("plain.py", "'values': []"));
    window->setGeneratorsFolder(folder.path());
    QCOMPARE(texts(menu), QStringList("Plain")); // no line above it
    QVERIFY(write("z.py", "'values': [], 'group': 'Structural'") && write("y.py", "'values': [], 'group': 'Mathematical', 'title': 'A & B'"));
    QVERIFY(write("x.py", "'values': [], 'group': 'Mathematical'") && write("a.py", "'values': [], 'group': 'Animals'"));
    QVERIFY(write("wrong.py", "'group': 'Growth'"));
    emit menu->aboutToShow();
    QCOMPARE(texts(menu), QStringList({ "Mathematical", "Structural", "Animals", "-", "Plain", "Wrong" }));
    QCOMPARE(texts(menu->actions()[0]->menu()), QStringList({ "A && B", "X" }));
    QCOMPARE(texts(menu->actions()[2]->menu()), QStringList("A"));
    emit menu->aboutToShow();
    QCOMPARE(texts(menu).size(), 6);

    // A wrong list: a message, and nothing else
    QString told;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&told]() {
      if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) { told = box->text(); box->close(); }
    });
    timer.start(20);
    const QString before = history->toPlainText();
    menu->actions().last()->trigger();
    QVERIFY2(told.contains("wrong.py") && told.contains("GENERATOR has no \"values\""), qPrintable(told));
    QCOMPARE(history->toPlainText(), before);
    QCOMPARE(faces(), 6);
    window->setGeneratorsFolder(QString());
  }

  // The values of a generator in the Tool Options window, and the buttons
  // Create and Defaults
  void generatorWindow() {
    QTemporaryDir folder;
    const QString fileName = folder.filePath("prism.py");
    const auto write = [&](const QByteArray& more = QByteArray()) {
      QFile file(fileName);
      return file.open(QIODevice::WriteOnly) && file.write("from dlfl import createMesh, subdivideFace, faces, values\nGENERATOR = {'title': 'Prism', 'help': 'Bars.', 'values': [\n" + more +
        "{'name': 'sides', 'label': 'Sides', 'type': 'whole number', 'default': 5, 'min': 0, 'max': 300000, 'help': 'How <many>'},\n"
        "{'name': 'height', 'label': 'Height', 'type': 'number', 'default': 0.0625, 'min': 0.01, 'max': 3, 'help': ''},\n"
        "{'name': 'way', 'label': 'Way', 'type': 'choice', 'choices': ['x', 'y'], 'default': 'y', 'help': ''},\n"
        "{'name': 'late', 'label': 'Late', 'type': 'yes/no', 'default': False, 'help': ''}]}\n"
        "def make():\n  v = values(GENERATOR)\n  n, h = v['sides'], v['height']\n"
        "  if n < 3: raise ValueError('Not with %d sides' % n)\n"
        "  createMesh([(i, i*i/n, z) for z in (0, h) for i in range(n)], [range(n-1, -1, -1), range(n, 2*n)] + [(i, (i+1)%n, n+(i+1)%n, n+i) for i in range(n)])\n"
        "  if v['late']: subdivideFace(99999999)\n"
        "make()\n") > 0;
    };
    QVERIFY(write());
    window->setGeneratorsFolder(folder.path());
    QMenu *menu = menuCalled("Generators");
    QVERIFY(menu);
    const size_t steps = window->undoSteps();
    QStringList told;
    QMessageBox::StandardButton answer = QMessageBox::Cancel;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&]() {
      if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) {
        told << box->text();
        if ( box->button(answer) ) box->button(answer)->click(); else box->close();
      }
    });
    timer.start(20);

    // Choosing it only shows the values
    window->mToolOptionsDockWidget->hide();
    window->mScriptEditorDockWidget->hide();
    QCOMPARE(menu->actions()[0]->text(), QString("Prism"));
    menu->actions()[0]->trigger();
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified() && told.isEmpty());
    QVERIFY(window->mToolOptionsDockWidget->isVisible());
    QCoreApplication::processEvents();
    QVERIFY(window->screen()->availableGeometry().contains(window->mToolOptionsDockWidget->frameGeometry()));
    QCOMPARE(window->mToolOptionsDockWidget->windowTitle(), QString("Tool Options - Prism"));
    QWidget *page = window->mToolOptionsStackedWidget->currentWidget();
    QSpinBox *sides = page->findChild<QSpinBox*>("sides");
    QDoubleSpinBox *height = page->findChild<QDoubleSpinBox*>("height");
    QComboBox *way = page->findChild<QComboBox*>("way");
    QCheckBox *late = page->findChild<QCheckBox*>("late");
    QVERIFY(sides && height && way && late);
    QCOMPARE(sides->value(), 5);
    QCOMPARE(height->value(), 0.0625);
    QCOMPARE(way->currentText(), QString("y"));
    QVERIFY(sides->toolTip().contains("How &lt;many&gt;"));
    const auto button = [&page](const QString& text) -> QPushButton* {
      for ( QPushButton *b : page->findChildren<QPushButton*>() ) if ( b->text() == text ) return b;
      return nullptr;
    };
    const auto create = [&]() { QTest::mouseClick(button("Create"), Qt::LeftButton); };
    QVERIFY(button("Create") && button("Defaults"));

    // The first Create asks about unsaved changes
    run("dual()");
    QCOMPARE(faces(), 8);
    create();
    QCOMPARE(told.size(), 1);
    QVERIFY(told[0].contains("has been modified"));
    QCOMPARE(faces(), 8);
    answer = QMessageBox::No;
    create();
    QCOMPARE(told.size(), 2);
    QCOMPARE(faces(), 7);
    QCOMPARE(window->undoSteps(), steps + 2);
    QCOMPARE(window->curFile, QString("prism.obj"));
    QVERIFY(window->isModified());
    QVERIFY(!window->mScriptEditorDockWidget->isVisible());
    // Not again, as long as the model is what it made; each is one step
    sides->setValue(8);
    height->setValue(2);
    create();
    QCOMPARE(told.size(), 2);
    QCOMPARE(faces(), 10);
    QCOMPARE(window->undoSteps(), steps + 3);
    window->undo();
    QCOMPARE(faces(), 7);
    window->redo();
    QCOMPARE(faces(), 10);
    create();
    QCOMPARE(told.size(), 2);
    // Changed by a tool: it asks. After an undo of that change it doesn't.
    run("dual()");
    answer = QMessageBox::Cancel;
    create();
    QCOMPARE(told.size(), 3);
    window->undo();
    create();
    QCOMPARE(told.size(), 3);
    QCOMPARE(faces(), 10);

    // Values that don't go together: the script's own message, no change
    size_t now = window->undoSteps();
    sides->setValue(2);
    create();
    QCOMPARE(told.size(), 4);
    QCOMPARE(told.last(), QString("Not with 2 sides"));
    QCOMPARE(faces(), 10);
    QCOMPARE(window->undoSteps(), now);
    // Also when it fails after it made the model
    sides->setValue(9);
    late->setChecked(true);
    create();
    QCOMPARE(told.size(), 5);
    QVERIFY2(told.last().contains("99999999"), qPrintable(told.last()));
    QCOMPARE(faces(), 10);
    QCOMPARE(window->undoSteps(), now);
    late->setChecked(false);
    // The model is still what it made
    create();
    QCOMPARE(told.size(), 5);
    QCOMPARE(faces(), 11);

    // More than 200,000 faces: it asks first
    now = window->undoSteps();
    sides->setValue(199999);
    create();
    QCOMPARE(told.size(), 6);
    QVERIFY2(told.last().contains("200") && told.last().contains("001 faces"), qPrintable(told.last()));
    QCOMPARE(faces(), 11);
    QCOMPARE(window->undoSteps(), now);
    QVERIFY(!QApplication::overrideCursor());

    // The values stay when another tool is chosen, and when the script gets
    // another value; Defaults sets them back and leaves the model alone
    sides->setValue(12);
    way->setCurrentText("x");
    window->setToolOptions(window->mToolOptionsStackedWidget->widget(0));
    menu->actions()[0]->trigger();
    QCOMPARE(window->mToolOptionsStackedWidget->currentWidget(), page);
    QCOMPARE(sides->value(), 12);
    QVERIFY(write("{'name': 'more', 'label': 'More', 'type': 'number', 'default': 1, 'min': 0, 'max': 3, 'help': ''},\n"));
    menu->actions()[0]->trigger();
    page = window->mToolOptionsStackedWidget->currentWidget();
    QVERIFY(page->findChild<QDoubleSpinBox*>("more"));
    QCOMPARE(page->findChild<QSpinBox*>("sides")->value(), 12);
    QCOMPARE(page->findChild<QComboBox*>("way")->currentText(), QString("x"));
    create();
    QCOMPARE(faces(), 14);
    QTest::mouseClick(button("Defaults"), Qt::LeftButton);
    QCOMPARE(page->findChild<QSpinBox*>("sides")->value(), 5);
    QCOMPARE(page->findChild<QComboBox*>("way")->currentText(), QString("y"));
    QCOMPARE(faces(), 14);

    // As a script it takes the defaults
    window->runScript(fileName);
    QCOMPARE(faces(), 7);
    window->mToolOptionsDockWidget->hide();
    window->setGeneratorsFolder(QString());
    QCOMPARE(told.size(), 6);
  }

  // After Create the whole model fills most of the view, seen from the same
  // direction; clicked again for about the same size, the camera stays
  void createShowsTheWholeModel() {
    QTemporaryDir folder;
    for ( const QString name : { "box.py", "other.py" } ) {
      QFile file(folder.filePath(name));
      QVERIFY(file.open(QIODevice::WriteOnly));
      QVERIFY(file.write("from dlfl import createMesh, values\nGENERATOR = {'values': [\n"
        "{'name': 'x', 'label': 'X', 'type': 'number', 'default': 2, 'min': 0, 'max': 100, 'help': ''},\n"
        "{'name': 'y', 'label': 'Y', 'type': 'number', 'default': 2, 'min': 0, 'max': 100, 'help': ''},\n"
        "{'name': 'at', 'label': 'At', 'type': 'number', 'default': 0, 'min': 0, 'max': 100, 'help': ''}]}\n"
        "def make():\n  v = values(GENERATOR)\n  x, y, at = v['x']/2, v['y']/2, v['at']\n"
        "  if x == 0: return createMesh([], [])\n"
        "  createMesh([(at+i*x, j*y, k*x) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)],\n"
        "    [(0,1,3,2), (4,6,7,5), (0,4,5,1), (2,3,7,6), (0,2,6,4), (1,5,7,3)])\nmake()\n") > 0);
    }
    GLWidget *view = window->getActive();
    struct Camera {
      GLdouble model[16], proj[16];
      bool operator==(const Camera& c) const { return std::equal(model, model + 16, c.model) && std::equal(proj, proj + 16, c.proj); }
    };
    const auto camera = [view]() { Camera c; GLint size[4]; view->getView(c.model, c.proj, size); return c; };
    // How much of the view the model fills in its width or height, 1 being
    // all, or 100 if a part of it is out of sight in front or behind
    const auto filled = [&]() {
      const Camera c = camera();
      double most = 0;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) {
        const Vector3d p = (*v)->getCoords();
        double eye[4], clip[4];
        for ( int i = 0; i < 4; i++ ) eye[i] = c.model[i]*p[0] + c.model[4 + i]*p[1] + c.model[8 + i]*p[2] + c.model[12 + i];
        for ( int i = 0; i < 4; i++ ) clip[i] = c.proj[i]*eye[0] + c.proj[4 + i]*eye[1] + c.proj[8 + i]*eye[2] + c.proj[12 + i]*eye[3];
        if ( clip[3] <= 0 || std::fabs(clip[2]) > clip[3] ) return 100.0;
        most = qMax(most, qMax(std::fabs(clip[0]), std::fabs(clip[1]))/clip[3]);
      }
      return most;
    };
    const auto sameDirection = [](const Camera& a, const Camera& b) {
      for ( int column = 0; column < 3; column++ )
        for ( int row = 0; row < 3; row++ )
          if ( std::fabs(a.model[4*column + row] - b.model[4*column + row]) > 1e-5 ) return false;
      return true;
    };
    const auto isFilled = [&]() { const double f = filled(); if ( std::fabs(f - 0.8) > 0.001 ) qInfo("filled: %g", f); return std::fabs(f - 0.8) <= 0.001; };

    window->setGeneratorsFolder(folder.path());
    QMenu *menu = menuCalled("Generators");
    QCOMPARE(menu->actions().size(), 2);
    menu->actions()[0]->trigger();
    QWidget *page = window->mToolOptionsStackedWidget->currentWidget();
    const auto set = [&page](const char *name, double value) { page->findChild<QDoubleSpinBox*>(name)->setValue(value); };
    const auto create = [&page]() {
      for ( QPushButton *b : page->findChildren<QPushButton*>() ) if ( b->text() == "Create" ) b->click();
    };
    // Another direction than at the start
    const auto turn = [view]() {
      const QPoint middle = view->rect().center();
      QTest::mousePress(view, Qt::MiddleButton, Qt::NoModifier, middle);
      const QPointF to = middle + QPoint(70, 40);
      QMouseEvent move(QEvent::MouseMove, to, view->mapToGlobal(to), Qt::NoButton, Qt::MiddleButton, Qt::NoModifier);
      QCoreApplication::sendEvent(view, &move);
      QTest::mouseRelease(view, Qt::MiddleButton, Qt::NoModifier, middle + QPoint(70, 40));
    };
    view->resetCamera();
    const Camera start = camera();
    turn();
    const Camera turned = camera();
    QVERIFY(!sameDirection(start, turned));
    create();
    QVERIFY(isFilled());
    QVERIFY(sameDirection(turned, camera()));

    // Again, and about as large: the camera stays where the user has it
    view->zoomIn();
    const Camera zoomed = camera();
    create();
    QVERIFY(camera() == zoomed);
    set("x", 2.2);
    create();
    QVERIFY(camera() == zoomed);
    run("dual()");
    window->setModified(false);
    create();
    QVERIFY(camera() == zoomed);

    // Another size, shape or place
    struct Box { double x, y, at; };
    for ( const Box& box : { Box{ 3, 2, 0 }, Box{ 100, 100, 0 }, Box{ 0.02, 0.02, 0 }, Box{ 1, 40, 0 }, Box{ 40, 1, 0 }, Box{ 2, 2, 0 }, Box{ 2, 2, 90 } } ) {
      set("x", box.x); set("y", box.y); set("at", box.at);
      create();
      QVERIFY2(isFilled(), qPrintable(QString("%1 x %2 at %3").arg(box.x).arg(box.y).arg(box.at)));
      QVERIFY(sameDirection(turned, camera()));
    }

    // The first one after another model, and the first one of another generator
    view->resetCamera();
    window->setModified(false);
    window->loadCube();
    create();
    QVERIFY(isFilled());
    view->zoomOut();
    window->setModified(false);
    menu->actions()[1]->trigger();
    page = window->mToolOptionsStackedWidget->currentWidget();
    set("at", 90);
    create();
    QVERIFY(isFilled());

    // Values without a surface: it says so, and nothing changes
    QString told;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&told]() {
      if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) { told = box->text(); box->close(); }
    });
    timer.start(20);
    const Camera before = camera();
    const size_t steps = window->undoSteps();
    set("x", 0);
    create();
    QVERIFY2(told.startsWith("These values give no surface. Change them"), qPrintable(told));
    QCOMPARE(faces(), 6);
    QCOMPARE(window->undoSteps(), steps);
    QVERIFY(camera() == before);

    view->resetCamera();
    window->mToolOptionsDockWidget->hide();
    window->setGeneratorsFolder(QString());
  }

  // Each generator with the smallest and the largest value of each setting,
  // and with every choice. The other values are the defaults, or those that
  // go together with it.
  void generatorValues_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<Shapes::Settings>("settings");
    QTest::addColumn<QString>("error"); // the message, for values that can't be
    // Smaller models than with the defaults, which generators() makes in full:
    // the finest details still fit in these grids
    const QMap<QString, Shapes::Settings> reduced = {
      { "tpms.py", { { "resolution", 26 } } }, { "voronoi.py", { { "resolution", 40 } } }, { "branching.py", { { "points", 40 } } },
      { "lattice.py", { { "resolution", 12 }, { "x", 2 }, { "y", 2 }, { "z", 1 } } }, { "fractals.py", Shapes::Settings() },
    };
    int row = 0;
    const auto add = [&](const QString& what, const QString& name, Shapes::Settings settings, const QString& error = QString()) {
      if ( error.isEmpty() ) {
        const Shapes::Settings others = reduced.value(name);
        settings.insert(others.begin(), others.end()); // keeps what is there
      }
      if ( inThisPart(row++) ) QTest::newRow(qPrintable(name + " " + what)) << name << settings << error;
    };
    const std::string joined = "Joined", side = "One side filled", tetrahedron = "Sierpinski tetrahedron";
    // What goes with the smallest or the largest value. A fine grid, and many
    // cells, go with less of the rest: a model of 400,000 faces takes minutes
    // with the memory check, and has no other kinds of places.
    const QMap<QString, Shapes::Settings> with = {
      { "tpms.py size max", { { "thickness", 1 } } }, { "tpms.py thickness min", { { "resolution", 75 }, { "periods", 0.5 } } },
      { "tpms.py resolution min", { { "thickness", 0.4 }, { "periods", 1 } } }, { "tpms.py resolution max", { { "periods", 0.5 } } },
      { "tpms.py periods max", { { "style", side } } },
      { "voronoi.py size max", { { "radius", 0.5 } } }, { "voronoi.py radius min", { { "resolution", 100 }, { "cells", 2 } } },
      { "voronoi.py resolution min", { { "radius", 0.2 } } }, { "voronoi.py resolution max", { { "cells", 1 } } },
      { "lattice.py x max", { { "y", 1 }, { "z", 1 } } }, { "lattice.py y max", { { "x", 1 }, { "z", 1 } } }, { "lattice.py z max", { { "x", 1 }, { "y", 1 } } },
      { "lattice.py thickness min", { { "resolution", 40 }, { "x", 1 }, { "y", 1 }, { "z", 1 } } }, { "lattice.py resolution min", { { "thickness", 0.25 } } },
      { "lattice.py resolution max", { { "x", 1 }, { "y", 1 }, { "z", 1 } } },
      { "branching.py start min", { { "tips", 0.03 } } }, { "branching.py tips max", { { "start", 0.6 } } },
      { "fractals.py level max", { { "fractal", tetrahedron } } },
    };
    int used = 0;
    for ( const QString& name : QDir(TOPMOD_SCRIPTS "/generators").entryList({ "*.py" }, QDir::Files, QDir::Name) ) {
      QFile file(TOPMOD_SCRIPTS "/generators/" + name);
      QVERIFY(file.open(QIODevice::ReadOnly));
      Shapes::Description description;
      bool found = false;
      const std::string error = Shapes::readDescription(file.readAll().toStdString(), description, found);
      QVERIFY2(found && error.empty(), error.c_str());
      QVERIFY(!description.title.empty() && !description.group.empty() && !description.help.empty());
      for ( const Shapes::Value& value : description.values ) {
        const QString what = QString::fromStdString(value.name) + " ";
        QVERIFY2(!value.help.empty(), value.name.c_str());
        if ( value.type == Shapes::Value::Choice ) {
          for ( const std::string& choice : value.choices )
            if ( choice != value.standard.text ) add(what + QString::fromStdString(choice), name, { { value.name, choice } });
        }
        else if ( value.type == Shapes::Value::YesNo ) add(what + (value.standard.number ? "no" : "yes"), name, { { value.name, 1 - value.standard.number } });
        else for ( const bool largest : { false, true } ) {
          Shapes::Settings settings = with.value(name + " " + what + (largest ? "max" : "min"));
          if ( !settings.empty() ) used++;
          settings[value.name] = largest ? value.most : value.least;
          add(what + (largest ? "max" : "min"), name, settings);
        }
      }
    }
    QCOMPARE(used, int(with.size()));
    // More that goes together
    for ( const char *surface : { "Schwarz P", "Diamond", "Neovius" } )
      add(QString(surface) + " side in a ball", "tpms.py", { { "surface", std::string(surface) }, { "style", side }, { "inside", std::string("Ball") }, { "resolution", 30 } });
    for ( const char *pattern : { "Cubic", "Body-centred", "Face-centred", "Octet", "Space frame" } )
      add(QString(pattern) + ", one cell", "lattice.py", { { "pattern", std::string(pattern) }, { "x", 1 }, { "y", 1 }, { "z", 1 }, { "thickness", 0.3 } });
    for ( int level = 0; level <= 6; level += level == 3 ? 3 : 1 )
      add(QString("tetrahedron joined %1").arg(level), "fractals.py", { { "fractal", tetrahedron }, { "level", level }, { "joined", 1 } });
    for ( int level = 1; level <= 3; level++ )
      add(QString("tetrahedron %1").arg(level), "fractals.py", { { "fractal", tetrahedron }, { "level", level } });
    for ( int level = 1; level <= 2; level++ ) add(QString("sponge %1").arg(level), "fractals.py", { { "level", level } });
    // Values that don't go together
    add("too thin", "tpms.py", { { "thickness", 0.05 } }, "The shell is too thin for this grid: use a thickness of at least 0.0682, or a higher resolution");
    const auto noSurface = [](const char *shape) { return QString("These values give no surface: the pattern is too large for the %1. Use more periods, at least 1").arg(shape); };
    for ( const std::string surface : { "Schwarz P", "Neovius" } )
      for ( const std::string style : { "Shell", "One side filled" } ) {
        const QString what = QString::fromStdString(surface + ", " + style);
        const Shapes::Settings ball = { { "surface", surface }, { "style", style }, { "inside", std::string("Ball") } };
        Shapes::Settings few = ball, enough = ball;
        few["periods"] = 0.6;
        add(what + ", too few periods", "tpms.py", few, noSurface("ball"));
        // What the message says to do helps
        enough["periods"] = 1;
        add(what + ", 1 period", "tpms.py", enough);
      }
    add("too few periods in a cube", "tpms.py", { { "surface", std::string("Schwarz P") }, { "style", side }, { "periods", 0.5 } }, noSurface("cube"));
    add("too thin", "voronoi.py", { { "radius", 0.03 } }, "The bars are too thin for this grid: use a radius of at least 0.0357, or a higher resolution");
    add("too thick", "voronoi.py", { { "size", 1 }, { "radius", 0.3 } }, "The bars are too thick for the cube: use a radius of at most 0.25");
    add("too thin", "lattice.py", { { "thickness", 0.1 } }, "The bars are too thin for this grid: use a thickness of at least 0.143, or a higher resolution");
    add("too fine", "lattice.py", { { "x", 10 }, { "y", 10 }, { "z", 10 }, { "resolution", 40 } }, "That needs too fine a grid: use fewer cells, or a lower resolution");
    add("thicker tips", "branching.py", { { "tips", 0.25 } }, "The branches must be thicker at the start than at the tips: 0.2 is less than 0.25");
    add("sponge 4", "fractals.py", { { "level", 4 } }, "The Menger sponge goes up to level 3");
  }

  void generatorValues() {
    QFETCH(QString, name);
    QFETCH(Shapes::Settings, settings);
    QFETCH(QString, error);
    const auto unset = qScopeGuard([]() { PyDLFL::setValues(nullptr); });
    PyDLFL::setValues(&settings);
    QElapsedTimer timer;
    timer.start();
    window->runScript(TOPMOD_SCRIPTS "/generators/" + name);
    QCOMPARE(editor->lastError(), error);
    if ( !error.isEmpty() ) {
      QCOMPARE(faces(), 6);
      QVERIFY(!window->isModified());
      return;
    }
    qInfo("%.1f s, %d faces", timer.elapsed()/1000.0, faces());
    // The parts of the Sierpinski tetrahedron only touch, unless joined
    const auto is = [&settings](const char *value, const Shapes::Setting& what) { return settings.count(value) && settings[value] == what; };
    const bool tetrahedron = is("fractal", std::string("Sierpinski tetrahedron"));
    const int level = settings.count("level") ? int(settings["level"].number) : 3;
    const bool joined = is("joined", 1);
    QCOMPARE(modelProblem(tetrahedron && !joined ? 1 << 2*level : 1), QString());
    if ( name == "fractals.py" ) {
      // Only the outer faces of the sponge
      int cubes = 1, holes = 1, parts = 1;
      for ( int i = 0; i < level; i++ ) { cubes *= 20; holes *= 8; parts *= 4; }
      QCOMPARE(faces(), tetrahedron ? 4*parts + (joined ? 3*(2*parts - 2) : 0) : 2*cubes + 4*holes);
    }
    QCOMPARE(fileProblem(), QString());
  }

  // load() reads the files of other programs too, in the window and without it
  void loadsOtherFiles_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("text");
    QTest::newRow("stl") << "t.stl" << QByteArray("solid t\n"
      "facet normal 0 0 0 outer loop vertex 0 0 0 vertex 0 1 0 vertex 1 0 0 endloop endfacet\n"
      "facet normal 0 0 0 outer loop vertex 0 0 0 vertex 1 0 0 vertex 0 0 1 endloop endfacet\n"
      "facet normal 0 0 0 outer loop vertex 1 0 0 vertex 0 1 0 vertex 0 0 1 endloop endfacet\n"
      "facet normal 0 0 0 outer loop vertex 0 0 0 vertex 0 0 1 vertex 0 1 0 endloop endfacet\nendsolid t\n");
    const QByteArray body = "0 0 0\n1 0 0\n0 1 0\n0 0 1\n3 0 2 1\n3 0 1 3\n3 1 2 3\n3 0 3 2\n";
    QTest::newRow("ply") << "t.ply" << "ply\nformat ascii 1.0\nelement vertex 4\nproperty float x\nproperty float y\n"
      "property float z\nelement face 4\nproperty list uchar int vertex_indices\nend_header\n" + body;
    QTest::newRow("off") << "t.off" << "OFF\n4 4 6\n" + body;
  }

  void loadsOtherFiles() {
    QFETCH(QString, name);
    QFETCH(QByteArray, text);
    const auto write = [&](const QString& to, const QByteArray& what) {
      QFile file(dir.filePath(to));
      QVERIFY(file.open(QIODevice::WriteOnly));
      file.write(what);
    };
    write(name, text);
    write("bad-" + name, text.left(text.size() - 20));
    const QString good = "load(r'" + dir.filePath(name) + "')", bad = "load(r'" + dir.filePath("bad-" + name) + "')";

    const QString error = errorOf(bad);
    QVERIFY2(error.startsWith("dlfl.error: Can't read ") && error.contains("cut off"), qPrintable(error));
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified());
    const QString out = run("print(" + good + ", len(faces(False)))\nsubdivide('catmull-clark')\n");
    QVERIFY2(out.contains("\n# 0 4\n"), qPrintable(out));
    QCOMPARE(faces(), 12);
    QCOMPARE(window->curFile, name);
    window->undo();
    QCOMPARE(faces(), 6);
    QCOMPARE(window->curFile, QString("cube.obj"));

    // Without a name, save() doesn't write over the file
    const QString script = "dlfl." + good + "\ntry:\n  dlfl.save()\nexcept dlfl.error as e:\n"
      "  raise Exception('%d faces, then %s' % (len(dlfl.faces()), e))\n";
    QCOMPARE(errorOutsideTheWindow(script.toUtf8().constData()),
             QString("Exception: 4 faces, then The model has no file name yet: give one"));
    const QString outside = errorOutsideTheWindow(QString("dlfl." + bad).toUtf8().constData());
    QVERIFY2(outside.startsWith("error: Can't read ") && outside.contains("cut off"), qPrintable(outside));
  }

  // load() of a model with open edges goes on without a dialog; the status bar
  // says it
  void loadDoesntAskAboutOpenEdges() {
    QFile file(dir.filePath("triangle.off"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n");
    file.close();
    bool asked = false;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&asked]() {
      if ( QWidget *box = QApplication::activeModalWidget() ) { asked = true; box->close(); }
    });
    timer.start(20);
    QCOMPARE(errorOf("load(r'" + file.fileName() + "')\nprint(len(faces(False)))"), QString("1"));
    QTest::qWait(100);
    QVERIFY(!asked);
    QVERIFY(static_cast<QMainWindow*>(window)->statusBar()->currentMessage().contains("open edges (3)"));
  }

  void loadSaysWhatIsWrong() {
    const QString missing = dir.filePath("none.obj");
    QVERIFY(errorOf("load(r'" + missing + "')").startsWith("dlfl.error: Can't open " + QDir::toNativeSeparators(missing)));
    const QString text = dir.filePath("notes.txt");
    QFile file(text);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("v 0 0 0\n");
    file.close();
    QVERIFY2(errorOf("load(r'" + text + "')").startsWith("dlfl.error: TopMod27 opens only .obj, .dlfl, .stl, .ply and .off files"),
             qPrintable(errorOf("load(r'" + text + "')")));
    QCOMPARE(faces(), 6);
    QVERIFY(!window->isModified());
  }

  // A script that changes the mesh first clears the selection, which would
  // point into the old mesh; a script that only reads it keeps it
  void clearsTheSelectionBeforeAChange() {
    GLWidget *view = window->getActive();
    window->select(*window->mesh().beginFace());
    QCOMPARE(run("len(faces())"), QString("\nlen(faces())\n# 1\n"));
    QCOMPARE(view->numSelectedFaces(), size_t(1));
    QCOMPARE(Window::selectedFaces(), 1);

    run("move(verts(False)[:1], (0.1, 0, 0))");
    QCOMPARE(view->numSelectedFaces(), size_t(0));

    window->select(*window->mesh().beginFace());
    run("subdivide('catmull-clark')");
    QCOMPARE(view->numSelectedFaces(), size_t(0));
    QCOMPARE(Window::selectedFaces(), 0);
    view->grabFramebuffer();
  }

  // After a run the view draws the model again, also when the script failed
  // halfway, even within one line
  void redrawsAfterAFailure() {
    // The view's surface is what paints, see ViewSurface.hh
    const auto surfaces = window->getActive()->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(surfaces.size(), 1);
    PaintCounter paints(surfaces.first());
    QTest::qWait(100);
    paints.count = 0;
    const QString out = run("subdivide('catmull-clark'); faceInfo(999999)\n");
    QVERIFY2(out.contains("dlfl.error"), qPrintable(out));
    QCOMPARE(faces(), 24);
    QTRY_VERIFY(paints.count > 0);
  }

  // Execute File runs a file in the same way, and names it in its errors
  void runsAFile() {
    const QString name = dir.filePath("script.py");
    QFile file(name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("subdivide('catmull-clark')\nfaceInfo(999999)\n");
    file.close();
    const QString before = history->toPlainText();
    editor->runFile(name);
    const QString out = history->toPlainText().mid(before.size());
    QVERIFY2(out.startsWith("\n# Run " + name + "\n"), qPrintable(out));
    QVERIFY2(out.contains("File \"" + name + "\", line 2"), qPrintable(out));
    QVERIFY2(out.contains("\n# dlfl.error: There is no face 999999\n"), qPrintable(out));
    QCOMPARE(faces(), 24);
    window->undo();
    QCOMPARE(faces(), 6);

    editor->runFile(dir.filePath("missing.py"));
    QVERIFY(history->toPlainText().endsWith("\n# Can't read " + QDir::toNativeSeparators(dir.filePath("missing.py")) + "\n"));
  }

  // A file finds its own name in __file__ while it runs, as with
  // "python file.py"
  void aFileKnowsItsName() {
    const QString name = dir.filePath("name.py");
    QFile file(name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("print('file:', __file__)\n");
    file.close();
    const QString before = history->toPlainText();
    editor->runFile(name);
    const QString out = history->toPlainText().mid(before.size());
    QVERIFY2(out.endsWith("\n# file: " + name + "\n"), qPrintable(out));
    QCOMPARE(run("'__file__' in globals()"), QString("\n'__file__' in globals()\n# False\n"));
  }

  // A file imports modules from its own folder, as with "python file.py",
  // but only while it runs: afterwards neither the folder nor the module is
  // found, and a file in another folder finds its own module of that name
  void aFileImportsFromItsFolder() {
    auto write = [](const QString& name, const QByteArray& text) {
      QFile file(name);
      QVERIFY(file.open(QIODevice::WriteOnly));
      file.write(text);
    };
    QVERIFY(QDir(dir.path()).mkpath("first"));
    QVERIFY(QDir(dir.path()).mkpath("second"));
    write(dir.filePath("first/helper.py"), "WHICH = 'first'\n");
    write(dir.filePath("second/helper.py"), "WHICH = 'second'\n");
    const QByteArray script = "import sys, os, helper\n"
      "print('helper:', helper.WHICH, sys.path[0] == os.path.dirname(os.path.abspath(__file__)))\n";
    write(dir.filePath("first/uses.py"), script);
    write(dir.filePath("second/uses.py"), script);

    QString before = history->toPlainText();
    editor->runFile(dir.filePath("first/uses.py"));
    QString out = history->toPlainText().mid(before.size());
    QVERIFY2(out.endsWith("\n# helper: first True\n"), qPrintable(out));

    out = run("import sys\nprint('modules:', 'helper' in sys.modules, 'paths:', len([p for p in sys.path if 'first' in str(p)]))");
    QVERIFY2(out.endsWith("\n# modules: False paths: 0\n"), qPrintable(out));
    out = run("import helper");
    QVERIFY2(out.contains("ModuleNotFoundError: No module named 'helper'"), qPrintable(out));

    before = history->toPlainText();
    editor->runFile(dir.filePath("second/uses.py"));
    out = history->toPlainText().mid(before.size());
    QVERIFY2(out.endsWith("\n# helper: second True\n"), qPrintable(out));
  }

  // Save Output saves the history, not the input
  void saveOutputSavesTheHistory() {
    run("print('saved' + ' output')");
    input->setPlainText("the input");
    const QString name = dir.filePath("output.py");
    QAction *save = nullptr;
    for ( QAction *action : editor->findChildren<QAction*>() )
      if ( action->text() == "Save Out&put" ) save = action;
    QVERIFY(save);
    QTimer answer;
    QObject::connect(&answer, &QTimer::timeout, [&] {
      if ( QFileDialog *dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget()) ) {
        answer.stop();
        // As a user types the name
        QLineEdit *edit = dialog->findChild<QLineEdit*>("fileNameEdit");
        QVERIFY(edit);
        edit->setText(name);
        static_cast<QDialog*>(dialog)->accept();
      }
    });
    answer.start(50);
    save->trigger();
    QFile file(name);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString saved = QString::fromUtf8(file.readAll());
    QVERIFY2(saved.contains("# saved output"), qPrintable(saved));
    QVERIFY2(!saved.contains("the input"), qPrintable(saved));
    input->clear();
  }

  // A tool writes a command in the history; the command run on the same
  // model gives the same mesh. The values differ from the defaults, so that
  // a command must write them to give the same mesh.
  void historyCommandsGiveTheSameMesh_data() {
    QTest::addColumn<WindowTool>("tool");
    QTest::addColumn<QString>("kinds");
    QTest::newRow("catmull-clark") << WindowTool([](Window *w) { w->subdivideCatmullClark(); }) << "";
    QTest::newRow("doo-sabin") << WindowTool([](Window *w) { w->subdivideDooSabin(); }) << "";
    QTest::newRow("doo-sabin unchecked") << WindowTool([](Window *w) { Window::doo_sabin_check = false; w->subdivideDooSabin(); }) << "";
    QTest::newRow("honeycomb") << WindowTool([](Window *w) { w->subdivideHoneycomb(); }) << "";
    QTest::newRow("root4") << WindowTool([](Window *w) { Window::weight_factor = 0.2; Window::twist_factor = 0.1; w->subdivideRoot4(); }) << "";
    QTest::newRow("corner-cut") << WindowTool([](Window *w) { Window::corner_cutting_alpha = 0.3; w->subdivideCornerCutting(); }) << "";
    QTest::newRow("linear-vertex") << WindowTool([](Window *w) { w->subdivideLinearVertexInsertion(); }) << "";
    QTest::newRow("simplest") << WindowTool([](Window *w) { w->subdivideSimplest(); }) << "";
    QTest::newRow("vertex-cut") << WindowTool([](Window *w) { Window::vertex_cutting_offset = 0.15; w->subdivideVertexCutting(); }) << "";
    QTest::newRow("pentagon") << WindowTool([](Window *w) { Window::pentagonal_offset = 0.1; w->subdividePentagonal(); }) << "";
    QTest::newRow("cubic pentagonal") << WindowTool([](Window *w) { Window::pentagonal_offset = 0.1; w->subdivideCubicPentagonal(); }) << "";
    QTest::newRow("dual pentagonal") << WindowTool([](Window *w) { Window::pentagonal_offset = 0.1; w->subdivideDualPentagonal(); }) << "";
    QTest::newRow("pentagon-preserve") << WindowTool([](Window *w) { Window::pentagonal_scale = 0.6; w->subdividePentagonPreserving(); }) << "";
    QTest::newRow("dual pentagon-preserve") << WindowTool([](Window *w) { Window::pentagonal_scale = 0.6; w->subdivideDualPentagonPreserving(); }) << "";
    QTest::newRow("dual hexagon-preserve") << WindowTool([](Window *w) { Window::weight_factor = 0.2; Window::twist_factor = 0.1; w->subdivideDualHexagonPreserving(); }) << "";
    QTest::newRow("root3") << WindowTool([](Window *w) { w->subdivideRoot3(); }) << "";
    QTest::newRow("loop") << WindowTool([](Window *w) { w->subdivideLoop(); }) << "";
    QTest::newRow("dual loop") << WindowTool([](Window *w) { w->subdivideDualLoop(); }) << "";
    QTest::newRow("12.6.4") << WindowTool([](Window *w) { Window::dual1264_scale_factor = 0.6; w->subdivide1264(); }) << "";
    QTest::newRow("dual-12.6.4") << WindowTool([](Window *w) { Window::dual1264_scale_factor = 0.6; w->subdivideDual1264(); }) << "";
    QTest::newRow("checker") << WindowTool([](Window *w) { Window::checkerboard_thickness = 0.25; w->subdivideCheckerBoard(); }) << "";
    QTest::newRow("dual checker") << WindowTool([](Window *w) { Window::checkerboard_thickness = 0.25; w->subdivideDualCheckerBoard(); }) << "";
    QTest::newRow("star") << WindowTool([](Window *w) { Window::star_offset = 0.2; w->subdivideStar(); }) << "";
    QTest::newRow("sqrt3") << WindowTool([](Window *w) { w->subdivideSqrt3(); }) << "";
    QTest::newRow("fractal") << WindowTool([](Window *w) { Window::fractal_offset = 0.5; w->subdivideFractal(); }) << "";
    QTest::newRow("stellate") << WindowTool([](Window *w) { w->subStellate1(); }) << "";
    QTest::newRow("double-stellate") << WindowTool([](Window *w) { Window::substellate_height = 0.2; Window::substellate_curve = 0.1; w->subStellate2(); }) << "";
    QTest::newRow("dome") << WindowTool([](Window *w) { Window::domeLength_factor = 0.5; Window::domeScale_factor = 0.8; w->subdivideDome(); }) << "";
    QTest::newRow("doo-sabin-bc") << WindowTool([](Window *w) { w->subdivideDooSabinBC(); }) << "";
    QTest::newRow("doo-sabin-bc unchecked") << WindowTool([](Window *w) { Window::doo_sabin_check = false; w->subdivideDooSabinBC(); }) << "";
    QTest::newRow("doo-sabin-bc-new") << WindowTool([](Window *w) { Window::dooSabinBCnewScale_factor = 0.8; Window::dooSabinBCnewLength_factor = 0.6; w->subdivideDooSabinBCNew(); }) << "";
    QTest::newRow("loop-style") << WindowTool([](Window *w) { Window::loopLength_factor = 0.5; w->subdivideLoopStyle(); }) << "";
    QTest::newRow("allfaces") << WindowTool([](Window *w) { w->globalStellate(); }) << "";
    QTest::newRow("dual") << WindowTool([](Window *w) { w->createDual(); }) << "";
    QTest::newRow("dual, not accurate") << WindowTool([](Window *w) { Window::accurate_dual = false; w->createDual(); }) << "";
    QTest::newRow("rind") << WindowTool([](Window *w) {
      Window::crust_thickness = 0.3;
      w->select(*w->mesh().beginFace());
      w->select(*std::next(w->mesh().beginFace(), 2));
      w->createCrust2(false);
    }) << "ff";
    QTest::newRow("rind without holes") << WindowTool([](Window *w) {
      Window::crust_thickness = 0.3;
      w->createCrust2(false);
    }) << "";
    QTest::newRow("rind with scaling") << WindowTool([](Window *w) {
      Window::crust_scale_factor = 0.7;
      w->select(*w->mesh().beginFace());
      w->createCrust2(true);
    }) << "f";
    QTest::newRow("insertEdge") << WindowTool([](Window *w) {
      DLFLFacePtr fp = *w->mesh().beginFace();
      w->setMode(MainWindow::InsertEdge);
      w->getActive()->setSelectedFaceVertex(fp->firstVertex());
      w->getActive()->setSelectedFaceVertex(fp->firstVertex()->next()->next());
      w->release();
    }) << "fvfv";
    QTest::newRow("deleteEdge") << WindowTool([](Window *w) {
      w->setMode(MainWindow::DeleteEdge);
      w->getActive()->setSelectedEdge(*w->mesh().beginEdge());
      w->release();
    }) << "e";
    // The three edges of a vertex, without the cleanup: after the third the
    // vertex is a point on its own, which stays
    QTest::newRow("deleteEdge without cleanup") << WindowTool([](Window *w) {
      Window::delete_edge_cleanup = false;
      w->setMode(MainWindow::DeleteEdge);
      DLFLEdgePtrArray edges;
      (*w->mesh().beginVertex())->getEdges(edges);
      for ( DLFLEdgePtr e : edges ) {
        w->getActive()->setSelectedEdge(e);
        w->release();
      }
    }) << "eee";
    QTest::newRow("subdivideEdge") << WindowTool([](Window *w) {
      Window::num_e_subdivs = 3;
      w->setMode(MainWindow::SubdivideEdge);
      w->getActive()->setSelectedEdge(*w->mesh().beginEdge());
      w->release();
    }) << "-e";
    QTest::newRow("collapseEdge") << WindowTool([](Window *w) {
      w->setMode(MainWindow::CollapseEdge);
      w->getActive()->setSelectedEdge(*w->mesh().beginEdge());
      w->release();
    }) << "e";
  }

  void historyCommandsGiveTheSameMesh() {
    QFETCH(WindowTool, tool);
    QFETCH(QString, kinds);
    QList<double> numbers;
    for ( double *value : toolNumbers() ) numbers << *value;
    QList<bool> flags;
    for ( bool *value : toolFlags() ) flags << *value;
    const int edgeDivisions = Window::num_e_subdivs;
    auto restore = qScopeGuard([&] {
      for ( int i = 0; i < numbers.size(); i++ ) *toolNumbers()[i] = numbers[i];
      for ( int i = 0; i < flags.size(); i++ ) *toolFlags()[i] = flags[i];
      Window::num_e_subdivs = edgeDivisions;
      window->setMode(MainWindow::NormalMode);
    });

    const Ids before = ids();
    const QString shown = history->toPlainText();
    tool(window);
    QString command = history->toPlainText().mid(shown.size()).trimmed();
    QVERIFY2(!command.isEmpty(), "The tool wrote no command");
    const QStringList toolPoints = points();
    const int toolFaces = faces();
    QVERIFY(toolFaces > 0);

    window->clearSelected();
    window->setModified(false);
    window->loadCube();
    command = renumber(command, kinds, before, ids());
    // A command may show what it returns, but no error
    const QString out = run(command);
    QVERIFY2(!hasError(out), qPrintable(out));
    QCOMPARE(faces(), toolFaces);
    QCOMPARE(points(), toolPoints);
  }
  // dooSabin.py remeshes the model as the Doo-Sabin scheme does
  void dooSabinScript() {
    QVERIFY(!hasError(run("subdivide('doo-sabin')")));
    const QStringList remeshed = points();
    const int remeshedFaces = faces();
    window->setModified(false);
    window->loadCube();
    const QString out = runScript("dooSabin.py");
    QVERIFY2(!hasError(out), qPrintable(out));
    QCOMPARE(faces(), remeshedFaces);
    QCOMPARE(points(), remeshed);
  }

  // extrude.py extrudes as the cubical extrusion does, and in a wave
  void extrudeScript() {
    QVERIFY(!hasError(run("extrude('cubical', faces(False)[0], 0.5, 3, 0, 1)")));
    const QStringList extruded = points();
    const int extrudedFaces = faces();
    window->setModified(false);
    window->loadCube();
    QString out = runScript("extrude.py");
    QVERIFY2(!hasError(out), qPrintable(out));
    out = run("top = myextrude(faces(False)[0], 0.5, 3)");
    QVERIFY2(!hasError(out), qPrintable(out));
    QCOMPARE(faces(), extrudedFaces);
    QCOMPARE(points(), extruded);

    window->setModified(false);
    window->loadCube();
    out = run("top = mywaveextrude(faces(False)[0], 0.2, 8)\nprint(len(edges(False)), faceInfo(top)['centroid'])");
    QVERIFY2(out.endsWith("\n# 76 (0.0, 2.6, 0.0)\n"), qPrintable(out));
    QCOMPARE(faces(), 6 + 4 * 8);
    QCOMPARE(vertices(), 8 + 4 * 8);
  }

  // test01.py runs both its examples without waiting, and saves the first
  void test01Script() {
    const QString current = QDir::currentPath();
    auto back = qScopeGuard([&] { QDir::setCurrent(current); });
    QVERIFY(QDir::setCurrent(dir.path()));
    const QString out = runScript("test01.py");
    QVERIFY2(!hasError(out), qPrintable(out));
    QVERIFY(QFileInfo(dir.filePath("cuberandom.obj")).size() > 0);
    QVERIFY(faces() > 6);
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  // Report a failed runtime check as text instead of in a message box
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
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
  // Dialogs that a test can answer
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc, argv);
  settleDrawing();
  PythonTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "python_tests.moc"
