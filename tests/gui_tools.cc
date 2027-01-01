// Tries every tool in the real window: each mode, each remeshing scheme and each
// menu action, on a cube, on a model with holes, on two models with open edges and
// with nothing loaded. It also
// does what a user does by mistake: clicking empty space, clicking the same thing
// twice, using a tool with nothing selected.
//
// After each try the mesh must be sound, it must draw, and each step that
// changed the mesh must be taken back by one undo. Each tool on each model is a row
// of its own, so that one failure doesn't hide the others. A row that takes too
// long is reported by name, and the program stops.
//
// Set TOPMOD_TOOL_REPORT to a file name to get the counts before and after each
// try in that file. Set TOPMOD_TOOL_PART to 2/6, for example, to run the second
// of six parts of the rows: six programs at once then do all of them.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

#include "MainWindow.hh"
#include "drawing_choice.hh"
#include "mesh_check.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif
#include <csignal>
#ifdef _WIN32
#include <windows.h>
#endif
#if defined(__SANITIZE_ADDRESS__)
#define TOPMOD_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define TOPMOD_ASAN 1
#endif
#endif
#ifdef TOPMOD_ASAN
#include <sanitizer/common_interface_defs.h>
#endif

namespace {

// The row that runs, to name it when the program crashes
char currentRow[512];

void sayWhichRow() {
  fprintf(stderr, "FAIL!  : ToolTests::tools(%s) Crashes\n", currentRow);
  fflush(stderr);
}

#ifdef _WIN32
LPTOP_LEVEL_EXCEPTION_FILTER previousFilter = nullptr;
LONG WINAPI crashFilter(EXCEPTION_POINTERS *e) {
  sayWhichRow();
  return previousFilter ? previousFilter(e) : EXCEPTION_CONTINUE_SEARCH;
}
// A failed assertion of the debug runtime aborts
void abortSignal(int) {
  sayWhichRow();
  signal(SIGABRT, SIG_DFL);
  raise(SIGABRT);
}
#else
const int crashSignals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
struct sigaction previousActions[sizeof(crashSignals)/sizeof(int)];
void crashSignal(int sig) {
  sayWhichRow();
  for ( size_t i = 0; i < sizeof(crashSignals)/sizeof(int); i++ )
    if ( crashSignals[i] == sig ) sigaction(sig, &previousActions[i], nullptr);
  raise(sig);
}
#endif

// After QTest has put in its own handlers, which don't name the row
void reportCrashesByRow() {
#ifdef _WIN32
  previousFilter = SetUnhandledExceptionFilter(crashFilter);
  signal(SIGABRT, abortSignal);
#else
  for ( size_t i = 0; i < sizeof(crashSignals)/sizeof(int); i++ ) {
    struct sigaction action = {};
    action.sa_handler = crashSignal;
    sigemptyset(&action.sa_mask);
    sigaction(crashSignals[i], &action, &previousActions[i]);
  }
#endif
#ifdef TOPMOD_ASAN
  // AddressSanitizer ends the program without a signal
  __sanitizer_set_death_callback(sayWhichRow);
#endif
}

// Reaches the mesh and the undo lists, which MainWindow keeps to itself
class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
  int undoSteps() const { return int(undoList.size()); }
  void forgetRedo() { clearRedoList(); }
};

// Stops the program when a row takes too long, and says which one it was
class Watchdog {
  std::mutex mutex;
  std::condition_variable changed;
  std::string row;
  std::chrono::steady_clock::time_point deadline;
  int seconds = 0;
  bool armed = false, quit = false;
  std::thread thread;

  void watch() {
    std::unique_lock<std::mutex> lock(mutex);
    while ( !quit ) {
      if ( !armed ) { changed.wait(lock); continue; }
      if ( changed.wait_until(lock, deadline) == std::cv_status::timeout && armed && !quit ) {
        fprintf(stderr, "FAIL!  : ToolTests::tools(%s) Hangs: no result after %d seconds\n", row.c_str(), seconds);
        fflush(stderr);
        std::_Exit(1);
      }
    }
  }

public:
  Watchdog() : thread([this]() { watch(); }) {}
  ~Watchdog() {
    { std::lock_guard<std::mutex> lock(mutex); quit = true; }
    changed.notify_all();
    thread.join();
  }
  void arm(const std::string& name, int limit) {
    std::lock_guard<std::mutex> lock(mutex);
    row = name; seconds = limit; armed = true;
    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(limit);
    changed.notify_all();
  }
  void disarm() {
    std::lock_guard<std::mutex> lock(mutex);
    armed = false;
    changed.notify_all();
  }
};

// Where a mode wants to be clicked
enum Target {
  OnVertex, OnEdge, OnFace, OnTwoFaces, OnCorner,
  OnTwoCornersOfAFace,  // insert an edge, splice corners
  OnCornersOfTwoFaces,  // connect two faces at a corner each
  OnEdgesOfTwoFaces,    // connect two edges
  Drag                  // the selection window
};

bool needsTwo(Target t) {
  return t == OnTwoFaces || t == OnTwoCornersOfAFace || t == OnCornersOfTwoFaces || t == OnEdgesOfTwoFaces;
}

struct Tool {
  enum Type { ModeTool, SchemeTool, ActionTool } type;
  QString name;
  int value;                 // the mode or the remeshing scheme
  Target target;             // for a mode
  QAction *action;           // for a menu action
  bool withSelections;       // an action: also try it with a face, an edge or a vertex selected
  bool replacesModel;        // loads another model, so undo isn't expected to bring the old one back
};

#define MODE(name, target) { Tool::ModeTool, #name, MainWindow::name, target, nullptr, false, false }

const Tool modes[] = {
  MODE(NormalMode, OnFace),
  MODE(SelectVertex, OnVertex),
  MODE(SelectEdge, OnEdge),
  MODE(SelectFace, OnFace),
  MODE(SelectCorner, OnCorner),
  MODE(MultiSelectVertex, OnVertex),
  MODE(MultiSelectEdge, OnEdge),
  MODE(MultiSelectFace, OnTwoFaces),
  MODE(MultiSelectCorner, OnCornersOfTwoFaces),
  MODE(SelectCheckerboard, OnFace),
  MODE(SelectionWindow, Drag),
  MODE(InsertEdge, OnTwoCornersOfAFace),
  MODE(DeleteEdge, OnEdge),
  MODE(SubdivideEdge, OnEdge),
  MODE(CollapseEdge, OnEdge),
  MODE(SpliceCorners, OnTwoCornersOfAFace),
  MODE(ConnectEdges, OnEdgesOfTwoFaces),
  MODE(ExtrudeFace, OnFace),
  MODE(ExtrudeFaceDS, OnFace),
  MODE(ExtrudeDualFace, OnFace),
  MODE(ExtrudeFaceDodeca, OnFace),
  MODE(ExtrudeFaceIcosa, OnFace),
  MODE(ExtrudeMultipleFaces, OnTwoFaces),
  MODE(StellateFace, OnFace),
  MODE(DoubleStellateFace, OnFace),
  MODE(ExtrudeFaceDome, OnFace),
  MODE(ConnectFaceVertices, OnCornersOfTwoFaces),
  MODE(ConnectFaces, OnTwoFaces),
  MODE(BezierConnectFaces, OnCornersOfTwoFaces),
  MODE(HermiteConnectFaces, OnCornersOfTwoFaces),
  MODE(ReorderFace, OnCorner),
  MODE(SubdivideFace, OnFace),
  MODE(CrustModeling, OnFace),
  MODE(CutEdge, OnEdge),
  MODE(CutVertex, OnVertex),
  MODE(CutEdgeandVertex, OnEdge),
  MODE(CutFace, OnFace),
  MODE(TruncateEdge, OnEdge),
  MODE(MarkEdge, OnEdge),
  MODE(MarkVertex, OnVertex),
  MODE(ConvexHullMode, OnFace),
  MODE(EditVertex, OnVertex),
  MODE(SelectEdgeLoop, OnEdge),
  MODE(SelectEdgeRing, OnEdge),
  MODE(SelectFaceLoop, OnEdge),
  MODE(SelectSimilar, OnFace),
  MODE(SelectFacesByArea, OnFace),
  MODE(SelectFacesByColor, OnFace),
  MODE(PaintFace, OnFace),
  MODE(EyeDropper, OnFace),
};

#define SCHEME(name) { Tool::SchemeTool, #name, MainWindow::name, OnFace, nullptr, false, false }

const Tool schemes[] = {
  SCHEME(Dual), SCHEME(Root3), SCHEME(Triangulate), SCHEME(DualVertexTrunc),
  SCHEME(GlobalStellate), SCHEME(Star), SCHEME(Generic1264), SCHEME(Honeycomb),
  SCHEME(VertexTrunc), SCHEME(DualGeneric1264), SCHEME(LinearVertexInsertion),
  SCHEME(CatmullClark), SCHEME(ModifiedStellate), SCHEME(DooSabin), SCHEME(CornerCutting),
  SCHEME(ModifiedCornerCutting), SCHEME(Simplest), SCHEME(Pentagonal), SCHEME(CubicPentagonal),
  SCHEME(DualPentagonal), SCHEME(LoopStyle), SCHEME(Loop), SCHEME(Root4), SCHEME(DualLoop),
  SCHEME(CheckerBoard), SCHEME(DualCheckerBoard), SCHEME(PentagonPreserving), SCHEME(DualPentagonPreserving),
  SCHEME(HexagonPreserving), SCHEME(DualHexagonPreserving), SCHEME(Fractal),
  SCHEME(ModifiedDoubleStellate), SCHEME(Dome), SCHEME(DooSabinBC), SCHEME(DooSabinBCNew),
};

// Menu actions that are not tried, with the reason. The test fails when one of
// them is no longer in the menus, so that this list stays true.
const struct { const char *path, *reason; } skipped[] = {
  { "File/Open...", "opens a file dialog" },
  { "File/Save", "writes into the working folder, or opens a file dialog" },
  { "File/Save As...", "opens a file dialog" },
  { "File/Export/Save Patch OBJ...", "opens a file dialog" },
  { "File/Export/Export LiveGrahpics3D...", "opens a file dialog" },
  { "File/Export/Export LG3d (Sel. Faces)...", "opens a file dialog" },
  { "File/Export/Export STL...", "opens a file dialog" },
  { "File/Export/Export PLY...", "opens a file dialog" },
  { "File/Export/Export OFF...", "opens a file dialog" },
#ifdef WITH_PYTHON
  { "Generators/No generators found", "the tests have no scripts next to them; python_tests runs them" },
#endif
  { "File/Save Viewport Screenshot...", "opens a file dialog" },
  { "File/Save App Screenshot...", "opens a file dialog" },
  { "File/Load Texture...", "opens a file dialog" },
  { "File/Exit", "closes the window" },
  { "Edit/Preferences", "opens a dialog" },
  { "Tools/Quick Command", "opens the command line as a dialog" },
  { "Help/Online Help", "opens the web browser" },
  { "Help/Check for Updates", "opens the web browser" },
  { "Help/TopMod27 on the Web", "opens the web browser" },
  { "Help/Topological Mesh Modeling (Texas A&M)", "opens the web browser" },
  { "Help/TopMod 3D by AMAXIMAL (separate project)", "opens the web browser" },
  { "Help/About TopMod27", "opens a dialog" },
  { "Help/About Qt", "opens a dialog" },
};

// The actions that work on the selection, or the menus that hold only such
// actions: these are also tried with a face, an edge or a vertex selected
const char *const selectionActions[] = {
  "Edit/Delete Selected", "Selection/", "Tools/Perform Extrusion", "Tools/Subdivide Selected Faces",
  "Tools/Subdivide Selected Edges", "Tools/Paint Selected Faces", "Tools/Object/Create Crust",
  "Tools/Object/Perform Cutting" };

const char *const models[] = { "cube", "genus3hexa1", "open sheet", "open box", "empty" };

// Models with open edges, which have a face on one side only. What a tool makes
// of them may be wrong, but nothing may crash or hang.
const struct { const char *name, *file; } openModels[] = {
  { "open sheet", "v -1 -1 0\nv 0 -1 0\nv 1 -1 0\nv -1 0 0\nv 0 0 0\nv 1 0 0\nv -1 1 0\nv 0 1 0\nv 1 1 0\n"
                  "f 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 5 6 9 8\n" },
  { "open box", "v -1 -1 -1\nv 1 -1 -1\nv 1 1 -1\nv -1 1 -1\nv -1 -1 1\nv 1 -1 1\nv 1 1 1\nv -1 1 1\n"
                "f 4 3 2 1\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\n" },
};
bool isOpen(const QString& model) { return model.startsWith("open "); }

// What a tool says that needs a closed model
const char *const refusal = "This tool needs a closed model";

// The tools that refuse a model with open edges, in one of their tries at least
const char *const refusing[] = {
  "action Edit/Delete Selected", "action Remeshing/Perform Remeshing",
  "action Tools/Object/Cleanup 2-gons", "action Tools/Object/Create Columns",
  "action Tools/Object/Create Crust (Scaling)", "action Tools/Object/Create Crust (Thickness)",
  "action Tools/Object/Create Sierpinski", "action Tools/Object/Create Wireframe",
  "action Tools/Object/Perform Cutting", "action Tools/Object/Remove valence-2 vertices",
  "mode CollapseEdge", "mode DeleteEdge", "mode SpliceCorners", "remeshing CubicPentagonal",
  "remeshing Dome", "remeshing DooSabin", "remeshing DooSabinBC", "remeshing DooSabinBCNew",
  "remeshing Dual", "remeshing DualCheckerBoard", "remeshing DualHexagonPreserving",
  "remeshing DualLoop", "remeshing DualPentagonPreserving", "remeshing DualPentagonal",
  "remeshing DualVertexTrunc", "remeshing Fractal", "remeshing Generic1264",
  "remeshing GlobalStellate", "remeshing HexagonPreserving", "remeshing LinearVertexInsertion",
  "remeshing LoopStyle", "remeshing ModifiedDoubleStellate", "remeshing ModifiedStellate",
  "remeshing Root3", "remeshing Root4", "remeshing Simplest", "remeshing VertexTrunc"
};

// Generous: the slowest row takes a few seconds with the memory checks
const int rowLimit = 60;

} // namespace

class ToolTests : public QObject {
  Q_OBJECT

  Window *window;
  GLWidget *view;
  QVector<Tool> toolList;
  QStringList skippedFound;
  Watchdog watchdog;
  QStringList dialogs;      // seen during the current try
  QStringList seenDialogs;  // all of them, for the summary
  QTimer closer;
  bool refused = false;     // in this row
  FILE *report = nullptr;
  QTemporaryDir openFiles;  // the models with open edges

  typedef meshcheck::Counts Counts;
  Counts counts() { return meshcheck::countsOf(window->mesh()); }
  static QString text(const Counts& c) { return QString::fromStdString(meshcheck::text(c)); }

  // --- Finding things on the screen -------------------------------------------

  GLdouble model[16], proj[16];
  GLint area[4];

  QPoint screen(const Vector3d& p) {
    GLdouble x, y, z;
    gluProject(p[0], p[1], p[2], model, proj, area, &x, &y, &z);
    return QPoint(qRound(x), view->height() - qRound(y));
  }
  int glY(QPoint p) { return view->height() - p.y(); }
  bool onScreen(QPoint p) { return view->rect().adjusted(5, 5, -5, -5).contains(p); }

  // The faces nearest the middle of the view first
  std::vector<DLFLFacePtr> facesByDistance() {
    std::vector<std::pair<int, DLFLFacePtr> > found;
    const QPoint middle = view->rect().center();
    for ( auto it = window->mesh().beginFace(); it != window->mesh().endFace(); ++it ) {
      QPoint p = screen((*it)->geomCentroid());
      if ( onScreen(p) ) found.push_back({ (p - middle).manhattanLength(), *it });
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<DLFLFacePtr> faces;
    for ( auto& f : found ) faces.push_back(f.second);
    return faces;
  }

  // A point inside a face, some way towards a point of its edge
  QPoint towards(DLFLFacePtr f, const Vector3d& to, double part) {
    const Vector3d c = f->geomCentroid();
    return screen(c + part*(to - c));
  }

  QPoint visibleFace(DLFLFacePtr f) {
    QPoint p = screen(f->geomCentroid());
    return view->selectFace(p.x(), glY(p)) == f ? p : QPoint(-1, -1);
  }

  // A point that picks the given corner of the face
  QPoint cornerPoint(DLFLFacePtr f, DLFLFaceVertexPtr c) {
    for ( double part : { 0.7, 0.5, 0.85 } ) {
      QPoint p = towards(f, c->getVertexCoords(), part);
      if ( onScreen(p) && view->selectFace(p.x(), glY(p)) == f && view->selectFaceVertex(f, p.x(), glY(p)) == c )
        return p;
    }
    return QPoint(-1, -1);
  }

  // A point that picks the face and one of its edges, as connecting edges needs.
  // The edge doesn't touch the one to avoid.
  QPoint edgeOfFacePoint(DLFLFacePtr f, DLFLEdgePtr& found, DLFLEdgePtr avoid) {
    DLFLFaceVertexPtr head = f->front(), c = head;
    if ( !head ) return QPoint(-1, -1);
    do {
      DLFLEdgePtr e = c->getEdgePtr();
      DLFLVertexPtr a = c->vertex, b = c->next()->vertex;
      bool touches = false;
      if ( avoid ) {
        DLFLVertexPtr p = avoid->getFaceVertexPtr1()->vertex, q = avoid->getFaceVertexPtr2()->vertex;
        touches = p == a || p == b || q == a || q == b;
      }
      if ( e && !touches ) {
        const Vector3d middle = 0.5*(c->getVertexCoords() + c->next()->getVertexCoords());
        for ( double part : { 0.92, 0.85, 0.96 } ) {
          QPoint p = towards(f, middle, part);
          if ( onScreen(p) && view->selectFace(p.x(), glY(p)) == f && view->selectEdge(p.x(), glY(p)) == e ) {
            found = e;
            return p;
          }
        }
      }
      c = c->next();
    } while ( c != head );
    return QPoint(-1, -1);
  }

  // Where to click for the target, or nothing if the model doesn't have it. On a
  // small face all corners are close together on the screen: then it zooms in to
  // tell two corners apart.
  QVector<QPoint> targets(Target target) {
    QVector<QPoint> points = targetsInView(target);
    for ( int i = 0; i < 4 && points.size() < (needsTwo(target) ? 2 : 1) && window->mesh().num_faces() > 0; i++ ) {
      view->zoomIn();
      points = targetsInView(target);
    }
    return points;
  }

  QVector<QPoint> targetsInView(Target target) {
    view->getView(model, proj, area);
    QVector<QPoint> points;
    auto valid = [](QPoint p) { return p.x() >= 0; };
    const std::vector<DLFLFacePtr> faces = facesByDistance();
    switch ( target ) {
    case OnVertex: {
      std::vector<std::pair<int, DLFLVertexPtr> > found;
      const QPoint middle = view->rect().center();
      for ( auto it = window->mesh().beginVertex(); it != window->mesh().endVertex(); ++it ) {
        QPoint p = screen((*it)->getCoords());
        if ( onScreen(p) ) found.push_back({ (p - middle).manhattanLength(), *it });
      }
      std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
      for ( auto& v : found ) {
        QPoint p = screen(v.second->getCoords());
        if ( view->selectVertex(p.x(), glY(p)) == v.second ) { points << p; break; }
      }
      break;
    }
    case OnEdge:
      for ( DLFLFacePtr f : faces ) {
        if ( !valid(visibleFace(f)) ) continue;
        DLFLFaceVertexPtr head = f->front(), c = head;
        do {
          QPoint p = screen(0.5*(c->getVertexCoords() + c->next()->getVertexCoords()));
          if ( c->getEdgePtr() && onScreen(p) && view->selectEdge(p.x(), glY(p)) == c->getEdgePtr() ) { points << p; break; }
          c = c->next();
        } while ( c != head );
        if ( !points.isEmpty() ) break;
      }
      break;
    case OnFace:
    case OnTwoFaces:
      for ( DLFLFacePtr f : faces ) {
        QPoint p = visibleFace(f);
        if ( valid(p) ) points << p;
        if ( points.size() == (target == OnFace ? 1 : 2) ) break;
      }
      break;
    case OnCorner:
    case OnCornersOfTwoFaces:
      for ( DLFLFacePtr f : faces ) {
        if ( !valid(visibleFace(f)) ) continue;
        QPoint p = cornerPoint(f, f->front());
        if ( valid(p) ) points << p;
        if ( points.size() == (target == OnCorner ? 1 : 2) ) break;
      }
      break;
    case OnTwoCornersOfAFace:
      // Two corners that are not next to each other, if the face has them
      for ( DLFLFacePtr f : faces ) {
        if ( !valid(visibleFace(f)) || f->size() < 3 ) continue;
        std::vector<std::pair<DLFLFaceVertexPtr, QPoint> > found;
        DLFLFaceVertexPtr head = f->front(), c = head;
        do {
          QPoint p = cornerPoint(f, c);
          if ( valid(p) ) found.push_back({ c, p });
          c = c->next();
        } while ( c != head );
        for ( size_t i = 0; i < found.size() && points.isEmpty(); i++ )
          for ( size_t j = i + 1; j < found.size() && points.isEmpty(); j++ ) {
            DLFLFaceVertexPtr a = found[i].first, b = found[j].first;
            if ( f->size() == 3 || (a->next() != b && b->next() != a) ) points << found[i].second << found[j].second;
          }
        if ( !points.isEmpty() ) break;
      }
      break;
    case OnEdgesOfTwoFaces: {
      DLFLEdgePtr first = nullptr, edge = nullptr;
      for ( DLFLFacePtr f : faces ) {
        if ( !valid(visibleFace(f)) ) continue;
        QPoint p = edgeOfFacePoint(f, edge, first);
        if ( valid(p) ) { points << p; first = edge; }
        if ( points.size() == 2 ) break;
      }
      break;
    }
    case Drag:
      break;
    }
    return points;
  }

  // A point where nothing is
  QPoint emptySpace() {
    for ( QPoint p : { QPoint(8, 8), QPoint(view->width() - 8, 8), QPoint(8, view->height() - 8),
                       QPoint(view->width() - 8, view->height() - 8) } )
      if ( !view->selectFace(p.x(), glY(p)) && !view->selectVertex(p.x(), glY(p)) ) return p;
    return QPoint(8, 8);
  }

  // --- Doing things -------------------------------------------------------------

  void click(QPoint p) {
    QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, p);
    QCoreApplication::processEvents();
  }

  void drag(QPoint from, QPoint to) {
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, from);
    QMouseEvent move(QEvent::MouseMove, QPointF(to), view->mapToGlobal(QPointF(to)),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view, &move);
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, to);
    QCoreApplication::processEvents();
  }

  // A fresh model, the view as at the start and nothing selected
  void load(const QString& name) {
    window->setModified(false);
    window->setMode(MainWindow::NormalMode);
    window->clearSelected();
    if ( name == "empty" ) window->newFile();
    else window->openFile(QDir(isOpen(name) ? openFiles.path() : QString(TOPMOD_MODELS)).filePath(name + ".obj"));
    // Materials, texture coordinates, and more digits than a file has
    if ( name != "empty" ) {
      meshcheck::fillWithDigits(window->mesh());
      view->recomputePatches();
      view->recomputeNormals();
    }
    window->clearUndoList();
    window->forgetRedo();
    window->setModified(false);
    view->resetCamera();
    window->clearSelected();
  }

  // The state of every switch in the menus, to put them back after a try
  QHash<QAction*, bool> switches() {
    QHash<QAction*, bool> state;
    for ( QAction *a : window->findChildren<QAction*>() )
      if ( a->isCheckable() ) state[a] = a->isChecked();
    return state;
  }
  void restore(const QHash<QAction*, bool>& before) {
    // First the ones that were on: that also switches off the others in a group
    for ( auto it = before.begin(); it != before.end(); ++it )
      if ( it.value() && !it.key()->isChecked() ) it.key()->trigger();
    for ( auto it = before.begin(); it != before.end(); ++it )
      if ( !it.value() && it.key()->isChecked() ) it.key()->trigger();
  }

  // Closes the windows that a try opened, and notes them
  void closeNewWindows(const QSet<QWidget*>& before) {
    for ( QWidget *w : QApplication::topLevelWidgets() ) {
      if ( !w->isVisible() || before.contains(w) || qobject_cast<QDockWidget*>(w) || qobject_cast<QMenu*>(w) ) continue;
      dialogs << QString("window \"%1\"").arg(w->windowTitle());
      w->close();
    }
  }
  QSet<QWidget*> openWindows() {
    QSet<QWidget*> open;
    for ( QWidget *w : QApplication::topLevelWidgets() ) if ( w->isVisible() ) open.insert(w);
    return open;
  }

  // What a try does: it calls step() after each thing the user does
  typedef std::function<void(const std::function<void()>& step)> Run;

  // The model with every bit of its points, texture coordinates and materials
  QByteArray snapshot() {
    return QCryptographicHash::hash(QByteArray::fromStdString(meshcheck::exactly(window->mesh())), QCryptographicHash::Sha1);
  }

  // The counts, the length of the undo list, the model and its "modified" mark
  // after a step of the user
  struct Step { Counts counts; int undo; QByteArray snapshot; bool modified; };
  Step now() { return { counts(), window->undoSteps(), snapshot(), window->isModified() }; }
  static bool same(const Counts& a, const Counts& b) { return a.v == b.v && a.f == b.f; }

  // Checks the mesh and the drawing, that each step that changed the model marked
  // it modified, so that closing the window asks to save it, and that the step
  // can be undone with one undo
  void check(const QString& what, const QVector<Step>& steps, bool undoExpected, bool openModel, QStringList& problems) {
    int shown = 0;
    if ( !openModel )
      for ( const std::string& p : meshcheck::problems(window->mesh()) )
        if ( shown++ < 3 ) problems << what + "broken mesh, " + QString::fromStdString(p);
    if ( view->grabFramebuffer().isNull() ) problems << what + "doesn't draw";
    // A model just loaded, such as a primitive, has nothing to save
    if ( !undoExpected ) {
      if ( steps.last().modified ) problems << what + "the model it loaded is marked modified";
      return;
    }
    for ( int i = 1; i < steps.size(); i++ )
      if ( steps[i].snapshot != steps[i-1].snapshot && !steps[i].modified ) {
        problems << what + QString("step %1 changed the model but didn't mark it modified").arg(i);
        break;
      }
    for ( int i = steps.size() - 1; i > 0; i-- ) {
      const int pushed = steps[i].undo - steps[i-1].undo;
      if ( pushed == 0 ) {
        if ( !same(steps[i].counts, steps[i-1].counts) ) {
          problems << what + QString("step %1 changed %2 to %3 but left nothing to undo")
                      .arg(i).arg(text(steps[i-1].counts), text(steps[i].counts));
          break;
        }
        continue;
      }
      const QByteArray before = snapshot();
      window->undo();
      if ( pushed > 1 ) problems << what + QString("step %1 needs %2 undos").arg(i).arg(pushed);
      if ( !same(counts(), steps[i-1].counts) ) {
        problems << what + QString("undo of step %1 gives %2 instead of %3")
                    .arg(i).arg(text(counts()), text(steps[i-1].counts));
        break;
      }
      const QByteArray undone = snapshot();
      if ( undone != steps[i-1].snapshot ) problems << what + QString("undo of step %1 gives another model").arg(i);
      // Redo gives the model as it was before the undo, and the next undo takes it back
      window->redo();
      if ( snapshot() != before ) problems << what + QString("redo of step %1 gives another model").arg(i);
      window->undo();
      if ( snapshot() != undone ) problems << what + QString("the second undo of step %1 gives another model").arg(i);
    }
    shown = 0;
    if ( !openModel )
      for ( const std::string& p : meshcheck::problems(window->mesh()) )
      if ( shown++ < 3 ) problems << what + "broken mesh after undo, " + QString::fromStdString(p);
  }

  // Runs one try and checks what it left. With again, it does it once more after
  // undoing it, as a user does who wants another go: if the first time changed
  // anything.
  void attempt(const QString& modelName, const QString& scenario, const Tool& tool,
               const std::function<void()>& prepare, bool again, const Run& run, QStringList& problems) {
    load(modelName);
    if ( prepare ) { prepare(); window->clearUndoList(); window->setModified(false); }
    const QHash<QAction*, bool> state = switches();
    const QSet<QWidget*> open = openWindows();
    dialogs.clear();
    const Step start = now();

    for ( int round = 0; round < (again ? 2 : 1); round++ ) {
      QVector<Step> steps;
      steps << now();
      run([&]() { steps << now(); });
      closeNewWindows(open);
      check(scenario + (round ? " again after undo: " : ": "), steps, !tool.replacesModel, isOpen(modelName), problems);
      if ( report )
        fprintf(report, "%s / %s | %s%s | %s -> %s\n", qPrintable(tool.name), qPrintable(modelName),
                qPrintable(scenario), round ? " again" : "", qPrintable(text(steps.first().counts)), qPrintable(text(steps.last().counts)));
      const bool changed = steps.last().undo != steps.first().undo || !same(steps.last().counts, steps.first().counts);
      if ( tool.replacesModel || !changed ) break;
    }
    restore(state);
    if ( dialogs.join(' ').contains(refusal) ) {
      // Nothing but the message
      refused = true;
      const Step end = now();
      if ( !isOpen(modelName) ) problems << scenario + ": it refuses a closed model";
      if ( end.snapshot != start.snapshot ) problems << scenario + ": it refused and changed the model";
      if ( end.undo != start.undo ) problems << scenario + ": it refused and left something to undo";
      if ( end.modified != start.modified ) problems << scenario + ": it refused and marked the model modified";
      if ( !dialogs.join(' ').contains(QString("open edges: %1.").arg(modelName == "open box" ? 4 : 8)) )
        problems << scenario + ": it doesn't say how many open edges there are";
    }
    if ( !dialogs.isEmpty() ) {
      const QString line = QString("%1 / %2, %3: %4").arg(tool.name, modelName, scenario, dialogs.join(", "));
      qInfo("%s", qPrintable(line));
      seenDialogs << line;
    }
  }

  // Clicks the targets of a mode, or the middle of the view if there are none
  void clickAll(Target target, const QVector<QPoint>& points, const std::function<void()>& step) {
    if ( target == Drag ) { drag(QPoint(10, 10), view->rect().center()); step(); return; }
    if ( points.isEmpty() ) { click(view->rect().center()); step(); return; }
    for ( QPoint p : points ) { click(p); step(); }
  }

  void tryMode(const Tool& tool, const QString& modelName, QStringList& problems) {
    const MainWindow::Mode mode = MainWindow::Mode(tool.value);
    // Holes are punched into a crust, so make one first
    std::function<void()> prepare;
    if ( mode == MainWindow::CrustModeling ) prepare = [this]() { window->crustModeling3(); };

    attempt(modelName, "use", tool, prepare, true, [&](const std::function<void()>& step) {
      window->setMode(mode);
      const QVector<QPoint> points = targets(tool.target);
      if ( modelName != "empty" && tool.target != Drag && points.size() < (needsTwo(tool.target) ? 2 : 1) )
        problems << "use: found nothing to click on";
      clickAll(tool.target, points, step);
    }, problems);
    if ( modelName == "empty" ) return;

    attempt(modelName, "click empty space", tool, prepare, false, [&](const std::function<void()>& step) {
      window->setMode(mode);
      const QVector<QPoint> points = targets(tool.target);
      if ( needsTwo(tool.target) && !points.isEmpty() ) { click(points[0]); step(); }
      if ( tool.target == Drag ) drag(emptySpace(), emptySpace() + QPoint(3, 3));
      else click(emptySpace());
      step();
    }, problems);

    if ( tool.target == Drag ) return;
    attempt(modelName, "click the same twice", tool, prepare, false, [&](const std::function<void()>& step) {
      window->setMode(mode);
      const QVector<QPoint> points = targets(tool.target);
      const QPoint p = points.isEmpty() ? view->rect().center() : points[0];
      click(p); step();
      click(p); step();
    }, problems);
  }

  void tryAction(const Tool& tool, const QString& modelName, QStringList& problems) {
    attempt(modelName, "nothing selected", tool, {}, true, [&](const std::function<void()>& step) {
      tool.action->trigger(); step();
    }, problems);
    if ( !tool.withSelections || modelName == "empty" ) return;
    const struct { const char *name; MainWindow::Mode mode; Target target; } selections[] = {
      { "a face selected", MainWindow::SelectFace, OnFace },
      { "an edge selected", MainWindow::SelectEdge, OnEdge },
      { "a vertex selected", MainWindow::SelectVertex, OnVertex } };
    for ( const auto& s : selections )
      attempt(modelName, s.name, tool, {}, false, [&](const std::function<void()>& step) {
        window->setMode(s.mode);
        const QVector<QPoint> points = targets(s.target);
        if ( points.isEmpty() ) problems << QString(s.name) + ": found nothing to click on";
        else { click(points[0]); step(); }
        tool.action->trigger(); step();
      }, problems);
  }

  void collectActions(QMenu *menu, const QString& path, QSet<QAction*>& seen) {
    for ( QAction *a : menu->actions() ) {
      if ( a->isSeparator() ) continue;
      // A single & marks the key of an item, && stands for &
      const QString name = path + "/" + a->text().replace("&&", "\n").remove('&').replace('\n', '&');
      if ( a->menu() ) { collectActions(a->menu(), name, seen); continue; }
      // The same action can be in two menus
      if ( seen.contains(a) ) continue;
      seen.insert(a);
      bool skip = false;
      for ( const auto& s : skipped ) if ( name == s.path ) { skip = true; skippedFound << name; }
      if ( skip ) continue;
      Tool tool = { Tool::ActionTool, "action " + name, 0, OnFace, a, false, false };
      for ( const char *m : selectionActions ) if ( name.startsWith(m) ) tool.withSelections = true;
      tool.replacesModel = name.startsWith("File/New/") || name.startsWith("Primitives/");
      toolList << tool;
    }
  }

  void closeModalDialogs() {
    if ( QWidget *box = QApplication::activeModalWidget() ) {
      QString what = box->windowTitle();
      if ( QMessageBox *m = qobject_cast<QMessageBox*>(box) ) what += ": " + m->text();
      dialogs << QString("dialog \"%1\"").arg(what.simplified());
      box->close();
    }
  }

private slots:
  void initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    window = new Window();
    view = window->getActive();
    window->resize(1000, 800);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY(view->isValid());
    for ( const auto& m : openModels ) {
      QFile file(QDir(openFiles.path()).filePath(QString(m.name) + ".obj"));
      QVERIFY(file.open(QIODevice::WriteOnly) && file.write(m.file) > 0);
    }
    reportCrashesByRow();
    connect(&closer, &QTimer::timeout, this, &ToolTests::closeModalDialogs);
    closer.start(50);
    if ( const char *name = getenv("TOPMOD_TOOL_REPORT") ) report = fopen(name, "w");

    for ( const Tool& t : modes ) { toolList << t; toolList.last().name = "mode " + t.name; }
    for ( const Tool& t : schemes ) { toolList << t; toolList.last().name = "remeshing " + t.name; }
    QSet<QAction*> seen;
    for ( QAction *a : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( a->menu() ) collectActions(a->menu(), a->text().remove('&'), seen);
    for ( const auto& s : skipped )
      QVERIFY2(skippedFound.contains(s.path), qPrintable(QString("not in the menus any more: ") + s.path));
  }

  void cleanupTestCase() {
    if ( report ) fclose(report);
    if ( !seenDialogs.isEmpty() ) qInfo("Windows that opened:\n  %s", qPrintable(seenDialogs.join("\n  ")));
    window->setModified(false);
    delete window;
  }

  void init() {
    const char *row = QTest::currentDataTag() ? QTest::currentDataTag() : "";
    qstrncpy(currentRow, row, sizeof(currentRow));
    watchdog.arm(row, rowLimit);
  }
  void cleanup() { watchdog.disarm(); }

  void tools_data() {
    QTest::addColumn<int>("index");
    QTest::addColumn<QString>("model");
    const QStringList part = qEnvironmentVariable("TOPMOD_TOOL_PART", "1/1").split('/');
    const int number = part.value(0).toInt(), parts = part.value(1).toInt();
    QVERIFY2(number >= 1 && number <= parts, "TOPMOD_TOOL_PART is not a number of parts such as 2/6");
    int row = 0;
    for ( int i = 0; i < toolList.size(); i++ )
      for ( const char *m : models )
        if ( row++ % parts == number - 1 )
          QTest::newRow(qPrintable(toolList[i].name + " / " + m)) << i << QString(m);
  }

  void tools() {
    QFETCH(int, index);
    QFETCH(QString, model);
    const Tool& tool = toolList[index];
    QStringList problems;
    refused = false;
    switch ( tool.type ) {
    case Tool::ModeTool:
      tryMode(tool, model, problems);
      break;
    case Tool::SchemeTool:
      attempt(model, "use", tool, {}, true, [&](const std::function<void()>& step) {
        window->setRemeshingScheme(MainWindow::RemeshingScheme(tool.value));
        window->performRemeshing(); step();
      }, problems);
      break;
    case Tool::ActionTool:
      tryAction(tool, model, problems);
      break;
    }
    const bool refuses = std::any_of(std::begin(refusing), std::end(refusing), [&](const char *name) { return tool.name == name; });
    if ( isOpen(model) && refused != refuses )
      problems << (refused ? "it refuses this model, and isn't on the list" : "it is on the list, but doesn't refuse this model");
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join("\n   ")));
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
  QApplication app(argc, argv);
  settleDrawing();
  ToolTests tests;
  return QTest::qExec(&tests, argc, argv);
}

#include "gui_tools.moc"
