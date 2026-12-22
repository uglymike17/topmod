// The script editor and the dlfl module, run in the window as a user would:
// type a script, press Ctrl+Return, and look at the history and the model.

// Python comes first
#include "PythonInclude.hh"
#include "DLFLModule.hh"

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <functional>

#include "MainWindow.hh"
#include "DLFLScriptEditor.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

// A call of the window's own code, to compare with a command
using MeshCall = std::function<void(DLFLObject*, DLFLFacePtr)>;

// Reaches the mesh, which MainWindow keeps to itself
class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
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
  QStringList points() {
    QStringList list;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) {
      const Vector3d p = (*v)->getCoords();
      list << QString::asprintf("%.6f %.6f %.6f", p[0], p[1], p[2]).replace("-0.000000", "0.000000");
    }
    list.sort();
    return list;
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
      "print('checked', len(edges(False)))");
    QCOMPARE(out, QString("checked 12"));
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

  // exit() ends the script, never TopMod, and input() doesn't wait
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
    QVERIFY2(out.endsWith("\n# exit() ends the script; TopMod stays open\n"), qPrintable(out));
    QVERIFY2(!out.contains("# after"), qPrintable(out));
    QCOMPARE(run("1 + 1"), QString("\n1 + 1\n# 2\n"));
  }

  void exitShowsItsMessage() {
    const QString out = run("import sys\nsys.exit('bye')");
    QVERIFY2(out.endsWith("\n# bye\n# exit() ends the script; TopMod stays open\n"), qPrintable(out));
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

  void loadSaysWhatIsWrong() {
    const QString missing = dir.filePath("none.obj");
    QVERIFY(errorOf("load(r'" + missing + "')").startsWith("dlfl.error: Can't open " + QDir::toNativeSeparators(missing)));
    const QString text = dir.filePath("notes.txt");
    QFile file(text);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("v 0 0 0\n");
    file.close();
    QVERIFY2(errorOf("load(r'" + text + "')").startsWith("dlfl.error: TopMod opens only .obj and .dlfl files"),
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
    PaintCounter paints(window->getActive());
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
  // Dialogs that a test can answer
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc, argv);
  PythonTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "python_tests.moc"
