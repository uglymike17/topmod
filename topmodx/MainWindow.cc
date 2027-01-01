/*
*
* ***** BEGIN GPL LICENSE BLOCK *****
*
* This program is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License
* as published by the Free Software Foundation; either version 2
* of the License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software  Foundation,
* Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*
* The Original Code is Copyright (C) 2005 by xxxxxxxxxxxxxx
* All rights reserved.
*
* The Original Code is: all of this file.
*
* Contributor(s): none yet.
*
* ***** END GPL LICENSE BLOCK *****
*
* Short description of this file
*
* name of .hh file containing function prototypes
*
*/

/****************************************************************************
 **
 **
 ****************************************************************************/
 
#include <QtWidgets>
#include "MainWindow.hh"
#include "ColorMode.hh"
#include "GeneratorOptions.hh"
#ifdef WITH_PYTHON
#include <DLFLModule.hh>
#endif

/*!
	\ingroup gui
	@{
	
	\class MainWindow
	\brief The Main Window of the application.
	
	\note 
	
	\see MainWindow
*/

using namespace std;

WireframeRendererPtr MainWindow::wired;              	//!< WireframeRenderer Pointer
NormalRendererPtr MainWindow::normal;                	//!< NormalRenderer Pointer
LitRendererPtr MainWindow::lit;                       //!< LitRenderer Pointer
TexturedRendererPtr MainWindow::textured;          		//!< TexturedRenderer Pointer
TexturedLitRendererPtr MainWindow::texturedlit; 			//!< TexturedLitRenderer Pointer
PatchRendererPtr MainWindow::patch;		       					//!< PatchRenderer Pointer
ColorableRendererPtr MainWindow::colorable;		       					//!< ColorableRenderer Pointer

//-- Parameters used in various operations on the DLFL object --//
//-- See header file for explanations --//

int MainWindow::drag_startx = 0;
int MainWindow::drag_starty = 0;
bool MainWindow::is_editing = false;

//face area - dave
float MainWindow::face_area_tolerance = 0.05f;
//face color tolerance
float MainWindow::face_color_tolerance = 0.00;

// Edge deletion
bool MainWindow::delete_edge_cleanup = true;

// Handles
int MainWindow::num_segments = 10;
int MainWindow::max_segments = -1;
bool MainWindow::symmetric_weights = true;
double MainWindow::nwt1 = 25.0;
double MainWindow::nwt2 = 25.0;
int MainWindow::num_extra_twists = 0;

// Extrusions
double MainWindow::extrude_dist = 2.0;
double MainWindow::extrude_rot = 0.0;
double MainWindow::extrude_scale = 1.0;
double MainWindow::extrude_angle = 40.0;
double MainWindow::extrude_length1 = 0.5;
double MainWindow::extrude_length2 = 1.0;
double MainWindow::extrude_length3 = 1.0;
double MainWindow::extrude_angle_icosa = 50.0;
double MainWindow::extrude_length1_icosa = 0.5;
double MainWindow::extrude_length2_icosa = 0.7;
double MainWindow::extrude_length3_icosa = 0.8;
int MainWindow::num_extrusions = 1;
double MainWindow::ds_ex_twist = 0.0;
bool MainWindow::dual_mesh_edges_check = false;
bool MainWindow::hexagonalize_dodeca_extrude = false;
double MainWindow::extrude_bendT = 0;
double MainWindow::extrude_bendB = 0;

// Edge subdivision
int MainWindow::num_e_subdivs = 2;

// Split valence 2 vertices
double MainWindow::vertex_split_offset=-0.1;

// Crust modeling
double MainWindow::crust_thickness = 0.5;
double MainWindow::crust_scale_factor = 0.9;
bool MainWindow::crust_cleanup = true;

// Wireframe modeling
double MainWindow::wireframe_thickness = 0.25;
double MainWindow::wireframe2_thickness = 0.25;
double MainWindow::wireframe2_width = 0.25;
bool MainWindow::wireframe_split = true;
double MainWindow::corner_cutting_alpha = 9.0/16.0;


// Column modeling
double MainWindow::column_thickness = 0.25;
int MainWindow::column_segments = 4;

// Subdivision
double MainWindow::twist_factor = 0.0;
double MainWindow::weight_factor = 0.0;
bool MainWindow::doo_sabin_check = true;
double MainWindow::vertex_cutting_offset = 0.25;
double MainWindow::pentagonal_offset = 0.0;
double MainWindow::pentagonal_scale = 0.75;
bool MainWindow::accurate_dual = true;
double MainWindow::checkerboard_thickness = 0.33;
double MainWindow::modified_corner_cutting_thickness = 0.25;

// Added by Doug
double MainWindow::star_offset = 0.0;
double MainWindow::fractal_offset = 1.0;

//Added by Ryan
double MainWindow::pinching_factor = 1;
double MainWindow::pinch_center = 0.5;
double MainWindow::bubble_factor = 1;
double MainWindow::holeHandle_pinching_factor = 1;
double MainWindow::holeHandle_pinch_center = 0.5;
double MainWindow::holeHandle_pinch_width = 1;

// Added by Eric
double MainWindow::substellate_height = 0.0;
double MainWindow::substellate_curve = 0.0;

// Added by bei&cansin dec 09
double MainWindow::domeLength_factor = 1.0 ;
double MainWindow::domeScale_factor = 1.0  ;
double MainWindow::dual1264_scale_factor = 0.7 ;

//dave
// double MainWindow::dooSabinExtrudeTwist_factor = 0.0 ;
double MainWindow::domeExtrudeLength_factor = 1.0 ;
double MainWindow::domeExtrudeScale_factor = 1.0  ;
double MainWindow::domeExtrudeRotation_factor = 0.0  ;

// Added by bei dec 11
double MainWindow::dooSabinBCnewScale_factor = 1.0;
double MainWindow::dooSabinBCnewLength_factor = 1.0;

// Added by bei 12-11-03
double MainWindow::loopLength_factor = 1.0;

// Face subdivision
bool MainWindow::use_quads = true;

// Tile texturing
int MainWindow::tile_tex_n = 2;

// Multi-face handles
MainWindow::MFHAlgo MainWindow::mfh_algo = MainWindow::ConvexHull;
double MainWindow::mfh_scale_factor = 1.0;
double MainWindow::mfh_extrude_dist = 0.5;
bool MainWindow::mfh_use_max_offsets = false;
double MainWindow::mfh_min_adj_factor = 0.01;
bool MainWindow::mfh_make_connections = true;

// Menger Sponge creation
double MainWindow::sponge_thickness = 0.67; // Thickness for Menger Sponge
double MainWindow::sponge_collapse_threshold = 0.0; // Threshold factor for edge collapse
bool MainWindow::sponge_fractional_thickness = false; // Thickness is fractional

//conical sculpting initialization from ozgur
double MainWindow::cutOffsetE_factor = 0.25;
double MainWindow::cutOffsetV_factor = 0.25;
double MainWindow::pnormalBendS_factor = 0;
double MainWindow::pnormalBendT_factor = 0;
bool   MainWindow::global_cut = false;
int    MainWindow::numberofPeels = 90;
bool   MainWindow::selected_cut=true;

//-- Selection count, used as index into selection lists --//
int MainWindow::num_sel_verts = 0;
int MainWindow::num_sel_edges = 0;
int MainWindow::num_sel_faces = 0;
int MainWindow::num_sel_faceverts = 0;

bool MainWindow::deselect_verts = false;
bool MainWindow::deselect_edges = false;
bool MainWindow::deselect_faces = false;
bool MainWindow::deselect_faceverts = false;

// for face loop selection 
DLFLEdgePtr MainWindow::face_loop_start_edge = NULL;
DLFLEdgePtr MainWindow::edge_ring_start_edge = NULL;

//incremental save...
int MainWindow::incremental_save_count = 0;

//paint bucket static color:
QColor MainWindow::paint_bucket_color = QColor(Qt::black); // was written as QColor(0.5,0.5,0.5), which is black too


/**
 * asdflkjasdf
 * asdfl;jkas;df
 **/
MainWindow::MainWindow(char *filename) : object(), mode(NormalMode), selectionmask(MaskVertices), 
																				 undolimit(20), useUndo(true), mSpinBoxMode(None), mIsModified(false), mIsPrimitive(false), mWasPrimitive(false) {
																					
																					
	// Light or dark, before the first window shows
	ColorMode::instance();

	// i18n stuff
	mTranslator = new QTranslator(this);

	//for auto save
	//auto save timer // and connect it to the saveFile slot
	mAutoSaveTimer = new QTimer(this);
	//normals and texture options should go here... eventually
	connect(mAutoSaveTimer, &QTimer::timeout, this, [this]() { if (hasOwnFile()) saveFile(); });


	// #ifdef __APPLE__
	//mac icon
	this->setWindowIcon(QIcon(":/images/topmod.png"));
  // #endif
	//initialize the OpenGL Window GLWidget
	//initialize renderer
	createRenderers();
	setMouseTracking(true);

	active = new GLWidget(500,600, lit, QColor(255,255,255,255),QColor(255,255,255,255) , &object, this);
	// active->switchTo(VPPersp);	
	setRenderer(lit);
	active->redraw();
	active->setMinimumSize(200,200); // so that the window fits on a small screen
	active->setFocusPolicy(Qt::StrongFocus);
	setFocusPolicy(Qt::StrongFocus);
	// active->setResizeEnabled(true);
	//status bar
	mStatusBar = new QStatusBar(this);
	//statusbar is not working!!! it throws off glwidget's pick coordinates.... :(
	setStatusBar(mStatusBar);
	setAttribute(Qt::WA_AcceptDrops, true);
	setWindowFlags(Qt::Window);
	setWindowTitle(tr("newfile[*] - TopMod27"));
	setCurrentFile("untitled");
	// cWidget = new QWidget( );	
	// QWidget *shwidget = new QWidget;
	// QVBoxLayout *vblayout = new QVBoxLayout;
	// vblayout->addWidget(active);
	// shwidget->setLayout(vblayout);
	//accept file drop events
	setAcceptDrops(true);
	/** Setup Main Layout and add the glwidget to it **/
	// layout = new QBoxLayout( QBoxLayout::LeftToRight, this );
	// layout->addWidget(active);
	// layout->setMargin(0);
	// vblayout->setMargin(0);
	// cWidget->setLayout( layout );
	setCentralWidget( active);
#ifdef WITH_PYTHON
	//the script editor widget will be placed into a QDockWidget
	//and will be dockable in the top and bottom sections of the main window	
	mScriptEditorDockWidget = new QDockWidget(tr("Script Editor"), this);
	mScriptEditor = new DLFLScriptEditor( &object, mScriptEditorDockWidget );
	mScriptEditorDockWidget->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
	mScriptEditorDockWidget->setWidget(mScriptEditor);
	addDockWidget(Qt::BottomDockWidgetArea, mScriptEditorDockWidget);
	mScriptEditorDockWidget->hide();
	mScriptEditorDockWidget->setFloating(true);
	// mScriptEditorDockWidget->setGeometry(20,h-320,500,300);
	//mScriptEditorDockWidget->setMaximumHeight(200);
	connect( this, SIGNAL(loadedObject(DLFLObject*,QString)),mScriptEditor, SLOT(loadObject(DLFLObject*,QString)) );
	connect( this, SIGNAL(echoCommand(QString)),mScriptEditor, SLOT(echoCommand(QString)) );
	mScriptEditor->setChangeHook( [this] { return scriptChanging(); } );
	connect( mScriptEditor, SIGNAL(cmdExecuted()), this, SLOT(scriptFinished()) );
	// load() in a script: like File > Open, but it gives what is wrong instead
	// of showing it, and the run of the script keeps the undo step. The model
	// stays marked as changed, because the rest of the script may change it.
	// It is called twice, to check the file and to read it: the first call
	// keeps the mesh of an STL, PLY or OFF file for the second.
	auto mesh = std::make_shared<MeshFile::Mesh>();
	mScriptEditor->setLoader( [this, mesh]( const QString& fileName, bool read ) {
		if ( !read )
			return cannotOpen( fileName, *mesh );
		readFile( fileName, *mesh );
		object.computeNormals(); // the rest of the script may ask for them
		tellOpenEdges( false ); // a script goes on without a click
		*mesh = MeshFile::Mesh();
		return QString();
	} );
#endif


	//Tool options dockwidget must be initialized before setting up the actions
	//the main tool options DockWidget
	mToolOptionsDockWidget = new QDockWidget(tr("Tool Options - Insert Edge"),this);
	// mToolOptionsDockWidget->setFeatures(QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetMovable /* | QDockWidget::DockWidgetClosable*/);
	
	mToolOptionsDockWidget->setAllowedAreas(Qt::NoDockWidgetArea);
	mToolOptionsStackedWidget = new QStackedWidget();
	// mToolOptionsDockWidget->hide();
	mToolOptionsDockWidget->setWidget(mToolOptionsStackedWidget);
	mToolOptionsDockWidget->setFloating(true);
	// mToolOptionsDockWidget->move(width() , 150);
	// mToolOptionsTitleBarLayout = new QBoxLayout(QBoxLayout::LeftToRight);
	// mToolOptionsTitleBarWidget = new QWidget;
	// mToolOptionsTitleBarWidget->setLayout(mToolOptionsTitleBarLayout);
	// mToolOptionsDockWidget->setTitleBarWidget(mToolOptionsTitleBarWidget);
	// mToolOptionsDockWidget->titleBarWidget()->setContentsMargins(0,0,0,0);
	// mToolOptionsDockWidget->move(0,22);
	// mToolOptionsDockWidget->setWindowTitle("Insert Edge Mode");
	// addDockWidget(Qt::TopDockWidgetArea, mToolOptionsDockWidget);
	
	//animated help dockwidget
	initializeAnimatedHelp();
	
	//make a new instance of QShortcutManager
	sm = new QShortcutManager();
	mActionModel = new QStandardItemModel();
	mActionListWidget = new QWidget;

	createActions();

	//instantiate toolbars
	mBasicsMode = new BasicsMode(this, sm, mActionListWidget);
	mExtrusionsMode = new ExtrusionsMode(this, sm, mActionListWidget );
	mConicalMode = new ConicalMode(this, sm);
	mRemeshingMode = new RemeshingMode(this, sm, mActionListWidget);
	mHighgenusMode = new HighgenusMode(this, sm, mActionListWidget);
	mTexturingMode = new TexturingMode(this, sm, mActionListWidget);
	mExperimentalMode = new ExperimentalMode(this, sm, mActionListWidget);
	connect(active, &GLWidget::normalsRecomputed, this, &MainWindow::showModelSize);
	// Up to 1.1 a key for these was saved as if "Handle" were the name
	sm->takeOverMisnamed("High Genus Operations/Add Hole", "Handle", "High Genus Operations/Add Hole/Handle");
	sm->takeOverMisnamed("High Genus Operations/Add Hole", "Handle CV", "High Genus Operations/Add Hole/Handle CV");

	
	#ifdef QCOMPLETER
	mCommandCompleter = new CommandCompleter(mActionListWidget, this);
	#endif
	createToolBars();
	createMenus();
	//initialize the help file...
	initializeHelp();
	//preference dialog
	mSettings = new QSettings(QSettings::defaultFormat(), QSettings::UserScope, "TopMod27");
	mPreferencesDialog = new TopModPreferences(mSettings, sm, this);	
	
	// //testing shortcut context
	// for (int i = 0; i < mActionListWidget->actions().count(); i++){
	// 	mActionListWidget->actions().at(i)->setShortcutContext(Qt::WidgetShortcut);
	// }
	
	//reposition floating windows:
	// mToolOptionsDockWidget->setGeometry(10 + this->x()/*this->active->width()-mToolOptionsDockWidget->width()*/,this->y()+150,mToolOptionsDockWidget->width(),mToolOptionsDockWidget->height());
	// mToolOptionsDockWidget->setFixedSize(mToolOptionsDockWidget->width(),mToolOptionsDockWidget->height());
	
	retranslateUi();
	setExtrusionMode(CubicalExtrude);
	setMode(MainWindow::NormalMode);

	// The language of the last time. Not earlier: everything above is made in English,
	// and the shortcut manager keeps the user's keys by the English names that the
	// entries have while they are registered.
	const QString language = mSettings->value("Language").toString();
	for ( const auto& known : languages() )
		if ( known.first == language ) showLanguage(language);
	
	
	// std::cout << QT_VER << "\n"; 

}

// void MainWindow::setToolOptionsPo

void MainWindow::createActions() {

	//File Menu Actions
	mNewFileAct = new QAction(/*QIcon(":images/folder.png"),*/tr("&New File..."), this);
	sm->registerAction(mNewFileAct, "File Menu", "CTRL+N");
	mNewFileAct->setStatusTip(tr("Open a blank file and clear the undo list"));
	connect(mNewFileAct, SIGNAL(triggered()), this, SLOT(newFile()));
	mActionListWidget->addAction(mNewFileAct);

	mOpenAct = new QAction(modeIcon("folder.png"),tr("&Open..."), this);
	sm->registerAction(mOpenAct, "File Menu", "CTRL+O");
	mOpenAct->setStatusTip(tr("Open an existing file"));
	connect(mOpenAct, SIGNAL(triggered()), this, SLOT(openFile()));
	mActionListWidget->addAction(mOpenAct);
	
	mSaveAct = new QAction(modeIcon("document-save.png"),tr("&Save"), this);
	sm->registerAction(mSaveAct, "File Menu", "CTRL+S");
	mSaveAct->setStatusTip(tr("Save the document to disk"));
	connect(mSaveAct, SIGNAL(triggered()), this, SLOT(saveFile()));
	mActionListWidget->addAction(mSaveAct);

	mSaveAsAct = new QAction(modeIcon("document-save-as.png"),tr("Save &As..."), this);
	sm->registerAction(mSaveAsAct, "File Menu", "CTRL+SHIFT+S");
	mSaveAsAct->setStatusTip(tr("Save the document under a new name"));
	connect(mSaveAsAct, SIGNAL(triggered()), this, SLOT(saveFileAs()));
	mActionListWidget->addAction(mSaveAsAct);

	mSavePatchesAct = new QAction(modeIcon("saveas.png"),tr("Save &Patch OBJ..."), this);
	sm->registerAction(mSavePatchesAct, "File Menu", "");
	mSavePatchesAct->setStatusTip(tr("Save a bezier patch .obj file"));
	connect(mSavePatchesAct, SIGNAL(triggered()), this, SLOT(saveFileBezierOBJ()));
	mActionListWidget->addAction(mSavePatchesAct);

	mSaveLG3dAct = new QAction(modeIcon("saveas.png"),tr("Export LiveGrahpics3D..."), this);
	sm->registerAction(mSaveLG3dAct, "File Menu", "CTRL+ALT+S");
	mSaveLG3dAct->setStatusTip(tr("Export a LiveGraphics3D (*.m) file for embedding into the TopMod Wiki, Warning: you cannot import this file back into TopMod27"));
	connect(mSaveLG3dAct, SIGNAL(triggered()), this, SLOT(saveFileLG3d()));
	mActionListWidget->addAction(mSaveLG3dAct);

	mSaveLG3dSelectedAct = new QAction(modeIcon("saveas.png"),tr("Export LG3d (Sel. Faces)..."), this);
	sm->registerAction(mSaveLG3dSelectedAct, "File Menu", "");
	mSaveLG3dSelectedAct->setStatusTip(tr("Export a LiveGraphics3D (*.m) of the current selected faces file for embedding into the TopMod Wiki, Warning: you cannot import this file back into TopMod27"));
	connect(mSaveLG3dSelectedAct, SIGNAL(triggered()), this, SLOT(saveFileLG3dSelected()));
	mActionListWidget->addAction(mSaveLG3dSelectedAct);

	mExportSTLAct = new QAction(modeIcon("saveas.png"),tr("Export STL..."), this);
	sm->registerAction(mExportSTLAct, "File Menu", "CTRL+ALT+SHIFT+S");
	mExportSTLAct->setStatusTip(tr("Export a stereolithography (*.stl) file for use with various rapid prototyping software and hardware"));
	connect(mExportSTLAct, SIGNAL(triggered()), this, SLOT(saveFileSTL()));
	mActionListWidget->addAction(mExportSTLAct);

	mExportPLYAct = new QAction(modeIcon("saveas.png"),tr("Export PLY..."), this);
	sm->registerAction(mExportPLYAct, "File Menu", "");
	mExportPLYAct->setStatusTip(tr("Export a polygon (*.ply) file, which keeps faces with more than 3 sides"));
	connect(mExportPLYAct, SIGNAL(triggered()), this, SLOT(exportPLY()));
	mActionListWidget->addAction(mExportPLYAct);

	mExportOFFAct = new QAction(modeIcon("saveas.png"),tr("Export OFF..."), this);
	sm->registerAction(mExportOFFAct, "File Menu", "");
	mExportOFFAct->setStatusTip(tr("Export an object file format (*.off) file, which keeps faces with more than 3 sides"));
	connect(mExportOFFAct, SIGNAL(triggered()), this, SLOT(exportOFF()));
	mActionListWidget->addAction(mExportOFFAct);

	mScreenshotViewportAct = new QAction(modeIcon("camera-photo.png"),tr("Save Viewport Screenshot..."), this);
	sm->registerAction(mScreenshotViewportAct, "File Menu", "0");
	mScreenshotViewportAct->setStatusTip(tr("Save a screenshot of the contents of the OpenGL viewport (*.png)"));
	connect(mScreenshotViewportAct, SIGNAL(triggered()), this, SLOT(viewportScreenshot()));
	mActionListWidget->addAction(mScreenshotViewportAct);

	mScreenshotAppAct = new QAction(modeIcon("image-x-generic.png"),tr("Save App Screenshot..."), this);
	sm->registerAction(mScreenshotAppAct, "File Menu", "9");
	mScreenshotAppAct->setStatusTip(tr("Save a screenshot of the entire main application window (*.png)"));
	connect(mScreenshotAppAct, SIGNAL(triggered()), this, SLOT(appScreenshot()));
	mActionListWidget->addAction(mScreenshotAppAct);

	loadTextureAct = new QAction(tr("Load &Texture..."), this);
	sm->registerAction(loadTextureAct, "File Menu", "CTRL+L");
	loadTextureAct->setStatusTip(tr("Load Texture from file"));
	connect(loadTextureAct, SIGNAL(triggered()), this, SLOT(load_texture()));
	mActionListWidget->addAction(loadTextureAct);

	printInfoAct = new QAction(tr("Print &Information"), this);
	sm->registerAction(printInfoAct, "File Menu", "P");
	printInfoAct->setStatusTip(tr("Print Information to the console"));
	connect(printInfoAct, SIGNAL(triggered()), this, SLOT(printSummary()));
	mActionListWidget->addAction(printInfoAct);

	printFaceListAct = new QAction(tr("Print &Face List"), this);
	sm->registerAction(printFaceListAct, "File Menu", "CTRL+ALT+P");
	printFaceListAct->setStatusTip(tr("Print Face List to the console"));
	// connect(printFaceListAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	mActionListWidget->addAction(printFaceListAct);

	printVertexListAct = new QAction(tr("Print &Vertex List"), this);
	sm->registerAction(printVertexListAct, "File Menu", "CTRL+SHIFT+P");
	printVertexListAct->setStatusTip(tr("Save the document under a new name"));
	// connect(printVertexListAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	mActionListWidget->addAction(printVertexListAct);

	printEdgeListAct = new QAction(tr("Print &Edge List"), this);
	sm->registerAction(printEdgeListAct, "File Menu", "CTRL+ALT+SHIFT+P");
	printEdgeListAct->setStatusTip(tr("Print Edge list to the console"));
	// connect(printEdgeListAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	mActionListWidget->addAction(printEdgeListAct);

	mPrintCVListAct = new QAction(tr("Print &CV List"), this);
	sm->registerAction(mPrintCVListAct, "File Menu", "");
	mPrintCVListAct->setStatusTip(tr("Print CV list to the console"));
	// connect(mPrintCVListAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	mActionListWidget->addAction(mPrintCVListAct);

	mExitAct = new QAction(tr("E&xit"), this);
	sm->registerAction(mExitAct, "File Menu", "CTRL+Q");
	mExitAct->setStatusTip(tr("Exit the application"));
	connect(mExitAct, SIGNAL(triggered()), this, SLOT(close()));
	// mActionListWidget->addAction(mExitAct);
	
	//quick command quicksilver like interface
	#ifdef QCOMPLETER
	mQuickCommandAct = new QAction(tr("Quick Command"), this);
	QShortcut *shortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
	connect(shortcut, SIGNAL(activated()), this, SLOT(getCommand()));
	mQuickCommandAct->setStatusTip(tr("Quick Command Access with Autocompletion"));
	connect(mQuickCommandAct, SIGNAL(triggered()), this, SLOT(getCommand()));
	// mActionListWidget->addAction(mQuickCommandAct);
	#endif
	//Edit Menu Actions
	mDeleteSelectedAct = new QAction(/*QIcon(":images/edit-undo.png"),*/ tr("&Delete Selected"), this);
	sm->registerAction(mDeleteSelectedAct, "Edit Menu", "Del");
	mDeleteSelectedAct->setStatusTip(tr("Delete Selected"));
	connect(mDeleteSelectedAct, SIGNAL(triggered()), this, SLOT(deleteSelected()));
	mActionListWidget->addAction(mDeleteSelectedAct);

	mUndoAct = new QAction(modeIcon("edit-undo.png"), tr("&Undo"), this);
	sm->registerAction(mUndoAct, "Edit Menu", "CTRL+Z");
	mUndoAct->setStatusTip(tr("Undo the last operation"));
	connect(mUndoAct, SIGNAL(triggered()), this, SLOT(undo()));
	mActionListWidget->addAction(mUndoAct);

	mRedoAct = new QAction(modeIcon("edit-redo.png"), tr("&Redo"), this);
	sm->registerAction(mRedoAct, "Edit Menu", "CTRL+SHIFT+Z");
	mRedoAct->setStatusTip(tr("Redo the last operation"));
	connect(mRedoAct, SIGNAL(triggered()), this, SLOT(redo()));
	mActionListWidget->addAction(mRedoAct);

	mClearUndoListAct = new QAction(tr("&Clear Undo List"), this);
	// No shortcut: Ctrl+Shift+Z is Redo, and this one can't be undone
	sm->registerAction(mClearUndoListAct, "Edit Menu", "");
	mClearUndoListAct->setStatusTip(tr("Clear the Undo List to free up some memory"));
	connect(mClearUndoListAct, SIGNAL(triggered()), this, SLOT(clearUndoList()));
	mActionListWidget->addAction(mClearUndoListAct);

	//View Menu Actions
	mPerspViewAct = new QAction( tr("&Reset Camera"), this);
	sm->registerAction(mPerspViewAct, "View Menu", "F");
	mPerspViewAct->setStatusTip(tr("Reset Camera Position to default"));
	connect(mPerspViewAct, SIGNAL(triggered()), this, SLOT(switchPerspView()));
	mActionListWidget->addAction(mPerspViewAct);


	mZoomInAct = new QAction( tr("Zoom In"), this);
	sm->registerAction(mZoomInAct, "Display", "ALT+=");
	mZoomInAct->setStatusTip(tr("Zoom in on the Model"));
	connect(mZoomInAct, SIGNAL(triggered()), active, SLOT(zoomIn()));
	// mActionListWidget->addAction(mZoomInAct);

	mZoomOutAct = new QAction( tr("Zoom Out"), this);
	sm->registerAction(mZoomOutAct, "Display", "ALT+-");
	mZoomOutAct->setStatusTip(tr("Zoom in on the Model"));
	connect(mZoomOutAct, SIGNAL(triggered()), active, SLOT(zoomOut()));

	// mTopViewAct = new QAction( tr("&Top View"), this);
	// sm->registerAction(mTopViewAct, "View Menu", "");
	// mTopViewAct->setStatusTip(tr("Switch to Top View"));
	// connect(mTopViewAct, SIGNAL(triggered()), this, SLOT(switchTopView()));
	// // mActionListWidget->addAction(mTopViewAct);
	// 
	// mBottomViewAct = new QAction( tr("&Bottom View"), this);
	// sm->registerAction(mBottomViewAct, "View Menu", "");
	// mBottomViewAct->setStatusTip(tr("Switch to Bottom View"));
	// connect(mBottomViewAct, SIGNAL(triggered()), this, SLOT(switchBottomView()));
	// // mActionListWidget->addAction(mBottomViewAct);
	// 
	// mFrontViewAct = new QAction( tr("&Front View"), this);
	// sm->registerAction(mFrontViewAct, "View Menu", "");
	// mFrontViewAct->setStatusTip(tr("Switch to Front View"));
	// connect(mFrontViewAct, SIGNAL(triggered()), this, SLOT(switchFrontView()));
	// // mActionListWidget->addAction(mFrontViewAct);
	// 
	// mBackViewAct = new QAction( tr("B&ack View"), this);
	// sm->registerAction(mBackViewAct, "View Menu", "");
	// mBackViewAct->setStatusTip(tr("Switch to Back View"));
	// connect(mBackViewAct, SIGNAL(triggered()), this, SLOT(switchBackView()));
	// // mActionListWidget->addAction(mBackViewAct);
	// 
	// mLeftViewAct = new QAction( tr("&Left View"), this);
	// sm->registerAction(mLeftViewAct, "View Menu", "");
	// mLeftViewAct->setStatusTip(tr("Switch to Left View"));
	// connect(mLeftViewAct, SIGNAL(triggered()), this, SLOT(switchLeftView()));
	// // mActionListWidget->addAction(mLeftViewAct);
	// 
	// mRightViewAct = new QAction( tr("&Right View"), this);
	// sm->registerAction(mRightViewAct, "View Menu", "");
	// mRightViewAct->setStatusTip(tr("Switch to Right View"));
	// connect(mRightViewAct, SIGNAL(triggered()), this, SLOT(switchRightView()));
	// // mActionListWidget->addAction(mRightViewAct);

	//Display Menu Actions
	mFullscreenAct = new QAction(modeIcon("view-fullscreen.png"),tr("&Full Screen"), this);
	mFullscreenAct->setCheckable(true);
	sm->registerAction( mFullscreenAct, "Display Menu", "ALT+F");
	mFullscreenAct->setStatusTip(tr("Toggle Full Screen"));
	connect(mFullscreenAct, SIGNAL(triggered()), this, SLOT(toggleFullScreen()) );
	mActionListWidget->addAction(mFullscreenAct);

	showVerticesAct = new QAction(tr("Show &Vertices"), this);
	showVerticesAct->setCheckable(true);
	sm->registerAction(showVerticesAct, "Display Menu", "V");
	connect(showVerticesAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleVertices()));
	mActionListWidget->addAction(showVerticesAct);

	mShowFaceIDsAct = new QAction(tr("Show &Face IDs"), this);
	mShowFaceIDsAct->setCheckable(true);
	sm->registerAction(mShowFaceIDsAct, "Display Menu", "CTRL+F");
	connect(mShowFaceIDsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleFaceIDs()));
	mActionListWidget->addAction(mShowFaceIDsAct);

	mShowEdgeIDsAct = new QAction(tr("Show &Edge IDs"), this);
	mShowEdgeIDsAct->setCheckable(true);
	sm->registerAction(mShowEdgeIDsAct, "Display Menu", "CTRL+E");
	connect(mShowEdgeIDsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleEdgeIDs()));
	mActionListWidget->addAction(mShowEdgeIDsAct);

	mShowVertexIDsAct = new QAction(tr("Show &Vertex IDs"), this);
	mShowVertexIDsAct->setCheckable(true);
	sm->registerAction(mShowVertexIDsAct, "Display Menu", "CTRL+V");
	connect(mShowVertexIDsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleVertexIDs()));
	mActionListWidget->addAction(mShowVertexIDsAct);

	mShowSelectedIDsAct = new QAction(tr("Show &Selected IDs"), this);
	mShowSelectedIDsAct->setCheckable(true);
	sm->registerAction(mShowSelectedIDsAct, "Display Menu", "SHIFT+D");
	connect(mShowSelectedIDsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleSelectedIDs()));
	mActionListWidget->addAction(mShowSelectedIDsAct);

	showSilhouetteAct = new QAction(tr("Show &Silhouette"), this);
	showSilhouetteAct->setCheckable(true);
	sm->registerAction(showSilhouetteAct, "Display Menu", "S" );
	connect(showSilhouetteAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleSilhouette()));
	mActionListWidget->addAction(showSilhouetteAct);

	showWireframeAct = new QAction(tr("Show &Wireframe"), this);
	showWireframeAct->setCheckable(true);
	showWireframeAct->setChecked(true);
	sm->registerAction(showWireframeAct, "Display Menu", "W");
	connect(showWireframeAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleWireframe()));
	mActionListWidget->addAction(showWireframeAct);

	showCoordinateAxesAct = new QAction(tr("Show &Coordinate Axes"), this);
	showCoordinateAxesAct->setCheckable(true);
	sm->registerAction(showCoordinateAxesAct, "Display Menu", "X");
	connect(showCoordinateAxesAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleAxes()));
	mActionListWidget->addAction(showCoordinateAxesAct);

	objectOrientationAct = new QAction(tr("Reverse Object"), this);
	objectOrientationAct->setCheckable(true);
	sm->registerAction(objectOrientationAct, "Display Menu", "R");
	connect(objectOrientationAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleObjectOrientation()));
	mActionListWidget->addAction(objectOrientationAct);

	mShowNormalsAct = new QAction(tr("Show &Normals"), this);
	mShowNormalsAct->setCheckable(true);
	sm->registerAction(mShowNormalsAct, "Display Menu", "N");
	connect(mShowNormalsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleNormals()));
	mActionListWidget->addAction(mShowNormalsAct);

	mShowFaceCentroidsAct = new QAction(tr("Show &Face Centroids"), this);
	mShowFaceCentroidsAct->setCheckable(true);
	sm->registerAction(mShowFaceCentroidsAct, "Display Menu", "C");
	// objectOrienationAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(mShowFaceCentroidsAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleFaceCentroids()));
	mActionListWidget->addAction(mShowFaceCentroidsAct);

	showGridAct = new QAction(tr("Show &Grid"), this);
	showGridAct->setCheckable(true);
	showGridAct->setEnabled(false);
	sm->registerAction(showGridAct, "Display Menu", "G");
	// showGridAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(showGridAct, SIGNAL(triggered()), getActive(), SLOT(toggleGrid()));
	mActionListWidget->addAction(showGridAct);

	showHUDAct = new QAction(tr("Show &Heads Up Display"), this);
	showHUDAct->setCheckable(true);
	sm->registerAction(showHUDAct, "Display Menu", "H");
	showHUDAct->setStatusTip(tr("Show the Heads Up Display"));
	connect(showHUDAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleHUD()));
	mActionListWidget->addAction(showHUDAct);

	
	mAntialiasingAct = new QAction(tr("Toggle &Antialiasing"), this);
	mAntialiasingAct->setCheckable(true);
	mAntialiasingAct->setChecked(false);	
	sm->registerAction(mAntialiasingAct, "Display Menu", "K");
	mAntialiasingAct->setStatusTip(tr("Toggle Antialiasing"));
	connect(mAntialiasingAct, SIGNAL(triggered()), this->getActive(), SLOT(toggleAntialiasing()));
	mActionListWidget->addAction(mAntialiasingAct);

#ifdef WITH_PYTHON
	mShowScriptEditorAct = mScriptEditorDockWidget->toggleViewAction();//new QAction(tr("Show Script &Editor"), this);
	mShowScriptEditorAct->setStatusTip( tr("Show the script editor to execute DLFL commands") );
	// Not Ctrl+Shift+E, which is Subdivide Selected Edges
	sm->registerAction(mShowScriptEditorAct, "Window Menu", "CTRL+SHIFT+J");
	mActionListWidget->addAction(mShowScriptEditorAct);
#endif


	mShowToolOptionsAct = mToolOptionsDockWidget->toggleViewAction();
	mShowToolOptionsAct->setStatusTip( tr("Show the tool options window") );
	sm->registerAction(mShowToolOptionsAct, "Window Menu", "O");
	mActionListWidget->addAction(mShowToolOptionsAct);

	mShowAnimatedHelpAct = mAnimatedHelpDockWidget->toggleViewAction();// new QAction(tr("Show Animated Hel&p"), this);
	// mShowAnimatedHelpAct->setCheckable(true);
	mShowAnimatedHelpAct->setStatusTip( tr("Show/Hide the animated help window") );
	// connect(mShowAnimatedHelpAct, SIGNAL(triggered()), this, SLOT(showHideAnimatedHelp()));
	sm->registerAction(mShowAnimatedHelpAct, "Window Menu", "SHIFT+H");
	mActionListWidget->addAction(mShowAnimatedHelpAct);

		//Renderer Menu Actions
	wireframeRendererAct = new QAction(tr("&Wireframe Renderer"), this);
	wireframeRendererAct->setCheckable(true);
	sm->registerAction(wireframeRendererAct, "Renderer Menu", "1");
	wireframeRendererAct->setStatusTip(tr("Switch the current renderer to Wireframe"));
	connect(wireframeRendererAct, SIGNAL(triggered()), this, SLOT(useWireframeRenderer()));	
	mActionListWidget->addAction(wireframeRendererAct);

	normalRendererAct = new QAction(tr("&Normal Renderer"), this);
	normalRendererAct->setCheckable(true);
	sm->registerAction(normalRendererAct, "Renderer Menu", "2");
	normalRendererAct->setStatusTip(tr("Switch the current renderer to Normal"));
	connect(normalRendererAct, SIGNAL(triggered()), this, SLOT(useNormalRenderer()));
	mActionListWidget->addAction(normalRendererAct);

	lightedRendererAct = new QAction(tr("&Lighted Renderer"), this);
	lightedRendererAct->setCheckable(true);
	sm->registerAction(lightedRendererAct, "Renderer Menu", "3");
	lightedRendererAct->setStatusTip(tr("Switch the current renderer to Lighted"));
	connect(lightedRendererAct, SIGNAL(triggered()), this, SLOT(useLightedRenderer()));
	mActionListWidget->addAction(lightedRendererAct);

	texturedRendererAct = new QAction(tr("&Textured Renderer"), this);
	texturedRendererAct->setCheckable(true);
	sm->registerAction(texturedRendererAct, "Renderer Menu", "4");
	texturedRendererAct->setStatusTip(tr("Switch the current renderer to Textured"));
	connect(texturedRendererAct, SIGNAL(triggered()), this, SLOT(useTexturedRenderer()));
	mActionListWidget->addAction(texturedRendererAct);

	texturedLightedAct = new QAction(tr("Te&xtured Lighted Renderer"), this);
	texturedLightedAct->setCheckable(true);
	sm->registerAction(texturedLightedAct, "Renderer Menu", "5");
	texturedLightedAct->setStatusTip(tr("Switch the current renderer to Textured Lit"));
	connect(texturedLightedAct, SIGNAL(triggered()), this, SLOT(useTexturedLitRenderer()));
	mActionListWidget->addAction(texturedLightedAct);

	patchRendererAct = new QAction(tr("&Patch Renderer"), this);
	patchRendererAct->setCheckable(true);
	sm->registerAction(patchRendererAct, "Renderer Menu", "6");
	patchRendererAct->setStatusTip(tr("Switch the current renderer to Patch"));
	connect(patchRendererAct, SIGNAL(triggered()), this, SLOT(usePatchRenderer()));
	mActionListWidget->addAction(patchRendererAct);

	colorableRendererAct = new QAction(tr("&Colorable Renderer"), this);
	colorableRendererAct->setCheckable(true);
	sm->registerAction(colorableRendererAct, "Renderer Menu", "7");
	colorableRendererAct->setStatusTip(tr("Switch the current renderer to Colorable"));
	connect(colorableRendererAct, SIGNAL(triggered()), this, SLOT(useColorableRenderer()));
	mActionListWidget->addAction(colorableRendererAct);

	mRendererActionGroup = new QActionGroup(this);
	mRendererActionGroup->setExclusive(true);
	mRendererActionGroup->addAction(wireframeRendererAct);
	mRendererActionGroup->addAction(normalRendererAct);
	mRendererActionGroup->addAction(lightedRendererAct);
	mRendererActionGroup->addAction(texturedRendererAct);
	mRendererActionGroup->addAction(texturedLightedAct);
	mRendererActionGroup->addAction(patchRendererAct);
	mRendererActionGroup->addAction(colorableRendererAct);
	lightedRendererAct->setChecked(true);

	//PRIMITIVES MENU ACTIONS
	pCubeAct = new QAction(modeIcon("prim_cube.png"), tr("&Cube"), this);
	sm->registerAction(pCubeAct, "Primitives Menu", "CTRL+1");
	pCubeAct->setStatusTip(tr("Load a Cube"));
	connect(pCubeAct, SIGNAL(triggered()), this, SLOT(loadCube()));
	mActionListWidget->addAction(pCubeAct);

	pOctahedronAct = new QAction(modeIcon("prim_octahedron.png"), tr("&Octahedron"), this);
	sm->registerAction(pOctahedronAct, "Primitives Menu", "CTRL+2");
	pOctahedronAct->setStatusTip(tr("Load an octahedron"));
	connect(pOctahedronAct, SIGNAL(triggered()), this, SLOT(loadOctahedron()));
	mActionListWidget->addAction(pOctahedronAct);

	pTetrahedronAct = new QAction(modeIcon("prim_tetrahedron.png"), tr("&Tetrahedron"), this);
	sm->registerAction(pTetrahedronAct, "Primitives Menu", "CTRL+3");
	pTetrahedronAct->setStatusTip(tr("Load a tetrahedron"));
	connect(pTetrahedronAct, SIGNAL(triggered()), this, SLOT(loadTetrahedron()));
	mActionListWidget->addAction(pTetrahedronAct);

	pDodecahedronAct = new QAction(modeIcon("prim_dodecahedron.png"), tr("&Dodecahedron"), this);
	sm->registerAction(pDodecahedronAct, "Primitives Menu", "CTRL+4");
	pDodecahedronAct->setStatusTip(tr("Load a dodecahedron"));
	connect(pDodecahedronAct, SIGNAL(triggered()), this, SLOT(loadDodecahedron()));
	mActionListWidget->addAction(pDodecahedronAct);

	pIcosahedronAct = new QAction(modeIcon("prim_icosahedron.png"), tr("&Icosahedron"), this);
	sm->registerAction(pIcosahedronAct, "Primitives Menu", "CTRL+5");
	pIcosahedronAct->setStatusTip(tr("Load an icosahedron"));
	connect(pIcosahedronAct, SIGNAL(triggered()), this, SLOT(loadIcosahedron()));
	mActionListWidget->addAction(pIcosahedronAct);

	pSoccerBallAct = new QAction(modeIcon("prim_soccerball.png"), tr("&Soccer ball"), this);
	sm->registerAction(pSoccerBallAct, "Primitives Menu", "CTRL+6");
	pSoccerBallAct->setStatusTip(tr("Load a soccer ball"));
	connect(pSoccerBallAct, SIGNAL(triggered()), this, SLOT(loadSoccerball()));
	mActionListWidget->addAction(pSoccerBallAct);

	pGeodesicAct = new QAction(modeIcon("prim_geodesic.png"), tr("&Geodesic Dome"), this);
	sm->registerAction(pGeodesicAct, "Primitives Menu", "CTRL+7");
	pGeodesicAct->setStatusTip(tr("Load a geodesic dome"));
	connect(pGeodesicAct, SIGNAL(triggered()), this, SLOT(loadGeodesic()));
	mActionListWidget->addAction(pGeodesicAct);

	//Object Menu Actions
	subdivideAllEdgesAct = new QAction(tr("Subdivide All &Edges"), this);
	sm->registerAction(subdivideAllEdgesAct, "Tools", "CTRL+D");
	// subdivideAllEdgesAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(subdivideAllEdgesAct, SIGNAL(triggered()), this, SLOT(subdivideAllEdges()));
	mActionListWidget->addAction(subdivideAllEdgesAct);

	planarizeAllFacesAct = new QAction(tr("Planarize All &Faces"), this);
	sm->registerAction(planarizeAllFacesAct, "Tools", "CTRL+P");
	// planarizeAllFacesAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(planarizeAllFacesAct, SIGNAL(triggered()), this, SLOT(planarizeFaces()));
	mActionListWidget->addAction(planarizeAllFacesAct);

	makeObjectSphericalAct = new QAction(tr("Make &Object Spherical"), this);
	sm->registerAction(makeObjectSphericalAct, "Tools", "CTRL+H");
	// makeObjectSphericalAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(makeObjectSphericalAct, SIGNAL(triggered()), this, SLOT(spheralizeObject()));
	mActionListWidget->addAction(makeObjectSphericalAct);

	mCleanup2gonsAct = new QAction(tr("Cleanup 2-gons"), this);
	sm->registerAction(mCleanup2gonsAct, "Tools", "");
	// mCleanup2gonsAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(mCleanup2gonsAct, SIGNAL(triggered()), this, SLOT(cleanup2gons()));
	mActionListWidget->addAction(mCleanup2gonsAct);

	mCleanupWingedVerticesAct = new QAction(tr("Remove valence-2 vertices"), this);
	sm->registerAction(mCleanupWingedVerticesAct, "Tools", "SHIFT+CTRL+V");
	connect(mCleanupWingedVerticesAct, SIGNAL(triggered()), this, SLOT(cleanupWingedVertices()));
	mActionListWidget->addAction(mCleanupWingedVerticesAct);

	mSplitValence2VerticesAct = new QAction(tr("Split valence-2 vertices"), this);
	sm->registerAction(mSplitValence2VerticesAct, "Tools", "");
	connect(mSplitValence2VerticesAct, SIGNAL(triggered()), this, SLOT(splitValence2Vertices()));
	mActionListWidget->addAction(mSplitValence2VerticesAct);

	makeObjectSmoothAct = new QAction(tr("Make Object &Smooth"), this);
	sm->registerAction(makeObjectSmoothAct, "Tools", "CTRL+M");
	// makeObjectSmoothAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(makeObjectSmoothAct, SIGNAL(triggered()), this, SLOT(smoothMesh()));
	mActionListWidget->addAction(makeObjectSmoothAct);

	mPerformCuttingAct = new QAction(tr("Perform Cutting"), this);
	sm->registerAction(mPerformCuttingAct, "Tools", "CTRL+T");
	mPerformCuttingAct->setStatusTip(tr("Cut selected faces, edges, or vertices based on the current selection mask"));
	connect(mPerformCuttingAct, SIGNAL(triggered()), this, SLOT(performCutting()));
	mActionListWidget->addAction(mPerformCuttingAct);

	createCrustScalingAct = new QAction(tr("&Create Crust (Scaling)"), this);
	sm->registerAction(createCrustScalingAct, "Tools", "CTRL+ALT+C");
	createCrustScalingAct->setStatusTip(tr("Create a crust using the currently selected faces with scaling mode"));
	connect(createCrustScalingAct, SIGNAL(triggered()), this, SLOT(crustModeling4()));
	mActionListWidget->addAction(createCrustScalingAct);

	createCrustThicknessAct = new QAction(tr("Create Crust (&Thickness)"), this);
	sm->registerAction(createCrustThicknessAct, "Tools", "CTRL+C");
	createCrustThicknessAct->setStatusTip(tr("Create a crust using the currently selected faces with thickness mode"));
	connect(createCrustThicknessAct, SIGNAL(triggered()), this, SLOT(crustModeling3()));
	mActionListWidget->addAction(createCrustThicknessAct);

	makeWireframeAct = new QAction(tr("Create Wireframe"), this);
	sm->registerAction(makeWireframeAct, "Tools", "CTRL+W");
	makeWireframeAct->setStatusTip(tr("Create a wireframe model using the current options"));
	connect(makeWireframeAct, SIGNAL(triggered()), this, SLOT(makeWireframe()));
	mActionListWidget->addAction(makeWireframeAct);

	makeColumnsAct = new QAction(tr("Create Columns"), this);
	sm->registerAction(makeColumnsAct, "Tools", "CTRL+ALT+W");
	makeColumnsAct->setStatusTip(tr("Create a column model using the current options"));
	connect(makeColumnsAct, SIGNAL(triggered()), this, SLOT(makeWireframeWithColumns()));
	mActionListWidget->addAction(makeColumnsAct);

	makeSierpinskiAct = new QAction(tr("Create Sierpinski"), this);
	sm->registerAction(makeSierpinskiAct, "Tools", "CTRL+K");
	makeSierpinskiAct->setStatusTip(tr("Create a sierpinski tetrahedra"));
	connect(makeSierpinskiAct, SIGNAL(triggered()), this, SLOT(multiConnectMidpoints()));
	mActionListWidget->addAction(makeSierpinskiAct);

	computeLightingAct = new QAction(tr("Compute &Lighting"), this);
	sm->registerAction(computeLightingAct, "Tools", "");
	// computeLightingAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(computeLightingAct, SIGNAL(triggered()), getActive(), SLOT(recomputeLighting()));
	mActionListWidget->addAction(computeLightingAct);

	computeNormalsAndLightingAct = new QAction(tr("Compute &Normals and Lighting"), this);
	sm->registerAction(computeNormalsAndLightingAct, "Tools", "");
	// computeNormalsAndLightingAct->setStatusTip(tr("Copy the current selection's contents to the "
	connect(computeNormalsAndLightingAct, SIGNAL(triggered()), getActive(), SLOT(recomputeNormals()));
	mActionListWidget->addAction(computeNormalsAndLightingAct);

	wholePictureAct = new QAction(tr("&Whole Picture on Each Face"), this);
	sm->registerAction(wholePictureAct, "Tools", "");
	wholePictureAct->setStatusTip(tr("Texture coordinates that show the whole texture upright on every face"));
	connect(wholePictureAct, SIGNAL(triggered()), this, SLOT(assignWholePictures()));
	mActionListWidget->addAction(wholePictureAct);

	pictureAroundAct = new QAction(tr("&Around the Model"), this);
	sm->registerAction(pictureAroundAct, "Tools", "");
	pictureAroundAct->setStatusTip(tr("Texture coordinates that lay the texture on the model from six sides"));
	connect(pictureAroundAct, SIGNAL(triggered()), this, SLOT(assignPictureAround()));
	mActionListWidget->addAction(pictureAroundAct);

	randomTilesAct = new QAction(tr("&Random Tiles"), this);
	sm->registerAction(randomTilesAct, "Tools", "");
	randomTilesAct->setStatusTip(tr("Texture coordinates that show a random tile of the texture on every face"));
	connect(randomTilesAct, SIGNAL(triggered()), this, SLOT(assignTileTexCoords()));
	mActionListWidget->addAction(randomTilesAct);

	// //SELECTION MENU ACTIONS
	mSelectionWindowAct = new QAction(tr("Selection Window"), this);
	sm->registerAction(mSelectionWindowAct, "Selection", "SHIFT+W");
	connect( mSelectionWindowAct , SIGNAL( triggered() ), this, SLOT( selection_window() ) );
	mActionListWidget->addAction(mSelectionWindowAct);
	
	selectVertexAct = new QAction(tr("Select &Vertex"), this);
	sm->registerAction(selectVertexAct, "Selection", "");
	selectVertexAct->setStatusTip(tr("Select a Vertex"));
	connect(selectVertexAct, SIGNAL(triggered()), this, SLOT(select_vertex()));
	mActionListWidget->addAction(selectVertexAct);

	selectMultipleVerticesAct = new QAction(tr("Select Multiple Vertices"), this);
	sm->registerAction(selectMultipleVerticesAct, "Selection", "");
	selectMultipleVerticesAct->setStatusTip(tr("Select multiple vertices"));
	connect(selectMultipleVerticesAct, SIGNAL(triggered()), this, SLOT(select_multiple_vertices()));
	mActionListWidget->addAction(selectMultipleVerticesAct);

	mSelectMultipleAct = new QAction(tr("Select Multiple"), this);
	sm->registerAction(mSelectMultipleAct, "Selection", "SHIFT+M");
	mSelectMultipleAct->setStatusTip(tr("Select multiple"));
	connect(mSelectMultipleAct, SIGNAL(triggered()), this, SLOT(select_multiple()));
	mActionListWidget->addAction(mSelectMultipleAct);

	mEditVertexAct = new QAction(tr("Edit Verte&x"), this);
	sm->registerAction(mEditVertexAct, "Selection", "");
	mEditVertexAct->setStatusTip(tr("Select and Move Vertices one at a time."));
	connect(mEditVertexAct, SIGNAL(triggered()), this, SLOT(edit_vertex()));
	mActionListWidget->addAction(mEditVertexAct);

	selectFaceAct = new QAction(tr("Select &Face"), this);
	sm->registerAction(selectFaceAct, "Selection", "");
	selectFaceAct->setStatusTip(tr("Select One Face. Just for practice. :)"));
	connect(selectFaceAct, SIGNAL(triggered()), this, SLOT(select_face() ) );
	mActionListWidget->addAction(selectFaceAct);

	selectFaceLoopAct = new QAction(tr("Select Face Loo&p"), this);
	sm->registerAction(selectFaceLoopAct, "Selection", "SHIFT+P");
	selectFaceLoopAct->setStatusTip(tr("Select a Face Loop."));
	connect(selectFaceLoopAct, SIGNAL(triggered()), this, SLOT(select_face_loop() ) );
	mActionListWidget->addAction(selectFaceLoopAct);

	selectMultipleFacesAct = new QAction(tr("Select &Multiple Faces"), this);
	sm->registerAction(selectMultipleFacesAct, "Selection", "");
	connect( selectMultipleFacesAct , SIGNAL( triggered() ), this, SLOT( select_multiple_faces() ) );
	mActionListWidget->addAction(selectMultipleFacesAct);

	selectSimilarFacesAct = new QAction(tr("Select &Similar Faces"), this);
	sm->registerAction(selectSimilarFacesAct, "Selection", "SHIFT+G");
	connect( selectSimilarFacesAct , SIGNAL( triggered() ), this, SLOT( select_similar_faces() ) );
	mActionListWidget->addAction(selectSimilarFacesAct);

	mSelectSimilarAct = new QAction(tr("Select Similar"), this);
	sm->registerAction(mSelectSimilarAct, "Selection", "SHIFT+S");
	connect( mSelectSimilarAct , SIGNAL( triggered() ), this, SLOT( select_similar() ) );
	mActionListWidget->addAction(mSelectSimilarAct);

	selectFacesByAreaAct = new QAction(tr("Select Faces By Surf. Area"), this);
	sm->registerAction(selectFacesByAreaAct, "Selection", "CTRL+SHIFT+A");
	connect( selectFacesByAreaAct , SIGNAL( triggered() ), this, SLOT( select_faces_by_area() ) );
	mActionListWidget->addAction(selectFacesByAreaAct);

	selectFacesByColorAct = new QAction(tr("Select Faces By Color"), this);
	sm->registerAction(selectFacesByColorAct, "Selection", "CTRL+SHIFT+C");
	connect( selectFacesByColorAct , SIGNAL( triggered() ), this, SLOT( select_faces_by_color() ) );
	mActionListWidget->addAction(selectFacesByColorAct);

	selectCheckerboardFacesAct = new QAction(tr("C&heckerboard Select Faces"), this);
	sm->registerAction(selectCheckerboardFacesAct, "Selection", "SHIFT+K");
	connect( selectCheckerboardFacesAct , SIGNAL( triggered() ), this, SLOT( select_checkerboard_faces() ) );
	mActionListWidget->addAction(selectCheckerboardFacesAct);

	selectAllAct = new QAction(tr("Select &All"), this);
	sm->registerAction(selectAllAct, "Selection", "CTRL+A");
	connect( selectAllAct , SIGNAL( triggered() ), this, SLOT( selectAll() ) );
	mActionListWidget->addAction(selectAllAct);

	mGrowSelectionAct = new QAction(tr("Grow Selection"), this);
	sm->registerAction(mGrowSelectionAct, "Selection", "=");
	connect( mGrowSelectionAct , SIGNAL( triggered() ), this, SLOT( growSelection() ) );
	mActionListWidget->addAction(mGrowSelectionAct);

	mShrinkSelectionAct = new QAction(tr("Shrink Selection"), this);
	sm->registerAction(mShrinkSelectionAct, "Selection", "-");
	connect( mShrinkSelectionAct , SIGNAL( triggered() ), this, SLOT( shrinkSelection() ) );
	mActionListWidget->addAction(mShrinkSelectionAct);

	selectInverseAct = new QAction(tr("Select &Inverse"), this);
	sm->registerAction(selectInverseAct, "Selection", "CTRL+I");
	connect( selectInverseAct , SIGNAL( triggered() ), this, SLOT( selectInverse() ) );
	mActionListWidget->addAction(selectInverseAct);

	selectEdgeAct = new QAction(tr("Select &Edge"), this);
	sm->registerAction(selectEdgeAct, "Selection", "");
	selectEdgeAct->setStatusTip(tr("Select one Edge"));
	connect( selectEdgeAct , SIGNAL( triggered() ), this,SLOT( select_edge() ) );
	mActionListWidget->addAction(selectEdgeAct);

	selectMultipleEdgesAct = new QAction(tr("Select Multiple Edges"), this);
	sm->registerAction(selectMultipleEdgesAct, "Selection", "");
	selectMultipleEdgesAct->setStatusTip(tr("Select multiple edges"));
	connect( selectMultipleEdgesAct , SIGNAL( triggered() ), this,SLOT( select_multiple_edges() ) );
	mActionListWidget->addAction(selectMultipleEdgesAct);
	
	mCollapseSelectedEdgesAct = new QAction(tr("Collapse Selected Edges"), this);
	sm->registerAction(mCollapseSelectedEdgesAct, "Edit Menu", "ALT+C");
	mCollapseSelectedEdgesAct->setStatusTip(tr("Collapse Selected Edges"));
	connect(mCollapseSelectedEdgesAct, SIGNAL(triggered()), this, SLOT(collapseSelectedEdges()));
	mActionListWidget->addAction(mCollapseSelectedEdgesAct);

	selectEdgeLoopAct = new QAction(tr("Select Edge &Loop"), this);
	sm->registerAction(selectEdgeLoopAct, "Selection", "SHIFT+L");
	selectEdgeLoopAct->setStatusTip(tr("Select an Edge Loop"));
	connect( selectEdgeLoopAct , SIGNAL( triggered() ), this,SLOT( select_edge_loop() ) );
	mActionListWidget->addAction(selectEdgeLoopAct);

	selectEdgeRingAct = new QAction(tr("Select Edge &Ring"), this);
	sm->registerAction(selectEdgeRingAct, "Selection", "SHIFT+R");
	selectEdgeRingAct->setStatusTip(tr("Select an edge ring."));
	connect(selectEdgeRingAct, SIGNAL(triggered()), this, SLOT(select_edge_ring() ) );
	mActionListWidget->addAction(selectEdgeRingAct);

	selectCornerAct = new QAction(tr("Select &Corner"), this);
	sm->registerAction(selectCornerAct, "Selection", "SHIFT+C");
	selectCornerAct->setStatusTip(tr("Select a Corner"));
	connect( selectCornerAct , SIGNAL( triggered() ), this, SLOT( select_corner() ) );
	mActionListWidget->addAction(selectCornerAct);

	exitSelectionModeAct = new QAction(tr("E&xit Selection Mode"), this);
	sm->registerAction(exitSelectionModeAct, "Selection", "SHIFT+X");
	connect( exitSelectionModeAct , SIGNAL( triggered() ), this, SLOT( exit_selection_mode() ) );
	mActionListWidget->addAction(exitSelectionModeAct);

	clearSelectedModeAct = new QAction(tr("&Clear Selected"), this);
	sm->registerAction(clearSelectedModeAct, "Selection", "Escape");
	connect( clearSelectedModeAct , SIGNAL( triggered() ), this, SLOT( clear_selected() ) );
	mActionListWidget->addAction(clearSelectedModeAct);

	selectEdgesFromFacesAct = new QAction(tr("Select Edges from Faces"), this);
	sm->registerAction(selectEdgesFromFacesAct, "Selection", "");
	connect( selectEdgesFromFacesAct , SIGNAL( triggered() ), this, SLOT( selectEdgesFromFaces() ) );
	mActionListWidget->addAction(selectEdgesFromFacesAct);
	
	selectEdgesFromVerticesAct = new QAction(tr("Select Edges from Vertices"), this);
	sm->registerAction(selectEdgesFromVerticesAct, "Selection", "");
	connect( selectEdgesFromVerticesAct , SIGNAL( triggered() ), this, SLOT( selectEdgesFromVertices() ) );
	mActionListWidget->addAction(selectEdgesFromVerticesAct);
	
	selectFacesFromEdgesAct = new QAction(tr("Select Faces from Edges"), this);
	sm->registerAction(selectFacesFromEdgesAct, "Selection", "");
	connect( selectFacesFromEdgesAct , SIGNAL( triggered() ), this, SLOT( selectFacesFromEdges() ) );
	mActionListWidget->addAction(selectFacesFromEdgesAct);
	
	selectFacesFromVerticesAct = new QAction(tr("Select Faces from Vertices"), this);
	sm->registerAction(selectFacesFromVerticesAct, "Selection", "");
	connect( selectFacesFromVerticesAct , SIGNAL( triggered() ), this, SLOT( selectFacesFromVertices() ) );
	mActionListWidget->addAction(selectFacesFromVerticesAct);
	
	selectVerticesFromEdgesAct = new QAction(tr("Select Vertices from Edges"), this);
	sm->registerAction(selectVerticesFromEdgesAct, "Selection", "");
	connect( selectVerticesFromEdgesAct , SIGNAL( triggered() ), this, SLOT( selectVerticesFromEdges() ) );
	mActionListWidget->addAction(selectVerticesFromEdgesAct);
	
	selectVerticesFromFacesAct = new QAction(tr("Select Vertices from Faces"), this);
	sm->registerAction(selectVerticesFromFacesAct, "Selection", "");
	connect( selectVerticesFromFacesAct , SIGNAL( triggered() ), this, SLOT( selectVerticesFromFaces() ) );
	mActionListWidget->addAction(selectVerticesFromFacesAct);

	//selection masks
	mSelectVerticesMaskAct = new QAction(modeIcon("selection-mask-vertices.png"), tr("Select &Vertices"), this);
	mSelectVerticesMaskAct->setCheckable(true);
	sm->registerAction(mSelectVerticesMaskAct, "Selection", "SHIFT+V");
	mSelectVerticesMaskAct->setStatusTip(tr("Select by Component type: Vertices"));
	connect( mSelectVerticesMaskAct , SIGNAL( triggered() ), this, SLOT( selectionMaskVertices() ) );
	mActionListWidget->addAction(mSelectVerticesMaskAct);

	mSelectEdgesMaskAct = new QAction(modeIcon("selection-mask-edges.png"), tr("Select &Edges"), this);
	mSelectEdgesMaskAct->setCheckable(true);
	sm->registerAction(mSelectEdgesMaskAct, "Selection", "SHIFT+E");
	mSelectEdgesMaskAct->setStatusTip(tr("Select by Component type: Edges"));
	connect( mSelectEdgesMaskAct , SIGNAL( triggered() ), this, SLOT( selectionMaskEdges() ) );
	mActionListWidget->addAction(mSelectEdgesMaskAct);

	mSelectFacesMaskAct = new QAction(modeIcon("selection-mask-faces.png"), tr("Select &Faces"), this);
	mSelectFacesMaskAct->setCheckable(true);
	sm->registerAction(mSelectFacesMaskAct, "Selection", "SHIFT+F");
	mSelectFacesMaskAct->setStatusTip(tr("Select by Component type: Faces"));
	connect( mSelectFacesMaskAct , SIGNAL( triggered() ), this, SLOT( selectionMaskFaces() ) );
	mActionListWidget->addAction(mSelectFacesMaskAct);

	// Plural, as for the other masks: the shortcut manager knows an action by
	// its text, and "Select &Corner" is the Select Corner mode, on Shift+C
	mSelectCornersMaskAct = new QAction(modeIcon("selection-mask-corners.png"), tr("Select &Corners"), this);
	mSelectCornersMaskAct->setCheckable(true);
	sm->registerAction(mSelectCornersMaskAct, "Selection", "");
	mSelectCornersMaskAct->setStatusTip(tr("Select by Component type: Corners"));
	connect( mSelectCornersMaskAct , SIGNAL( triggered() ), this, SLOT( selectionMaskCorners() ) );
	mActionListWidget->addAction(mSelectCornersMaskAct);

	mSelectionMaskActionGroup = new QActionGroup(this);
	mSelectionMaskActionGroup->setExclusive(true);
	mSelectionMaskActionGroup->addAction(mSelectVerticesMaskAct);
	mSelectionMaskActionGroup->addAction(mSelectFacesMaskAct);
	mSelectionMaskActionGroup->addAction(mSelectEdgesMaskAct);
	mSelectionMaskActionGroup->addAction(mSelectCornersMaskAct);
	// mSelectCornersMaskAct->setChecked(true);

	//SETTINGS ACTIONS	
	mPreferencesAct = new QAction(modeIcon("preferences-system.png"), tr("&Preferences"), this);
	sm->registerAction(mPreferencesAct, "Settings", "CTRL+,");
	mPreferencesAct->setStatusTip(tr("Open the Preferences Dialog"));
	connect(mPreferencesAct, SIGNAL(triggered()), this, SLOT(openPreferences()));	
	mActionListWidget->addAction(mPreferencesAct);

	//LANGUAGE MENU BAR ACTIONS
	englishAct = new QAction(tr("English"),this);
	englishAct->setCheckable(true);
	connect( englishAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageEnglish() ) );
	sm->registerAction(englishAct, "Languages", "CTRL+ALT+1");
	mActionListWidget->addAction(englishAct);

	spanishAct = new QAction(tr("Spanish"),this);
	spanishAct->setCheckable(true);
	connect( spanishAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageSpanish() ) );
	sm->registerAction(spanishAct, "Languages", "CTRL+ALT+2");
	mActionListWidget->addAction(spanishAct);

	germanAct = new QAction(tr("German"),this);
	germanAct->setCheckable(true);
	connect( germanAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageGerman() ) );
	sm->registerAction(germanAct, "Languages", "CTRL+ALT+3");
	mActionListWidget->addAction(germanAct);

	frenchAct = new QAction(tr("French"),this);
	frenchAct->setCheckable(true);
	connect( frenchAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageFrench() ) );
	sm->registerAction(frenchAct, "Languages", "CTRL+ALT+4");
	mActionListWidget->addAction(frenchAct);
	
	italianAct = new QAction(tr("Italian"),this);
	italianAct->setCheckable(true);
	connect( italianAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageItalian() ) );
	sm->registerAction(italianAct, "Languages", "CTRL+ALT+5");
	mActionListWidget->addAction(italianAct);

	hindiAct = new QAction(tr("Hindi"),this);
	hindiAct->setCheckable(true);
	connect( hindiAct , SIGNAL( triggered() ), this, SLOT  ( setLanguageHindi() ) );
	sm->registerAction(hindiAct, "Languages", "CTRL+ALT+8");
	mActionListWidget->addAction(hindiAct);
	
	mLanguageActionGroup = new QActionGroup(this);
	mLanguageActionGroup->setExclusive(true);
	mLanguageActionGroup->addAction(englishAct);
	mLanguageActionGroup->addAction(spanishAct);
	mLanguageActionGroup->addAction(germanAct);
	mLanguageActionGroup->addAction(frenchAct);
	mLanguageActionGroup->addAction(italianAct);
	mLanguageActionGroup->addAction(hindiAct);
	englishAct->setChecked(true);


	mPaintSelectedFacesAct = new QAction(tr("Paint Selected Faces"), this);
	mPaintSelectedFacesAct->setStatusTip( tr("Paint all Selected Faces") );
	connect(mPaintSelectedFacesAct, SIGNAL(triggered()), this, SLOT(paintSelectedFaces()));
	sm->registerAction(mPaintSelectedFacesAct, "Tools Menu", "CTRL+SHIFT+B");
	mActionListWidget->addAction(mPaintSelectedFacesAct);

	mClearMaterialsAct = new QAction(tr("Clear Materials"), this);
	mClearMaterialsAct->setStatusTip( tr("Clear Materials") );
	connect(mClearMaterialsAct, SIGNAL(triggered()), this, SLOT(clearMaterials()));
	sm->registerAction(mClearMaterialsAct, "Tools Menu", "CTRL+SHIFT+X");
	mActionListWidget->addAction(mClearMaterialsAct);

	mSubdivideSelectedFacesAct = new QAction(tr("Subdivide Selected Faces"), this);
	mSubdivideSelectedFacesAct->setStatusTip( tr("Subdivide all Selected Faces") );
	connect(mSubdivideSelectedFacesAct, SIGNAL(triggered()), this, SLOT(subdivideSelectedFaces()));
	sm->registerAction(mSubdivideSelectedFacesAct, "Tools Menu", "CTRL+B");
	mActionListWidget->addAction(mSubdivideSelectedFacesAct);

	mSubdivideSelectedEdgesAct = new QAction(tr("Subdivide Selected Edges"), this);
	mSubdivideSelectedEdgesAct->setStatusTip( tr("Subdivide all Selected Edges") );
	connect(mSubdivideSelectedEdgesAct, SIGNAL(triggered()), this, SLOT(subdivideSelectedEdges()));
	sm->registerAction(mSubdivideSelectedEdgesAct, "Tools Menu", "CTRL+SHIFT+E");
	mActionListWidget->addAction(mSubdivideSelectedEdgesAct);
	
	mPerformRemeshingAct = new QAction(tr("Perform Remeshing"), this);
	mPerformRemeshingAct->setStatusTip( tr("Perform the current remeshing scheme") );
	connect(mPerformRemeshingAct, SIGNAL(triggered()), this, SLOT(performRemeshing()));
	sm->registerAction(mPerformRemeshingAct, "Remeshing Menu", "CTRL+R");
	mActionListWidget->addAction(mPerformRemeshingAct);

	mPerformExtrusionAct = new QAction(tr("Perform Extrusion"), this);
	mPerformExtrusionAct->setStatusTip( tr("Perform the current extrusion operator on the selected faces") );
	connect(mPerformExtrusionAct, SIGNAL(triggered()), this, SLOT(performExtrusion()));
	sm->registerAction(mPerformExtrusionAct, "Tools Menu", "CTRL+X");
	mActionListWidget->addAction(mPerformExtrusionAct);

	mExtrudeMultipleAct = new QAction(tr("Extrude Multiple Faces"), this);
	mExtrudeMultipleAct->setCheckable(true);
	mExtrudeMultipleAct->setChecked(false);
	mExtrudeMultipleAct->setStatusTip( tr("Check this if you want to be able to select multiple faces and then hit CTRL+X to extrude the selected faces") );
	// connect(mExtrudeMultipleAct, SIGNAL(triggered()), this, SLOT(performExtrusion()));
	sm->registerAction(mExtrudeMultipleAct, "Tools Menu", "M");
	mActionListWidget->addAction(mExtrudeMultipleAct);

	//help menu actions
	mHelpAct = new QAction(modeIcon("applications-internet.png"),tr("&Online Help"), this);
	mHelpAct->setStatusTip( tr("Read about TopMod27 and its keys on GitHub") );
	connect(mHelpAct, SIGNAL(triggered()), this, SLOT(help()));
	sm->registerAction(mHelpAct, "Help Menu", "F1");
	mActionListWidget->addAction(mHelpAct);

	mTopModWebAct = new QAction(modeIcon("applications-internet.png"),tr("&TopMod27 on the Web"), this);
	mTopModWebAct->setStatusTip( tr("Go to the page of TopMod27 on GitHub") );
	connect(mTopModWebAct, SIGNAL(triggered()), this, SLOT(topModWeb()));
	sm->registerAction(mTopModWebAct, "Help Menu", "");
	mActionListWidget->addAction(mTopModWebAct);

	mMeshModelingWebAct = new QAction(modeIcon("applications-internet.png"),tr("Topological Mesh Modeling (Texas A&&M)"), this);
	mMeshModelingWebAct->setStatusTip( tr("Go to the page of the research behind TopMod") );
	connect(mMeshModelingWebAct, SIGNAL(triggered()), this, SLOT(meshModelingWeb()));
	sm->registerAction(mMeshModelingWebAct, "Help Menu", "");
	mActionListWidget->addAction(mMeshModelingWebAct);

	mTopMod3DWebAct = new QAction(modeIcon("applications-internet.png"),tr("TopMod 3D by AMAXIMAL (separate project)"), this);
	mTopMod3DWebAct->setStatusTip( tr("Go to the page of TopMod 3D on GitHub, a new program inspired by TopMod") );
	connect(mTopMod3DWebAct, SIGNAL(triggered()), this, SLOT(topMod3DWeb()));
	sm->registerAction(mTopMod3DWebAct, "Help Menu", "");
	mActionListWidget->addAction(mTopMod3DWebAct);

	mCheckForUpdatesAct = new QAction(modeIcon("applications-internet.png"),tr("&Check for Updates"), this);
	mCheckForUpdatesAct->setStatusTip( tr("See the versions of TopMod27 on GitHub") );
	connect(mCheckForUpdatesAct, SIGNAL(triggered()), this, SLOT(checkForUpdates()));
	sm->registerAction(mCheckForUpdatesAct, "Help Menu", "");
	mActionListWidget->addAction(mCheckForUpdatesAct);

	mAboutAct = new QAction(tr("&About TopMod27"), this);
	mAboutAct->setStatusTip( tr("About TopMod27") );
	connect(mAboutAct, SIGNAL(triggered()), this, SLOT(about()));
	sm->registerAction(mAboutAct, "Help Menu", "");
	mActionListWidget->addAction(mAboutAct);

	mAboutQtAct = new QAction(tr("About &Qt"), this);
	mAboutQtAct->setStatusTip( tr("About Qt") );
	connect(mAboutQtAct, SIGNAL(triggered()), qApp, SLOT(aboutQt()));
	sm->registerAction(mAboutQtAct, "Help Menu", "");
	mActionListWidget->addAction(mAboutQtAct);
	
	mHideToolBarsAct = new QAction(tr("Hide All ToolBars"), this);
	mHideToolBarsAct->setStatusTip( tr("Hide All ToolBars") );
	connect(mHideToolBarsAct, SIGNAL(triggered()), this, SLOT(hideAllToolBars()));
	sm->registerAction(mHideToolBarsAct, "Window Menu", "T");
	mActionListWidget->addAction(mHideToolBarsAct);

	mShowToolBarsAct = new QAction(tr("Show All ToolBars"), this);
	mShowToolBarsAct->setStatusTip( tr("Show All ToolBars") );
	connect(mShowToolBarsAct, SIGNAL(triggered()), this, SLOT(showAllToolBars()));
	sm->registerAction(mShowToolBarsAct, "Window Menu", "SHIFT+T");
	mActionListWidget->addAction(mShowToolBarsAct);

}

void MainWindow::createMenus(){
#ifdef __APPLE__
	menuBar = new QMenuBar(0);
	setMenuBar(menuBar);
	// setUnifiedTitleAndToolBarOnMac(true);
#else
	menuBar = new QMenuBar(this);
	setMenuBar(menuBar);
#endif

	mFileMenu = new QMenu(tr("&File"));
	menuBar->addMenu(mFileMenu);
	mFileMenu->setTearOffEnabled(true);
	
	mNewMenu = new QMenu(tr("&New"));
	mNewMenu->setTearOffEnabled(true);
	mFileMenu->addMenu(mNewMenu);
	mNewMenu->addAction(mNewFileAct);
	mNewMenu->addAction(pCubeAct);
	mNewMenu->addAction(pOctahedronAct);
	mNewMenu->addAction(pTetrahedronAct);
	mNewMenu->addAction(pDodecahedronAct);
	mNewMenu->addAction(pIcosahedronAct);
	mNewMenu->addAction(pSoccerBallAct);
	mNewMenu->addAction(pGeodesicAct);
	

	mExportMenu = new QMenu(tr("&Export"));
	mExportMenu->setIcon(modeIcon("document-save-as.png"));
	// mFileMenu->addAction(mNewFileAct);
	mFileMenu->addAction(mOpenAct);
	mFileMenu->addAction(mSaveAct);
	mFileMenu->addAction(mSaveAsAct);
	mFileMenu->addMenu(mExportMenu);
	mExportMenu->addAction(mSavePatchesAct);
	mExportMenu->addAction(mSaveLG3dAct);
	mExportMenu->addAction(mSaveLG3dSelectedAct);
	mExportMenu->addAction(mExportSTLAct);
	mExportMenu->addAction(mExportPLYAct);
	mExportMenu->addAction(mExportOFFAct);
	mFileMenu->addAction(mScreenshotViewportAct);
	mFileMenu->addAction(mScreenshotAppAct);
	mFileMenu->addSeparator();
	mFileMenu->addAction(loadTextureAct);
	// mFileMenu->addAction(printInfoAct);
	// mFileMenu->addAction(printFaceListAct);
	// mFileMenu->addAction(printVertexListAct);
	// mFileMenu->addAction(printEdgeListAct);
	// mFileMenu->addAction(mPrintCVListAct);
	mFileMenu->addSeparator();
	mFileMenu->addAction(mExitAct);

	mEditMenu = new QMenu(tr("&Edit"));
	menuBar->addMenu(mEditMenu);
	mEditMenu->addAction(mDeleteSelectedAct);
	mEditMenu->addSeparator();	
	mEditMenu->addAction(mUndoAct);
	mEditMenu->addAction(mRedoAct);
	mEditMenu->setTearOffEnabled(true);
	mEditMenu->addSeparator();
	mEditMenu->addAction(mClearUndoListAct);
	mEditMenu->addSeparator();
	mEditMenu->addAction(mPreferencesAct);

	// mViewMenu = new QMenu(tr("&View"));
	// mViewMenu->setTearOffEnabled(true);
	// menuBar->addMenu(mViewMenu);
	// mViewMenu->addAction(mPerspViewAct);
	// mViewMenu->addAction(mTopViewAct);
	// mViewMenu->addAction(mBottomViewAct);
	// mViewMenu->addAction(mLeftViewAct);
	// mViewMenu->addAction(mRightViewAct);
	// mViewMenu->addAction(mFrontViewAct);
	// mViewMenu->addAction(mBackViewAct);

	mDisplayMenu = new QMenu(tr("&Display"));
	mDisplayMenu->setTearOffEnabled(true);
	menuBar->addMenu(mDisplayMenu);
	//this is now a submenu of Display to make everything on the menu bar more compact
	mRendererMenu = new QMenu(tr("&Renderer"));
	mRendererMenu->setTearOffEnabled(true);
	// menuBar->addMenu(rendererMenu);
	mDisplayMenu->addMenu(mRendererMenu);
	mRendererMenu->addAction(wireframeRendererAct);
	mRendererMenu->addAction(normalRendererAct);
	mRendererMenu->addAction(lightedRendererAct);
	mRendererMenu->addAction(texturedRendererAct);
	// texturedRendererAct->setEnabled(false);
	mRendererMenu->addAction(texturedLightedAct);
	// texturedLightedAct->setEnabled(false);
	mRendererMenu->addSeparator()->setText(tr("Special Mode??"));
	mRendererMenu->addAction(patchRendererAct);
	mRendererMenu->addAction(colorableRendererAct);
	
	mDisplayMenu->addAction(mPerspViewAct);
	mDisplayMenu->addAction(showVerticesAct);
	//ID display submenu
	mShowIDsMenu = new QMenu(tr("&Show IDs"));
	mDisplayMenu->addMenu(mShowIDsMenu);
	mShowIDsMenu->setTearOffEnabled(true);
	mShowIDsMenu->addAction(mShowFaceIDsAct);
	mShowIDsMenu->addAction(mShowEdgeIDsAct);
	mShowIDsMenu->addAction(mShowVertexIDsAct);
	mShowIDsMenu->addAction(mShowSelectedIDsAct);
	//more view options
	mDisplayMenu->addAction(showSilhouetteAct);
	mDisplayMenu->addAction(showWireframeAct);
	mDisplayMenu->addAction(showCoordinateAxesAct);
	// mDisplayMenu->addAction(showGridAct); //removed for now 
	mDisplayMenu->addAction(showHUDAct);
	mDisplayMenu->addAction(mAntialiasingAct);
	mDisplayMenu->addAction(objectOrientationAct);
	mDisplayMenu->addAction(mShowNormalsAct);
	mDisplayMenu->addAction(mShowFaceCentroidsAct);
	mDisplayMenu->addAction(mFullscreenAct);
	mDisplayMenu->addAction(mZoomInAct);
	mDisplayMenu->addAction(mZoomOutAct);

	mPrimitivesMenu = new QMenu(tr("&Primitives"));
	mPrimitivesMenu->setTearOffEnabled(true);
	menuBar->addMenu(mPrimitivesMenu);
	mPrimitivesMenu->addAction(pCubeAct);
	mPrimitivesMenu->addAction(pOctahedronAct);
	mPrimitivesMenu->addAction(pTetrahedronAct);
	mPrimitivesMenu->addAction(pDodecahedronAct);
	mPrimitivesMenu->addAction(pIcosahedronAct);
	mPrimitivesMenu->addAction(pSoccerBallAct);
	mPrimitivesMenu->addAction(pGeodesicAct);

#ifdef WITH_PYTHON
	mGeneratorsMenu = new QMenu(tr("&Generators"));
	menuBar->addMenu(mGeneratorsMenu);
	// Filled now, because macOS leaves out an empty menu, and each time it
	// opens, for scripts that were added
	connect(mGeneratorsMenu, &QMenu::aboutToShow, this, [this]() { setGeneratorsFolder(mGeneratorsFolder); });
	// Next to the program as the zip, the installer and the build folder have
	// it, and as the AppImage and TopMod27.app do
	const QDir program(QCoreApplication::applicationDirPath());
	QString generators;
	for ( const char *folder : { "scripts/generators", "../share/topmod27/scripts/generators", "../Resources/scripts/generators" } )
		if ( generators.isEmpty() && program.exists(folder) ) generators = QDir::cleanPath(program.filePath(folder));
	setGeneratorsFolder(generators);
#endif

	mSelectionMenu = new QMenu(tr("&Selection"));
	menuBar->addMenu(mSelectionMenu);
	mSelectionMenu->addAction(selectAllAct);
	mSelectionMenu->addAction(selectInverseAct);
	mSelectionMenu->addAction(mSelectMultipleAct);
	mSelectionMenu->addAction(mSelectSimilarAct);
	mSelectionMenu->addAction(mSelectionWindowAct);
	mSelectionMenu->addAction(mGrowSelectionAct);
	mSelectionMenu->addAction(mShrinkSelectionAct);
	// mSelectionMenu->addAction(exitSelectionModeAct);
	mSelectionMenu->addAction(clearSelectedModeAct);
	mSelectionMenu->addSeparator();
	// mSelectionMenu->addAction(selectEdgeAct);
	// mSelectionMenu->addAction(selectMultipleEdgesAct);
	mSelectionMenu->addAction(selectEdgeLoopAct);
	mSelectionMenu->addAction(selectEdgeRingAct);
	// mSelectionMenu->addAction(mCollapseSelectedEdgesAct);	
	// mSelectionMenu->addAction(mSubdivideSelectedEdgesAct);
	mSelectionMenu->addAction(selectEdgesFromFacesAct);
	mSelectionMenu->addAction(selectEdgesFromVerticesAct);
	mSelectionMenu->addSeparator();
	// mSelectionMenu->addAction(selectFaceAct);
	mSelectionMenu->addAction(selectFaceLoopAct);
	// mSelectionMenu->addAction(selectMultipleFacesAct);
	// mSelectionMenu->addAction(selectSimilarFacesAct);
	mSelectionMenu->addAction(selectFacesByAreaAct);
	mSelectionMenu->addAction(selectFacesByColorAct);
	mSelectionMenu->addAction(selectCheckerboardFacesAct);
	mSelectionMenu->addAction(selectFacesFromEdgesAct);
	mSelectionMenu->addAction(selectFacesFromVerticesAct);
	mSelectionMenu->addSeparator();
	// mSelectionMenu->addAction(selectVertexAct);
	// mSelectionMenu->addAction(selectMultipleVerticesAct);
	mSelectionMenu->addAction(mEditVertexAct);
	mSelectionMenu->addAction(selectVerticesFromFacesAct);
	mSelectionMenu->addAction(selectVerticesFromEdgesAct);
	// mSelectionMenu->addAction(selectCornerAct);
	// mSelectionMenu->addSeparator();
	
	mToolsMenu = new QMenu(tr("&Tools"));
	mToolsMenu->setTearOffEnabled(true);
	mToolsMenu->addMenu(mBasicsMode->getMenu());
	mToolsMenu->addMenu(mExtrusionsMode->getMenu());
	mToolsMenu->addMenu(mConicalMode->getMenu());
	mToolsMenu->addMenu(mHighgenusMode->getMenu());
	mToolsMenu->addMenu(mTexturingMode->getMenu());
	mToolsMenu->addMenu(mExperimentalMode->getMenu());
	#ifdef QCOMPLETER
	mToolsMenu->addAction(mQuickCommandAct);
	#endif
	// mToolsMenu->addAction(mExtrudeMultipleAct);
	mToolsMenu->addAction(mPerformExtrusionAct);
	mToolsMenu->addAction(mSubdivideSelectedFacesAct);
	mToolsMenu->addAction(mSubdivideSelectedEdgesAct);
	mToolsMenu->addAction(mPaintSelectedFacesAct);
	menuBar->addMenu(mToolsMenu);

	mRemeshingMenu = mRemeshingMode->getMenu();
	mRemeshingMenu->addAction(mPerformRemeshingAct);
	mRemeshingMenu->setTearOffEnabled(true);
	menuBar->addMenu(mRemeshingMenu);		

	mObjectMenu = new QMenu(tr("&Object"));
	mObjectMenu->setTearOffEnabled(true);
	mToolsMenu->addMenu(mObjectMenu);
	mObjectMenu->addAction(makeWireframeAct);
	mObjectMenu->addAction(makeColumnsAct);
	mObjectMenu->addAction(makeSierpinskiAct);
	mObjectMenu->addAction(createCrustThicknessAct);
	mObjectMenu->addAction(createCrustScalingAct);
	mObjectMenu->addAction(mPerformCuttingAct);
	mObjectMenu->addAction(subdivideAllEdgesAct);
	mObjectMenu->addAction(planarizeAllFacesAct);
	mObjectMenu->addAction(makeObjectSphericalAct);
	mObjectMenu->addAction(makeObjectSmoothAct);
	mObjectMenu->addSeparator();
	mObjectMenu->addAction(mCleanupWingedVerticesAct);
	mObjectMenu->addAction(mCleanup2gonsAct);
	mObjectMenu->addAction(mSplitValence2VerticesAct);
	mObjectMenu->addSeparator();
	mToolsMenu->addAction(mClearMaterialsAct);
	mObjectMenu->addAction(computeLightingAct);
	mObjectMenu->addAction(computeNormalsAndLightingAct);
	mObjectMenu->addSeparator();
	mTextureCoordinatesMenu = mObjectMenu->addMenu(tr("Assign &Texture Coordinates"));
	mTextureCoordinatesMenu->addAction(wholePictureAct);
	mTextureCoordinatesMenu->addAction(pictureAroundAct);
	mTextureCoordinatesMenu->addAction(randomTilesAct);

	//selection Masks (vertices / edges / faces / face-vertices)
	mSelectionMaskMenu = new QMenu(tr("Selection &Masks"));
	mSelectionMenu->addMenu(mSelectionMaskMenu);
	mSelectionMaskMenu->addAction(mSelectVerticesMaskAct);
	mSelectionMaskMenu->addAction(mSelectFacesMaskAct);
	mSelectionMaskMenu->addAction(mSelectEdgesMaskAct);
	mSelectionMaskMenu->addAction(mSelectCornersMaskAct);

	mWindowMenu = new QMenu(tr("&Window"));
	menuBar->addMenu(mWindowMenu);
	mWindowMenu->addAction(mShowToolOptionsAct);
	#ifdef WITH_PYTHON
	mWindowMenu->addAction(mShowScriptEditorAct);
	#endif
	mWindowMenu->addAction(mShowAnimatedHelpAct);
	// mWindowMenu->addAction(mShowToolBarsAct);
	// mWindowMenu->addAction(mHideToolBarsAct);
	mWindowMenu->addSeparator();
	mWindowMenu->addAction(mEditToolBarAct);
	mWindowMenu->addAction(mSelectionMaskToolBarAct);
	mWindowMenu->addAction(mPrimitivesToolBarAct);
	mWindowMenu->addAction(mToolsToolBarAct);
	mWindowMenu->addAction(mExtrusionToolBarAct);
	mWindowMenu->addAction(mConicalToolBarAct);
	mWindowMenu->addAction(mHighgenusToolBarAct);
	mWindowMenu->addAction(mTexturingToolBarAct);
	mWindowMenu->addAction(mExperimentalToolBarAct);
	mWindowMenu->addAction(mRemeshingToolBarAct);

	mHelpMenu = new QMenu(tr("&Help"));
	menuBar->addMenu(mHelpMenu);
	mHelpMenu->addAction(mHelpAct);
	mHelpMenu->addAction(mCheckForUpdatesAct);
	mHelpMenu->addAction(mTopModWebAct);
	mHelpMenu->addAction(mMeshModelingWebAct);
	mHelpMenu->addAction(mTopMod3DWebAct);
	mHelpMenu->addSeparator();
	mLanguageMenu = new QMenu(tr("&Language"));
	// mLanguageMenu->setTearOffEnabled(true);
	mHelpMenu->addMenu(mLanguageMenu);
	mLanguageMenu->addAction(englishAct);
	mLanguageMenu->addAction(spanishAct);
	mLanguageMenu->addAction(germanAct);
	mLanguageMenu->addAction(frenchAct);
	mLanguageMenu->addAction(italianAct);
	mLanguageMenu->addAction(hindiAct);
	mHelpMenu->addSeparator();
	mHelpMenu->addAction(mAboutAct);
	mHelpMenu->addAction(mAboutQtAct);
		
	mRightClickMenu = new QMenu();

}

void MainWindow::createToolBars() {

	mEditToolBar = new QToolBar(tr("Edit"),this);
	//mEditToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mEditToolBar);
	//mEditToolBar->setFloatable(true);
	mEditToolBar->addAction(mNewFileAct);
	mEditToolBar->addAction(mOpenAct);
	mEditToolBar->addAction(mSaveAsAct);
	mEditToolBar->addAction(mUndoAct);
	mEditToolBar->addAction(mRedoAct);
	mEditToolBar->addAction(mScreenshotViewportAct);
	mEditToolBar->addAction(mScreenshotAppAct);	
	mEditToolBar->setIconSize(QSize(32,32));

	//selection masks toolbar
	mSelectionMaskToolBar = new QToolBar(tr("Selection Masks"));
	// mSelectionMaskToolBar->hide();
	//mSelectionMaskToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mSelectionMaskToolBar);
	mSelectionMaskToolBar->addAction(mSelectVerticesMaskAct);
	mSelectionMaskToolBar->addAction(mSelectFacesMaskAct);
	mSelectionMaskToolBar->addAction(mSelectEdgesMaskAct);
	mSelectionMaskToolBar->addAction(mSelectCornersMaskAct);
	// mSelectionMaskToolBar->setOrientation(Qt::Vertical);

	mPrimitivesToolBar = new QToolBar(tr("Primitives"),this);
	//mPrimitivesToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mPrimitivesToolBar);
	mPrimitivesToolBar->setIconSize(QSize(32,32));
	mPrimitivesToolBar->addAction(pCubeAct);
	mPrimitivesToolBar->addAction(pOctahedronAct);
	mPrimitivesToolBar->addAction(pTetrahedronAct);
	mPrimitivesToolBar->addAction(pDodecahedronAct);
	mPrimitivesToolBar->addAction(pIcosahedronAct);
	mPrimitivesToolBar->addAction(pSoccerBallAct);
	mPrimitivesToolBar->addAction(pGeodesicAct);

	//basic tools - six buttons
	mToolsToolBar = new QToolBar(tr("Tools"),this);
	//mToolsToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mToolsToolBar);
	mToolsToolBar->setIconSize(QSize(32,32));

	addToolBarBreak();

	mExtrusionToolBar = new QToolBar(tr("Extrusion Tools"),this);
	//mExtrusionToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mExtrusionToolBar);
	mExtrusionToolBar->setIconSize(QSize(32,32));

	mConicalToolBar = new QToolBar(tr("Conical Tools"),this);
	addToolBar(Qt::TopToolBarArea,mConicalToolBar);
	mConicalToolBar->setIconSize(QSize(32,32));

	mHighgenusToolBar = new QToolBar(tr("High Genus Tools"),this);
	//mHighgenusToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mHighgenusToolBar);
	mHighgenusToolBar->setIconSize(QSize(32,32));

	mExperimentalToolBar = new QToolBar(tr("Experimental Tools"),this);
	//mHighgenusToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mExperimentalToolBar);
	mExperimentalToolBar->setIconSize(QSize(32,32));

	mTexturingToolBar = new QToolBar(tr("Texturing Tools"),this);
	//mTexturingToolBar->setFloatable(true);
	addToolBar(Qt::TopToolBarArea,mTexturingToolBar);
	mTexturingToolBar->setIconSize(QSize(32,32));

	mRemeshingToolBar = new QToolBar(tr("Remeshing Tools"),this);
	mRemeshingToolBar->setAllowedAreas(Qt::RightToolBarArea);
	mRemeshingToolBar->setOrientation(Qt::Vertical);
	mRemeshingToolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
	//mRemeshingToolBar->setFloatable(false);
	// mRemeshingToolBar->setFloating(true);
	addToolBar(Qt::RightToolBarArea,mRemeshingToolBar);
	// mRemeshingToolBar->setIconSize(QSize(16,16));
	mRemeshingToolBar->hide();

	//tools ction group initialization
	mToolsActionGroup = new QActionGroup(this);
	mToolsActionGroup->setExclusive(true);

	mBasicsMode->addActions(mToolsActionGroup, mToolsToolBar, mToolOptionsStackedWidget);	
	mExtrusionsMode->addActions(mToolsActionGroup, mExtrusionToolBar, mToolOptionsStackedWidget);
	mConicalMode->addActions(mToolsActionGroup, mConicalToolBar, mToolOptionsStackedWidget);

	mRemeshingActionGroup = new QActionGroup(this);
	mRemeshingMode->addActions(mToolsActionGroup, mRemeshingToolBar, mToolOptionsStackedWidget);

	mHighgenusMode->addActions(mToolsActionGroup, mHighgenusToolBar, mToolOptionsStackedWidget);
	mTexturingMode->addActions(mToolsActionGroup, mTexturingToolBar, mToolOptionsStackedWidget);
	mExperimentalMode->addActions(mToolsActionGroup, mExperimentalToolBar, mToolOptionsStackedWidget);

	//window menu toolbar display actions
	mEditToolBarAct 					= mEditToolBar->toggleViewAction();         
	mSelectionMaskToolBarAct 	= mSelectionMaskToolBar->toggleViewAction();
	mPrimitivesToolBarAct     = mPrimitivesToolBar->toggleViewAction();
	mToolsToolBarAct				 	= mToolsToolBar->toggleViewAction();
	mExtrusionToolBarAct 			= mExtrusionToolBar->toggleViewAction();
	mConicalToolBarAct				= mConicalToolBar->toggleViewAction();
	mHighgenusToolBarAct    	= mHighgenusToolBar->toggleViewAction();
	mTexturingToolBarAct  	  = mTexturingToolBar->toggleViewAction();
	mExperimentalToolBarAct  	= mExperimentalToolBar->toggleViewAction();
	mRemeshingToolBarAct	    = mRemeshingToolBar->toggleViewAction();

}

void MainWindow::showAllToolBars(){
	mEditToolBar->show();
	mSelectionMaskToolBar->show();
	mPrimitivesToolBar->show();
	mToolsToolBar->show();
	mExtrusionToolBar->show();
	mConicalToolBar->show();
	mHighgenusToolBar->show();
	mTexturingToolBar->show();
	mExperimentalToolBar->show();
	mRemeshingToolBar->show();
	
}

void MainWindow::hideAllToolBars(){
	mEditToolBar->hide();
	mSelectionMaskToolBar->hide();
	mPrimitivesToolBar->hide();
	mToolsToolBar->hide();
	mExtrusionToolBar->hide();
	mConicalToolBar->hide();
	mHighgenusToolBar->hide();
	mTexturingToolBar->hide();
	mExperimentalToolBar->hide();
	mRemeshingToolBar->hide();
	
}

MainWindow::Places MainWindow::startPlaces(const QRect& available, const QMargins& frame, const QRect& toolOptions, const QRect& scriptEditor) {
	Places places;
	places.window = QRect(QPoint(), QSize(1400, 1120).grownBy(frame).boundedTo(available.size()));
	places.window.moveTo(available.x() + (available.width() - places.window.width())/2, available.y() + (available.height() - places.window.height())/2);
	const QRect inside = places.window.marginsRemoved(frame);
	// Where the model is
	const int half = qMin(inside.width(), inside.height())/6;
	const QRect middle(inside.center() - QPoint(half, half), QSize(2*half, 2*half));

	// Below the tool bars, on the left; on a low screen as far down as it fits
	places.toolOptions = QRect(inside.topLeft() + QPoint(10, 150), toolOptions.size().boundedTo(available.size()));
	places.toolOptions.moveBottom(qMin(places.toolOptions.bottom(), available.bottom()));

	// Where it was the last time. If that is over the model or the tool
	// options, or not on this screen: above the status bar, on the right
	places.scriptEditor = scriptEditor;
	if ( !available.contains(scriptEditor) || scriptEditor.intersects(middle) || scriptEditor.intersects(places.toolOptions) ) {
		const QPoint corner = inside.bottomRight() - QPoint(10, 30);
		const int room = corner.x() - middle.right();
		places.scriptEditor.setSize(scriptEditor.size().boundedTo(QSize(room, corner.y() - inside.top())));
		places.scriptEditor.moveBottomRight(corner);
	}
	return places;
}

void MainWindow::placeAtStart(const QRect& area) {
	const bool again = mStartPlaces.window.isValid();
	winId(); // makes the window, whose frame is known then on Windows and macOS
	const QMargins frame = windowHandle()->frameMargins();
	if ( again && (frame == mStartFrame || isMaximized() || isFullScreen()
			|| (pos() != mStartPlaces.window.topLeft() && geometry().topLeft() != mStartPlaces.window.marginsRemoved(mStartFrame).topLeft())) )
		return;
	// The screen where the window was the last time, if it is still there
	const QScreen *screen = QGuiApplication::screenAt(geometry().center());
	if ( !screen ) screen = QGuiApplication::primaryScreen();
	// A window that hasn't been shown yet doesn't know its frame: count the one
	// of the main window, which is at least as large
	const auto withFrame = [&frame](const QDockWidget *dock) {
		return dock->frameGeometry() == dock->geometry() ? dock->geometry().marginsAdded(frame) : dock->frameGeometry();
	};
	QRect scripts;
#ifdef WITH_PYTHON
	scripts = withFrame(mScriptEditorDockWidget);
#endif
	mStartPlaces = startPlaces(area.isValid() ? area : screen->availableGeometry(), frame, withFrame(mToolOptionsDockWidget), scripts);
	mStartFrame = frame;
	setGeometry(mStartPlaces.window.marginsRemoved(frame));
	mToolOptionsDockWidget->move(mStartPlaces.toolOptions.topLeft());
#ifdef WITH_PYTHON
	mScriptEditorDockWidget->resize(mScriptEditorDockWidget->size() + mStartPlaces.scriptEditor.size() - scripts.size());
	mScriptEditorDockWidget->move(mStartPlaces.scriptEditor.topLeft());
#endif
}

void MainWindow::setToolOptions(QWidget *optionsWidget) {
	mToolOptionsDockWidget->setWindowTitle(tr("Tool Options - ") + optionsWidget->windowTitle());
	mToolOptionsStackedWidget->setCurrentWidget(optionsWidget);
	// show or hide the dockwidget options
	// if (optionsWidget->windowTitle() != "" && mToolOptionsDockWidget->isHidden())
		// mToolOptionsDockWidget->show();
	// else if (!mToolOptionsDockWidget->isHidden() && optionsWidget->windowTitle() == "")
		// mToolOptionsDockWidget->hide();
}

void MainWindow::createStatusBar() {
	statusBar()->showMessage(tr("Welcome to TopMod27"));
}

void MainWindow::closeEvent(QCloseEvent *event) {
//close the help file if it's open... not sure this is necessary
	// if (mAssistantClient)
	// 	mAssistantClient->closeAssistant();

	mPreferencesDialog->saveSettings();
	
	if (maybeSave()) {	
		event->accept();
	} 
	else event->ignore();
}

void MainWindow::newFile(){
	
	if (maybeSave()){
		clearUndoList();
		// The selection points into the mesh that is about to go
		clearSelected();
		// As a new object: destroy() would also remove the default material
		object.reset();
		modelReplaced();
		// Save asks for a name, instead of writing over the file of the last model
		setCurrentFile("untitled");
		mWasPrimitive = mIsPrimitive = false;
		// The patches point into the old mesh
		active->recomputePatches();
		showModelSize();
		active->redraw();
  	}
	else return;
}
 
bool MainWindow::maybeSave() {
	if (this->isModified()) {
		int ret = QMessageBox::warning(this, tr("TopMod27"),
																	 tr("The document has been modified.\n"
																			"Do you want to save your changes?"),
																	 QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
																	 QMessageBox::Yes);
		if (ret == QMessageBox::Yes)
			return this->saveFile();
		else if (ret == QMessageBox::Cancel)
			return false;
	}
	return true;
}

void MainWindow::loadFile(QString fileName) {
	if ( !openFile(fileName) ) return;
	this->setCurrentFile(fileName);
	if ( DLFL::countOpenEdges(object) == 0 )
		statusBar()->showMessage(tr("File loaded"), 2000);
}

void MainWindow::runScript(const QString& fileName) {
#ifdef WITH_PYTHON
	mScriptEditorDockWidget->show();
	mScriptEditor->runFile(fileName);
#else
	QMessageBox::warning(this, tr("TopMod27"), tr("This TopMod27 was built without Python: %1 can't run.")
		.arg(QDir::toNativeSeparators(fileName)));
#endif
}


#ifdef WITH_PYTHON
// In English. my_shape.py is shown as My shape, if it has no title of its own
static QString generatorTitle(const QString& fileName, const Shapes::Description& description) {
	QString text = QString::fromStdString(description.title);
	if ( text.isEmpty() ) {
		text = QFileInfo(fileName).completeBaseName().replace('_', ' ');
		text[0] = text[0].toUpper();
	}
	return text;
}

Shapes::Description MainWindow::describeGenerator(const QString& fileName, bool& found, QString& error) const {
	Shapes::Description description;
	QFile file(fileName);
	found = false;
	error.clear();
	if ( file.open(QIODevice::ReadOnly) )
		error = QString::fromStdString(Shapes::readDescription(file.readAll().toStdString(), description, found));
	return description;
}

// The part of the menu for a group; those without one are in the menu itself
QMenu *MainWindow::generatorsMenu(const QString& group) {
	if ( group.isEmpty() ) return mGeneratorsMenu;
	for ( QMenu *menu : mGeneratorsMenu->findChildren<QMenu*>(Qt::FindDirectChildrenOnly) )
		if ( menu->objectName() == group ) return menu;
	QMenu *menu = mGeneratorsMenu->addMenu(QString(group).replace("&", "&&"));
	menu->setObjectName(group);
	return menu;
}

void MainWindow::setGeneratorsFolder(const QString& folder) {
	mGeneratorsFolder = folder;
	mGeneratorsMenu->clear();
	qDeleteAll(mGeneratorsMenu->findChildren<QMenu*>(Qt::FindDirectChildrenOnly));
	struct Generator { QString title, fileName; };
	QMap<QString, QList<Generator>> groups;
	const QStringList names = folder.isEmpty() ? QStringList()
		: QDir(folder).entryList(QStringList("*.py"), QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
	for ( const QString& name : names ) {
		const QString fileName = QDir(folder).filePath(name);
		bool found;
		QString error; // choosing it tells
		const Shapes::Description description = describeGenerator(fileName, found, error);
		groups[QString::fromStdString(description.group)] << Generator{ generatorText(generatorTitle(fileName, description).toStdString()), fileName };
	}
	// The known groups first, in this order, then others, and at the end, under
	// a line, those without one
	QStringList order = { "Mathematical", "Growth", "Structural" };
	for ( const QString& group : groups.keys() )
		if ( !order.contains(group) && !group.isEmpty() ) order << group;
	order << QString();
	for ( const QString& group : order ) {
		if ( !groups.contains(group) ) continue;
		if ( group.isEmpty() && groups.size() > 1 ) mGeneratorsMenu->addSeparator();
		QMenu *menu = generatorsMenu(group);
		if ( !group.isEmpty() ) menu->setTitle(generatorText(group.toStdString()).replace("&", "&&"));
		QList<Generator>& list = groups[group];
		std::stable_sort(list.begin(), list.end(), [](const Generator& a, const Generator& b) { return a.title.compare(b.title, Qt::CaseInsensitive) < 0; });
		for ( const Generator& generator : list ) {
			QAction *action = menu->addAction(QString(generator.title).replace("&", "&&"));
			action->setStatusTip(tr("Replace the model with one that %1 makes").arg(QDir::toNativeSeparators(generator.fileName)));
			connect(action, &QAction::triggered, this, [this, fileName = generator.fileName]() { runGenerator(fileName); });
		}
	}
	if ( names.isEmpty() )
		mGeneratorsMenu->addAction(tr("No generators found"))->setEnabled(false);
}

void MainWindow::runGenerator(const QString& fileName) {
	bool found;
	QString error;
	const Shapes::Description description = describeGenerator(fileName, found, error);
	if ( !error.isEmpty() )
		QMessageBox::warning(this, tr("TopMod27"), tr("The list of values in %1 is wrong.").arg(QDir::toNativeSeparators(fileName)) + "\n\n" + error);
	else if ( found )
		showGenerator(fileName, description);
	else if ( maybeSave() ) {
		// A generator replaces the model as a primitive does: it asks about the
		// changes first, and the model it replaces is one undo step
		mGenerator = QFileInfo(fileName).completeBaseName() + ".obj";
		mFramed = false;
		runGeneratorScript([this, fileName]() { runScript(fileName); });
	}
}

// The values in the Tool Options window. Its page stays until TopMod27 is
// closed; when the script changes, a new page takes over the values.
void MainWindow::showGenerator(const QString& fileName, const Shapes::Description& description) {
	GeneratorOptions *&page = mGeneratorOptions[fileName];
	GeneratorOptions *old = page;
	if ( !old || old->description() != description ) {
		page = new GeneratorOptions(generatorTitle(fileName, description), description);
		connect(page, &GeneratorOptions::create, this, [this, fileName]() { createFromValues(fileName); });
		// It can get its new title after the window, when the language changes
		connect(page, &QWidget::windowTitleChanged, this, [this, page]() {
			if ( mToolOptionsStackedWidget->currentWidget() == page ) mToolOptionsDockWidget->setWindowTitle(tr("Tool Options - ") + page->windowTitle());
		});
		if ( old ) page->setSettings(old->settings());
		mToolOptionsStackedWidget->addWidget(page);
	}
	setToolOptions(page);
	if ( old && old != page ) old->deleteLater();
	mToolOptionsDockWidget->show();
	mToolOptionsDockWidget->raise();
	// The page can be larger than the tools' pages
	const QRect available = mToolOptionsDockWidget->screen()->availableGeometry();
	const QRect frame = mToolOptionsDockWidget->frameGeometry();
	const QSize size = mToolOptionsDockWidget->size().expandedTo(mToolOptionsDockWidget->minimumSizeHint())
		.boundedTo(available.size() - (frame.size() - mToolOptionsDockWidget->size()));
	QRect place(frame.topLeft(), size + (frame.size() - mToolOptionsDockWidget->size()));
	place.moveRight(qMin(place.right(), available.right()));
	place.moveBottom(qMin(place.bottom(), available.bottom()));
	place.moveLeft(qMax(place.left(), available.left()));
	place.moveTop(qMax(place.top(), available.top()));
	mToolOptionsDockWidget->resize(size);
	mToolOptionsDockWidget->move(place.topLeft());
}

// Create: makes the model with the values of the page
void MainWindow::createFromValues(const QString& fileName) {
	const Shapes::Settings settings = mGeneratorOptions[fileName]->settings();
	// It doesn't ask about a model that only it made
	if ( (mGeneratedBy != fileName || mGeneratedState != mModelState) && !maybeSave() ) return;
	mGenerator = QFileInfo(fileName).completeBaseName() + ".obj";
	bool stopped = false;
	PyDLFL::setValues(&settings);
	PyDLFL::setMeshHook([this, &stopped](size_t faces) {
		if ( faces <= 200000 ) return true;
		QApplication::setOverrideCursor(Qt::ArrowCursor);
		stopped = QMessageBox::question(this, tr("TopMod27"),
			tr("The model will have %1 faces. That many can make TopMod27 slow.\nDo you want to make it?").arg(QLocale().toString(qulonglong(faces))),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes;
		QApplication::restoreOverrideCursor();
		return !stopped;
	});
	const bool made = runGeneratorScript([this, fileName]() { mScriptEditor->runFile(fileName); });
	PyDLFL::setMeshHook(nullptr);
	PyDLFL::setValues(nullptr);
	QString error = mScriptEditor->lastError();
	if ( !error.isEmpty() ) {
		// The script gave createMesh() an empty model and doesn't say why
		if ( error == QString::fromStdString(DLFL::checkMesh({}, {}).error) )
			error = tr("These values give no surface. Change them, for instance make the parts thicker or larger, or go back to the defaults.");
		// It failed after it had changed the model already
		if ( made && useUndo ) { undo(); clearRedoList(); }
		statusBar()->clearMessage();
		if ( !stopped ) QMessageBox::warning(this, tr("TopMod27"), error);
	}
	else if ( made ) {
		frameModel(mGeneratedBy == fileName);
		mGeneratedBy = fileName;
		mGeneratedState = mModelState;
	}
}

// Moves the camera so that the whole model fills most of the view. When the
// same generator made it again, about as large and in the same place, the
// camera stays where the user has it.
void MainWindow::frameModel(bool again) {
	std::vector<Vector3d> points;
	points.reserve(object.num_vertices());
	for ( auto v = object.beginVertex(); v != object.endVertex(); ++v ) points.push_back((*v)->getCoords());
	if ( points.empty() ) return;
	Vector3d low, high;
	object.boundingBox(low, high);
	double size = 0, change = 0;
	for ( int k = 0; k < 3; k++ ) {
		size = qMax(size, mFramedHigh[k] - mFramedLow[k]);
		change = qMax(change, qMax(qAbs(low[k] - mFramedLow[k]), qAbs(high[k] - mFramedHigh[k])));
	}
	if ( again && mFramed && change <= 0.1*size ) return;
	active->frame(points);
	mFramed = true;
	mFramedLow = low;
	mFramedHigh = high;
}

// Runs the script of mGenerator, and tells about the model if there is one
bool MainWindow::runGeneratorScript(const std::function<void()>& run) {
	QApplication::setOverrideCursor(Qt::WaitCursor);
	mGenerated = false;
	run();
	QApplication::restoreOverrideCursor();
	mGenerator.clear();
	if ( !mGenerated ) return false; // it failed; the script editor says why
	// Such a model has so many faces that their edges can hide its shape
	const QString key = showWireframeAct->shortcut().toString(QKeySequence::NativeText);
	QString text = tr("The model has %1 faces").arg(object.num_faces());
	if ( !key.isEmpty() )
		text += (showWireframeAct->isChecked() ? tr(". %1 hides the edges") : tr(". %1 shows the edges")).arg(key);
	statusBar()->showMessage(text);
	return true;
}
#endif

// Save under the given name, without asking anything
bool MainWindow::saveFile(QString fileName) {
	const FileState before = fileState();
	setCurrentFile(fileName);
	mWasPrimitive = mIsPrimitive = false;
	mSaveDirectory = QFileInfo(fileName).absolutePath();
	renameUndoSteps(before);
	return writeFile(fileName, true, true);
}

// True for an OBJ file with curved surfaces but no polygons, such as the
// patches that TopMod27 exports
static bool onlyCurvedSurfaces(const QString& fileName) {
	if ( !fileName.endsWith(".obj", Qt::CaseInsensitive) ) return false;
	QFile file(fileName);
	if ( !file.open(QIODevice::ReadOnly | QIODevice::Text) ) return false;
	bool surfaces = false;
	while ( !file.atEnd() ) {
		const QByteArray word = file.readLine().simplified().split(' ').first();
		if ( word == "f" || word == "fo" ) return false;
		if ( word == "surf" ) surfaces = true;
	}
	return surfaces;
}

// The type of an STL, PLY or OFF file, or None
static MeshFile::Type importType(const QString& fileName) {
	return MeshFile::typeOf(fileName.toStdString());
}

QString MainWindow::cannotOpen(const QString& fileName, MeshFile::Mesh& mesh) {
	QFileInfo info(fileName);
	const QString name = QDir::toNativeSeparators(fileName);
	if ( !info.isFile() || !info.isReadable() )
		return tr("Can't open %1").arg(name);
	if ( importType(fileName) != MeshFile::None ) {
		const std::string why = MeshFile::read(info.absoluteFilePath().toStdString(), mesh);
		return why.empty() ? QString() : tr("Can't read %1: %2").arg(name, QString::fromStdString(why));
	}
	const QString suffix = info.suffix().toLower();
	if ( suffix != "obj" && suffix != "dlfl" )
		return tr("TopMod27 opens only .obj, .dlfl, .stl, .ply and .off files, not %1").arg(name);
	if ( onlyCurvedSurfaces(fileName) )
		return tr("%1 holds only curved surfaces, such as the patches TopMod27 exports. "
			"TopMod27 can open only models made of polygons.").arg(name);
	return QString();
}

// The normals and the light are left to the caller
void MainWindow::readFile(const QString& fileName, const MeshFile::Mesh& mesh) {
	QFileInfo info(fileName);
	mWasPrimitive = false;
	mIsPrimitive = false;

	mSaveDirectory = info.absolutePath();
	setCurrentFile(fileName);
	if ( importType(fileName) != MeshFile::None ) {
		active->clearSelected();
		DLFL::buildMesh(object, mesh.points, mesh.faces);
	}
	else
		readObject(QFile::encodeName(info.absoluteFilePath()).constData(), QFile::encodeName(materialFile(info.absoluteFilePath())).constData());
	active->createPatchObject( );
	modelReplaced();
}

bool MainWindow::openFile(QString fileName){
	MeshFile::Mesh mesh;
	const QString why = cannotOpen(fileName, mesh);
	if ( !why.isEmpty() ) {
		QMessageBox::warning(this, tr("TopMod27"), why);
		return false;
	}
	// Cancel keeps the model, its name and its undo steps
	if (!maybeSave())
		return false;
	if (!curFile.isEmpty() && !undoPush())
		return false;
	readFile(fileName, mesh);

#ifdef WITH_PYTHON
	// Emit and send to python script editor
	DLFLObjectPtr obj = &object;
	if( obj )
		emit loadedObject(obj,fileName);
#endif
	active->recomputeNormals();
	active->redraw();
	tellOpenEdges(true);
	return true;
}

// Some tools don't know open edges, which have a face on one side only; those
// that would fail refuse the model, see DLFLOpenEdges.hh. The message box doesn't wait for an answer, so that a script given with --script
// runs.
size_t MainWindow::tellOpenEdges(bool dialog) {
	const size_t open = DLFL::countOpenEdges(object);
	if ( open == 0 ) return 0;
	statusBar()->showMessage(tr("This model has open edges (%1): some tools can't be used on it, and some give wrong results").arg(open));
	if ( dialog ) {
		QMessageBox *box = new QMessageBox(QMessageBox::Information, tr("TopMod27"),
			tr("This model has open edges: %1. An open edge has a face on one side only.\n\n"
				"Some tools can't be used on such a model, for example the dual. "
				"Some others give wrong results: Catmull-Clark subdivision, for example, makes too many faces.").arg(open),
			QMessageBox::Ok, this);
		box->setAttribute(Qt::WA_DeleteOnClose);
		box->open();
	}
	return open;
}

// The pages of TopMod27 on the web, for the Help menu and About TopMod27. The
// README is that of this version, not the newest one.
static const char *const homePage = "https://github.com/uglymike17/topmod";
static const char *const readmePage = "https://github.com/uglymike17/topmod/blob/" README_REF "/README.md";
static const char *const releasesPage = "https://github.com/uglymike17/topmod/releases";
// Related work, which isn't part of this project
static const char *const meshModelingPage = "https://people.tamu.edu/~ergun/research/topology/index.html";
static const char *const topMod3DPage = "https://github.com/AMAXIMAL/topmod3d";

void MainWindow::about() {
	const QString s = tr("<h3>TopMod27 %1</h3>"
		"<p>Topological mesh modeler</p>"
		"<p>Original TopMod by Ergun Akleman, Vinod Srinivasan and Jianer Chen, Texas A&amp;M University.</p>"
		"<p>Free software under the GNU General Public License, version 2.</p>").arg(VER)
		+ QString("<p><a href=\"%1\">%1</a></p>").arg(homePage)
		// The names as in the Help menu, where && stands for &
		+ QString("<p>%1<br><a href=\"%2\">%3</a><br><a href=\"%4\">%5</a></p>").arg(tr("See also"),
			meshModelingPage, tr("Topological Mesh Modeling (Texas A&&M)").replace("&&", "&amp;"),
			topMod3DPage, tr("TopMod 3D by AMAXIMAL (separate project)"));
	QMessageBox::about(this, tr("About TopMod27"), s);
}

void MainWindow::initializeHelp(){
	// mAssistantClient = new QAssistantClient(QLibraryInfo::location(QLibraryInfo::BinariesPath), this);
	//   QStringList arguments;
	//   arguments << "-profile" << QString("userdoc") + QDir::separator() + QString("topmod.adp");
	//   mAssistantClient->setArguments(arguments);
}

/**
* \brief opens the README on GitHub in the default web browser
*/
void MainWindow::help() {
	QDesktopServices::openUrl(QUrl(readmePage));
}

/**
* \brief opens the page with TopMod27's versions in the default web browser
*/
void MainWindow::checkForUpdates(){
	QDesktopServices::openUrl(QUrl(releasesPage));
}

/**
* \brief opens TopMod27's home page in the default web browser
*/
void MainWindow::topModWeb(){
	QDesktopServices::openUrl(QUrl(homePage));
}

/**
* \brief opens Texas A&M's page on topological mesh modeling in the default web browser
*/
void MainWindow::meshModelingWeb(){
	QDesktopServices::openUrl(QUrl(meshModelingPage));
}

/**
* \brief opens the page of TopMod 3D, a separate project, in the default web browser
*/
void MainWindow::topMod3DWeb(){
	QDesktopServices::openUrl(QUrl(topMod3DPage));
}

void MainWindow::documentWasModified() {
	setWindowModified(this->isModified());
}

void MainWindow::openPreferences() {
	mPreferencesDialog->display();
}


void MainWindow::createRenderers(){
	wired = new WireframeRenderer();
	// wired->setRenderFlags(DLFLRenderer::ShowWireframe);

	normal = new NormalRenderer();
	// normal->setRenderFlags(DLFLRenderer::ShowWireframe);

	lit = new LitRenderer();
	// lit->setRenderFlags(DLFLRenderer::ShowWireframe);

	textured = new TexturedRenderer();
	// textured->setRenderFlags(DLFLRenderer::ShowWireframe);

	texturedlit = new TexturedLitRenderer();
	// texturedlit->setRenderFlags(DLFLRenderer::ShowWireframe);

	patch = new PatchRenderer();
	// patch->setRenderFlags(DLFLRenderer::ShowWireframe);
	colorable = new ColorableRenderer();
}
void MainWindow::destroyRenderers(){
	delete wired;
	delete normal;
	delete lit;
	delete textured;
	delete texturedlit;
	delete patch;
	delete colorable;
};

void MainWindow::setUndoLimit(int limit) {
	undolimit = limit;
}

void MainWindow::toggleUndo(void) {
	if ( useUndo ) useUndo = false;
	else useUndo = true;
}

void MainWindow::doDrag(int x, int y) { // brianb

	DLFLEdgePtrArray septrarr;
	DLFLEdgePtrArray::iterator eit;
	DLFLVertexPtrArray svptrarr;
	DLFLVertexPtrArray::iterator vit;
	DLFLFacePtrArray sfptrarr;
	DLFLFacePtrArray::iterator fit;
	
	int drag_endx = x;
	int drag_endy = y;

	GLdouble 	obj_world[3],  // Object world coordinates
						obj_window[3], // Object window coordinates 
						ms_window[3],  // Mouse start drag window
						ms_world[3],   // Mouse start drag world
						me_window[3],  // Mouse end drag window
						me_world[3];   // Mouse end drag world

	GLdouble modelMatrix[16], projMatrix[16];
	GLint viewport[4];
	DLFLVertexPtr vptr;
	// Viewport* viewp;

	switch ( mode ) {
	case EditVertex:
	{
		if (GLWidget::numSelectedLocators() > 0)
			{
				if (!is_editing) {
					// Without its locator the vertex stays where it is
					if ( !undoPush() ) { active->clearSelectedLocators(); redraw(); break; }
					is_editing = true;
				}
				vptr = active->getLocatorPtr()->getActiveVertex();

				active->getView(modelMatrix, projMatrix, viewport);

				obj_world[0] = vptr->getCoords()[0]; 
				obj_world[1] = vptr->getCoords()[1]; 
				obj_world[2] = vptr->getCoords()[2];

				// Project object coordinates to window coordinates (to get accurate window depth)
				gluProject(obj_world[0],obj_world[1],obj_world[2],
									 modelMatrix,projMatrix,viewport,
									 &obj_window[0],&obj_window[1],&obj_window[2]);

				// Set start and end window coordinates using depth coordinate found above
				ms_window[0] = drag_startx;  ms_window[1] = drag_starty;  ms_window[2] = obj_window[2];
				me_window[0] = drag_endx;    me_window[1] = drag_endy;    me_window[2] = obj_window[2];

				// Unproject start drag window coordinates to world coordinates
				gluUnProject(ms_window[0],ms_window[1],ms_window[2],
										 modelMatrix, projMatrix, viewport,
										 &ms_world[0],&ms_world[1],&ms_world[2]);

				// Unproject end drag window coordinates to world coordinates
				gluUnProject(me_window[0],me_window[1],me_window[2],
										 modelMatrix, projMatrix, viewport,
										 &me_world[0],&me_world[1],&me_world[2]);

				// Switch on locked axis and update object world position
				switch (active->getLocatorPtr()->getSelectedAxis())
					{
					case 0: // X-axis
						obj_world[0] = obj_world[0] + me_world[0] - ms_world[0];     
						break;

					case 1: // Y-axis
						obj_world[1] = obj_world[1] + me_world[1] - ms_world[1];                     
						break;

					case 2: // Z-axis
						obj_world[2] = obj_world[2] + me_world[2] - ms_world[2];                 
						break;

					case 3:  // User can drag freely along viewing place
					default: 
						obj_world[0] = obj_world[0] + me_world[0] - ms_world[0];             
						obj_world[1] = obj_world[1] + me_world[1] - ms_world[1];
						obj_world[2] = obj_world[2] + me_world[2] - ms_world[2];
						break;
					}

				vptr->setCoords(Vector3d(obj_world[0],obj_world[1],obj_world[2]));

				// Reset drag start points
				startDrag(drag_endx,drag_endy);

				redraw();
			}
		}
		break;
	case SelectionWindow:
	{
		// std::cout << "masking!\n";
	
		//draw the window with qPainter
		active->showSelectionWindow();
		active->setSelectionWindowStartX(drag_startx);// mapFromGlobal(QCursor::pos()).x());
		active->setSelectionWindowStartY(drag_starty);// mapFromGlobal(QCursor::pos()).y());
		//find center of rectangle
		// int w = abs(mapFromGlobal(QCursor::pos()).x()-drag_startx);
		// int h =	abs(mapFromGlobal(QCursor::pos()).y()-(active->height()-drag_starty));

		int w = max(1,abs(x-drag_startx));
		int h =	max(1,abs(y-drag_starty));

		// int cx = (w)/2+drag_startx;
		// //invert this???
		// int cy = (h)/2+(active->height()-drag_starty);

		int cx = (x+drag_startx)/2;
		int cy = (y+drag_starty)/2;
		
		// cout << "cx = " << cx << "\t\tcy = " << cy << "\t\tw = " << w << "\t\th = " << h << "\n"; 
		
		if(selectionmask == MainWindow::MaskVertices){
			svptrarr = active->selectVertices(cx,cy,w,h);
			for(vit = svptrarr.begin(); vit != svptrarr.end(); vit++){
				if ( !active->isSelected(*vit)){
					active->setSelectedVertex(*vit);
					num_sel_verts++;
				}
			}
			active->redraw();
			svptrarr.clear();
		}	else if ( selectionmask == MainWindow::MaskEdges){
					septrarr = active->selectEdges(cx,cy,w,h);
					for(eit = septrarr.begin(); eit != septrarr.end(); eit++){
						if ( !active->isSelected(*eit)){
							active->setSelectedEdge(*eit);
							num_sel_edges++;
						}
					}
					active->redraw();
					septrarr.clear();
		} else if (selectionmask == MainWindow::MaskFaces){
			// std::cout << "faces!\n";
			sfptrarr = active->selectFaces(cx,cy,w,h);
			for(fit = sfptrarr.begin(); fit != sfptrarr.end(); fit++){
				if ( !active->isSelected(*fit)){
					active->setSelectedFace(*fit);
					num_sel_faces++;
				}
			}
			active->redraw();
			sfptrarr.clear();	
		} else if (selectionmask == MainWindow::MaskCorners){
			
		}
	}
	break;
	default:
		doSelection(x,y);
		break;
	}
}// brianb

// Do selection of various entities depending on current mode
void MainWindow::doSelection(int x, int y) {
	DLFLVertexPtr svptr = NULL;
	DLFLEdgePtr septr = NULL;
	DLFLFacePtr sfptr = NULL;
	DLFLFaceVertexPtr sfvptr = NULL;
	DLFLLocatorPtr slptr = NULL; // brianb

	DLFLEdgePtrArray septrarr;
	DLFLEdgePtrArray svptrarr;
	DLFLFacePtrArray sfptrarr;

	switch ( mode ) {

	case EditVertex:     // brianb
		slptr = active->getLocatorPtr();
		svptr = active->getLocatorPtr()->getActiveVertex();
		if (svptr == NULL) {
			svptr = active->selectVertex(x,y);
			slptr->setActiveVertex(svptr);
		}
		// Test for locator selection
		if (slptr->getActiveVertex() != NULL)	{
			slptr = active->selectLocator(x,y);
			if (slptr != NULL) {
				active->setSelectedLocator(0,slptr);
				startDrag(x,y);
			}
			else {
				active->getLocatorPtr()->setActiveVertex(NULL);
				active->clearSelectedLocators();
			} 
		}
		break;
	case SelectVertex:
	case MarkVertex:
	case CutVertex://ozgur
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedVertices();
		}
		svptr = active->selectVertex(x,y);
		active->setSelectedVertex(svptr);
		break;
	case MultiSelectVertex :
		svptr = active->selectVertex(x,y);
		if ( QApplication::keyboardModifiers() == Qt::ControlModifier) {
			if ( active->isSelected(svptr)){
				active->clearSelectedVertex(svptr);
				num_sel_verts--;
			}
			active->redraw();
			svptrarr.clear();
		}
		else {
			svptr = active->selectVertex(x,y);
			if ( !active->isSelected(svptr)){
				active->setSelectedVertex(svptr);
				num_sel_verts++;
			}
			active->redraw();
			svptrarr.clear();
		}	
		// svptr = active->selectVertex(x,y);
		// if ( !active->isSelected(svptr) )
		// 	active->setSelectedVertex(num_sel_verts,svptr);
		break;
	case DeleteEdge :
	case SubdivideEdge :
	case CollapseEdge :
	case SelectEdge :
	case CutEdge :
	case TruncateEdge :
	case MarkEdge ://ozgur
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedEdges();
		}
		septr = active->selectEdge(x,y);
		active->setSelectedEdge(septr);
		// cout << "x = " << x << "\t\ty = " << y << "\n";
		break;
	case CutEdgeandVertex://ozgur
		septr = active->selectEdge(x,y);
		svptr = active->selectVertex(x,y);
		active->setSelectedEdge(septr);
		active->setSelectedVertex(svptr);
		break;
	case MultiSelectEdge :
		septr = active->selectEdge(x,y);
		if ( QApplication::keyboardModifiers() == Qt::ControlModifier) {
			if ( active->isSelected(septr)){
				active->clearSelectedEdge(septr);
				num_sel_edges--;
			}
			active->redraw();
			septrarr.clear();
		}
		else {
			septr = active->selectEdge(x,y);
			if ( !active->isSelected(septr)){
				active->setSelectedEdge(septr);
				num_sel_edges++;
			}
			active->redraw();
			septrarr.clear();
		}	
		// septr = active->selectEdge(x,y);
		// if ( !active->isSelected(septr) )
		// 	active->setSelectedEdge(num_sel_edges,septr);
		break;
	case SelectEdgeLoop:
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedEdges();
		}
		septr = active->selectEdge(x,y);
		if (septr && QApplication::keyboardModifiers() == Qt::ControlModifier && active->isSelected(septr)){
			deselect_edges = true;
			active->clearSelectedEdge(septr);
			num_sel_edges--;
			getEdgeLoopSelection(septr);
			deselect_edges = false;
		}
		else if ( septr && !active->isSelected(septr)){
			// active->setSelectedEdge(num_sel_edges,septr);
			active->setSelectedEdge(septr);
			num_sel_edges++;
			getEdgeLoopSelection(septr);
		}
		active->redraw();
		break;
	case SelectFace :
	case CrustModeling :
	case ConnectFaces :
	case CutFace://ozgur
	case PaintFace://dave
	case EyeDropper://dave
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedFaces();
		}	
		sfptr = active->selectFace(x,y);
		// active->setSelectedFace(num_sel_faces,sfptr);
		active->setSelectedFace(sfptr);
		break;
	// case SelectSimilarFaces :
	// 	//clear selection if shift isn't down
	// 	if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
	// 		active->clearSelectedFaces();
	// 	sfptr = active->selectFace(x,y);
	// 	if (sfptr){
	// 		if (!active->isSelected(sfptr)){
	// 			// active->setSelectedFace(num_sel_faces,sfptr);
	// 			active->setSelectedFace(sfptr);
	// 			num_sel_faces++;
	// 		}
	// 		DLFLFacePtrArray sfptrarray;
	// 		vector<DLFLFacePtr>::iterator it;
	// 		DLFL::selectMatchingFaces(&object, sfptr, sfptrarray);
	// 		for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
	// 			if (!active->isSelected(*it)){
	// 				active->setSelectedFace(*it);
	// 				num_sel_faces++;
	// 			}
	// 		}
	// 	}
	// 	active->redraw();
	// 	break;
		case SelectSimilar:
		// std::cout << active->getSelectionMaskString() << " = select similar\n";
		
			switch (selectionmask){
				case MaskFaces:
				// std::cout<< "Mask faces select sim\n";
				//clear selection if shift isn't down
				if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
					active->clearSelectedFaces();
				sfptr = active->selectFace(x,y);
				if (sfptr){
					if (!active->isSelected(sfptr)){
						// active->setSelectedFace(num_sel_faces,sfptr);
						active->setSelectedFace(sfptr);
						num_sel_faces++;
					}
					DLFLFacePtrArray sfptrarray;
					vector<DLFLFacePtr>::iterator it;
					DLFL::selectMatchingFaces(&object, sfptr, sfptrarray);
					for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
						if (!active->isSelected(*it)){
							active->setSelectedFace(*it);
							num_sel_faces++;
						}
					}
				}
				break;
				case MaskEdges:
			// } else if (selectionmask == MainWindow::MaskEdges){
				//clear selection if shift isn't down
				if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
					active->clearSelectedEdges();
				septr = active->selectEdge(x,y);
				if (septr){
					if (!active->isSelected(septr)){
						active->setSelectedEdge(septr);
						num_sel_edges++;
					}
					DLFLEdgePtrArray septrarray;
					vector<DLFLEdgePtr>::iterator eit;
					DLFL::selectMatchingEdges(&object, septr, septrarray);
					for (eit = septrarray.begin(); eit != septrarray.end(); eit++){
						if (!active->isSelected(*eit)){
							active->setSelectedEdge(*eit);
							num_sel_edges++;
						}
					}
				}
				break;
			// } else if (selectionmask == MainWindow::MaskVertices){
				case MaskVertices:
				//clear selection if shift isn't down
				if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
					active->clearSelectedVertices();
				svptr = active->selectVertex(x,y);
				if (svptr){
					if (!active->isSelected(svptr)){
						active->setSelectedVertex(svptr);
						num_sel_verts++;
					}
					DLFLVertexPtrArray svptrarray;
					vector<DLFLVertexPtr>::iterator vit;
					DLFL::selectMatchingVertices(&object, svptr, svptrarray);
					for (vit = svptrarray.begin(); vit != svptrarray.end(); vit++){
						if (!active->isSelected(*vit)){
							active->setSelectedVertex(*vit);
							num_sel_verts++;
						}
					}
				}
			// }
			active->redraw();
			break;
			default:
			break;
		};
			break;
		case SelectFacesByArea :
			//clear selection if shift isn't down
			if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
				active->clearSelectedFaces();
			sfptr = active->selectFace(x,y);
			if (sfptr){
				if (!active->isSelected(sfptr)){
					// active->setSelectedFace(num_sel_faces,sfptr);
					active->setSelectedFace(sfptr);
					num_sel_faces++;
				}
				DLFLFacePtrArray sfptrarray;
				vector<DLFLFacePtr>::iterator it;
				DLFL::selectFacesByArea(&object, sfptr, sfptrarray, MainWindow::face_area_tolerance);
				for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
					if (!active->isSelected(*it)){
						active->setSelectedFace(*it);
						num_sel_faces++;
					}
				}
			}
		active->redraw();
		break;
		case SelectFacesByColor :
			//clear selection if shift isn't down
			if (QApplication::keyboardModifiers() != Qt::ShiftModifier)
				active->clearSelectedFaces();
			sfptr = active->selectFace(x,y);
			if (sfptr){
				if (!active->isSelected(sfptr)){
					// active->setSelectedFace(num_sel_faces,sfptr);
					active->setSelectedFace(sfptr);
					num_sel_faces++;
				}
				DLFLFacePtrArray sfptrarray;
				vector<DLFLFacePtr>::iterator it;
				DLFL::selectFacesByColor(&object, sfptr, sfptrarray, MainWindow::face_color_tolerance);
				for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
					if (!active->isSelected(*it)){
						active->setSelectedFace(*it);
						num_sel_faces++;
					}
				}
			}
		active->redraw();
		break;
		case SelectFaceLoop:
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedFaces();
		}
		septr = active->selectEdge(x,y);
		active->setSelectedEdge(septr);
		if ( septr ){
			if (QApplication::keyboardModifiers() == Qt::ControlModifier){ // deselect
				face_loop_start_edge = septr;
				getFaceLoopSelection(septr, true, NULL, false);
			}
			else { //select
				face_loop_start_edge = septr;
				getFaceLoopSelection(septr, true, NULL, true);
			}
		}
		active->redraw();
		break;
	case SelectEdgeRing:
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedEdges();
		}
		septr = active->selectEdge(x,y);
		active->setSelectedEdge(septr);
		if ( septr ){
			if (QApplication::keyboardModifiers() == Qt::ControlModifier){ // deselect
				edge_ring_start_edge = septr;
				getEdgeRingSelection(septr, true, NULL, false);
			}
			else { //select
				edge_ring_start_edge = septr;
				getEdgeRingSelection(septr, true, NULL, true);
			}
		}
		active->redraw();
		break;
	case ExtrudeFace :
	case ExtrudeFaceDS :
	case ExtrudeDualFace :
	case ExtrudeFaceDodeca :
	case ExtrudeFaceIcosa :
	case StellateFace :
	case DoubleStellateFace :		
	case ExtrudeFaceDome :		
	case ExtrudeMultipleFaces :
	case MultiSelectFace :
	case SubdivideFace :
		sfptr = active->selectFace(x,y);
		if ( QApplication::keyboardModifiers() == Qt::ControlModifier) {
			if ( active->isSelected(sfptr)){
				active->clearSelectedFace(sfptr);
				num_sel_faces--;
			}
			active->redraw();
			sfptrarr.clear();
		}
		else {
			sfptr = active->selectFace(x,y);
			if ( !active->isSelected(sfptr)){
				active->setSelectedFace(num_sel_faces,sfptr);
				num_sel_faces++;
			}
			active->redraw();
			sfptrarr.clear();
		}
	break;
	case SelectCheckerboard :
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedFaces();
		}
		//get one selected face
		sfptr = active->selectFace(x,y);
		if (sfptr && active->isSelected(sfptr) && QApplication::keyboardModifiers() == Qt::ControlModifier){
			active->clearSelectedFace(sfptr);
			num_sel_faces--;
			getCheckerboardSelection(sfptr);
		}
		else if (sfptr && !active->isSelected(sfptr) ){
			active->setSelectedFace(sfptr);
			num_sel_faces++;
			getCheckerboardSelection(sfptr);
		}		
		active->redraw();
		sfptrarr.clear();
		break;
	case SelectCorner :
	case ReorderFace :
	case InsertEdge :
	case SpliceCorners :
	case ConnectFaceVertices :
	case BezierConnectFaces :
	case HermiteConnectFaces :
		sfptr = active->selectFace(x,y);
		active->setSelectedFace(num_sel_faces,sfptr);
		if ( sfptr )
			{
				sfvptr = active->selectFaceVertex(sfptr,x,y);
				active->setSelectedFaceVertex(num_sel_faceverts,sfvptr);
			}
		break;

	case MultiSelectCorner :
		sfptr = active->selectFace(x,y);
		active->setSelectedFace(sfptr);
		if ( sfptr )
			{
				sfvptr = active->selectFaceVertex(sfptr,x,y);
				if ( !active->isSelected(sfvptr) )
					active->setSelectedFaceVertex(sfvptr);
			}
		break;

	case ConnectEdges :
		sfptr = active->selectFace(x,y);
		active->setSelectedFace(num_sel_faces,sfptr);
		if ( sfptr )
			{
				septr = active->selectEdge(x,y);
				active->setSelectedEdge(num_sel_edges,septr);
			}
		break;
	case SelectionWindow:
		if (QApplication::keyboardModifiers() != Qt::ShiftModifier){
			active->clearSelectedEdges();
			active->clearSelectedVertices();
			active->clearSelectedFaces();
		}
		startDrag(x,y);
		
		
		break;	
	default: // no selection in the other modes
		break;
	};	
	redraw();
	// if ( svptr != NULL || septr != NULL || sfptr != NULL ) redraw();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
	// QMessageBox::about(this,tr("mimetype"),tr("%1").arg(event->mimeData()->formats().join(",")));
	// if (event->mimeData()->hasFormat("text/uri-list"))
	// 	event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event) {
	//textBrowser->setPlainText(event->mimeData()->text());
	//mimeTypeCombo->clear();
	//mimeTypeCombo->addItems(event->mimeData()->formats());
	// QMessageBox::about(this,tr("mimetype"),tr("%1").arg(event->mimeData()->data("text/uri-list").data));

	// event->acceptProposedAction();
}

// Handle keyboard and mouse events
void MainWindow::mousePressEvent(QMouseEvent *event) {

	//experimental for crossing window selection
	// if (event->buttons() == Qt::LeftButton && mode == SelectionWindow){
		
	// }
	if ( event->buttons() == Qt::LeftButton && mode != NormalMode ){
		// The position in the viewport, with y upwards from the bottom. Clicks on an
		// empty part of a toolbar end up here too.
		QPoint p = active->mapFrom(this, event->position().toPoint());
		if ( active->rect().contains(p) )
			doSelection(p.x(), active->height()-p.y());
	}
	// else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
	// 	// event->ignore();
	// 	if (!active->isBrushVisible()) active->showBrush();
	// 	mBrushStartX = event->x();
	// 	// mBrushStartY = event->y();
	// }
	else if (event->buttons() == Qt::RightButton){
		getRightClickMenu();
		mRightClickMenu->popup(mapToGlobal(event->pos()));
	}
	else event->ignore();
}

/**
* \brief load custom right click menu options based on the current mode of operation
* 
*/
void MainWindow::getRightClickMenu(){
	mRightClickMenu->clear();
	//add generic items for now to test it out
	
	switch (mode){
		case NormalMode:
		// mRightClickMenu->addAction(createWireframeAct);
		break;
		case SelectVertex:
		break;
		case SelectEdge:
		mRightClickMenu->addAction(mSubdivideSelectedEdgesAct);
		break;
		case SelectFace:
		mRightClickMenu->addAction(mSubdivideSelectedFacesAct);
		mRightClickMenu->addAction(mPaintSelectedFacesAct);
		break;
		case SelectCorner:
		break;
		case MultiSelectVertex:
		break;
		case MultiSelectEdge:
		mRightClickMenu->addAction(mSubdivideSelectedEdgesAct);
		break;
		case MultiSelectFace:
		mRightClickMenu->addAction(mSubdivideSelectedFacesAct);
		mRightClickMenu->addAction(mPaintSelectedFacesAct);
		break;
		case MultiSelectCorner:
		break;
		case InsertEdge:
		break;
		case DeleteEdge:
		break;
		case SubdivideEdge:
		break;
		case CollapseEdge:
		mRightClickMenu->addAction(mSubdivideSelectedEdgesAct);
		mRightClickMenu->addAction(mCollapseSelectedEdgesAct);
		break;
		case SpliceCorners:
		break;
		case ConnectEdges:
		mRightClickMenu->addAction(mSubdivideSelectedEdgesAct);
		mRightClickMenu->addAction(mCollapseSelectedEdgesAct);
		break;
		case ExtrudeFace:
		case ExtrudeFaceDS:
		case ExtrudeDualFace:
		case ExtrudeFaceDodeca:
		case ExtrudeFaceIcosa:
		case ExtrudeMultipleFaces:
		case StellateFace:
		case DoubleStellateFace:
		case ExtrudeFaceDome:
		mRightClickMenu->addAction(mPerformExtrusionAct);
		mRightClickMenu->addAction(mSubdivideSelectedFacesAct);
		mRightClickMenu->addAction(mPaintSelectedFacesAct);
		break;
		case ConnectFaceVertices:
		case ConnectFaces:
		case BezierConnectFaces:
		case HermiteConnectFaces:
		mRightClickMenu->addMenu(mHighgenusMode->getMenu());
		break;
		case ReorderFace:
		break;
		case SubdivideFace:
		mRightClickMenu->addAction(mSubdivideSelectedFacesAct);
		break;
		case CrustModeling:
		mRightClickMenu->addAction(createCrustThicknessAct);
		mRightClickMenu->addAction(createCrustScalingAct);
		mRightClickMenu->addSeparator();
		break;
		case CutEdge:
		case CutVertex:
		case CutFace:
		mRightClickMenu->addAction(mPerformCuttingAct);
		mRightClickMenu->addSeparator();
		break;
		case TruncateEdge:
		break;
		case MarkEdge:
		break;
		case MarkVertex:
		break;
		case ConvexHullMode:
		break;
		case EditVertex:
		break;
		case SelectEdgeLoop:
		case SelectEdgeRing:
		mRightClickMenu->addAction(mSubdivideSelectedEdgesAct);
		mRightClickMenu->addAction(mCollapseSelectedEdgesAct);
		// mRightClickMenu->addAction(mDeleteSelectedAct);
		break;
		case SelectFaceLoop:
		// SelectSimilarFaces :
		case SelectFacesByArea:
		case SelectFacesByColor:
		case SelectCheckerboard:
		mRightClickMenu->addAction(mSubdivideSelectedFacesAct);
		mRightClickMenu->addAction(mPaintSelectedFacesAct);
		break;
		
		default:
		break;
	};
	
	mRightClickMenu->addSeparator();
	mRightClickMenu->addAction(selectAllAct);
	mRightClickMenu->addAction(selectInverseAct);
	mRightClickMenu->addAction(mSelectMultipleAct);
	mRightClickMenu->addAction(mSelectSimilarAct);
	mRightClickMenu->addAction(mSelectionWindowAct);	
	mRightClickMenu->addAction(mGrowSelectionAct);
	mRightClickMenu->addAction(mShrinkSelectionAct);
	mRightClickMenu->addAction(clearSelectedModeAct);		
	mRightClickMenu->addSeparator();
	
	switch (selectionmask){
		case MaskVertices:
			mRightClickMenu->addAction(mDeleteSelectedAct);
			// mRightClickMenu->addAction(selectVertexAct);
			// mRightClickMenu->addAction(selectMultipleVerticesAct);
			mRightClickMenu->addAction(mEditVertexAct);
			// mRightClickMenu->addAction(mEditVertexAct);
			mRightClickMenu->addAction(selectEdgesFromVerticesAct);			
			mRightClickMenu->addAction(selectFacesFromVerticesAct);			
		break;
		case MaskEdges: 
			mRightClickMenu->addAction(mDeleteSelectedAct);
			mRightClickMenu->addAction(mCollapseSelectedEdgesAct);
			mRightClickMenu->addSeparator();
			// mRightClickMenu->addAction(selectEdgeAct);
			// mRightClickMenu->addAction(selectMultipleEdgesAct);
			mRightClickMenu->addAction(selectEdgeLoopAct);
			mRightClickMenu->addAction(selectEdgeRingAct);
			mRightClickMenu->addAction(selectVerticesFromEdgesAct);			
			mRightClickMenu->addAction(selectFacesFromEdgesAct);			
		break;
		case MaskFaces://face stuff
			// mRightClickMenu->addAction(mDeleteSelectedAct);
			// mRightClickMenu->addAction(selectFaceAct);
			mRightClickMenu->addAction(selectFaceLoopAct);
			// mRightClickMenu->addAction(selectMultipleFacesAct);
			// mRightClickMenu->addAction(selectSimilarFacesAct);
			mRightClickMenu->addAction(selectFacesByAreaAct);
			mRightClickMenu->addAction(selectFacesByColorAct);
			mRightClickMenu->addAction(selectCheckerboardFacesAct);
			mRightClickMenu->addAction(selectEdgesFromFacesAct);			
			mRightClickMenu->addAction(selectVerticesFromFacesAct);						
		break;
		case MaskCorners:
			// mRightClickMenu->addAction(mDeleteSelectedAct);
			// mRightClickMenu->addAction(// selectCornerAct);
		break;
		default:
		break;
	};
	
	// mRightClickMenu->addSeparator();
	// mRightClickMenu->addAction(mEditVertexAct);
	mRightClickMenu->addSeparator();
	mRightClickMenu->addMenu(mToolsMenu);
	mRightClickMenu->addMenu(mRemeshingMenu);
	mRightClickMenu->addMenu(mSelectionMaskMenu);
}


void MainWindow::mouseMoveEvent(QMouseEvent *event) {
	// if (active->isBrushVisible()) active->redraw();
	if ( mode != NormalMode && event->buttons() == Qt::LeftButton) {
		// doSelection(event->x(),this->size().height()-event->y() );
		QPoint p = active->mapFrom(this, event->position().toPoint());
		doDrag(p.x(), active->height()-p.y());
	}
	// else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
	// 	// event->ignore();
	// 	setBrushSize(mBrushSize+event->x()-mBrushStartX);
	// }
	else if (mSpinBoxMode != None){
		double d = (event->position().x()-mStartDragX)/20;
		switch(mSpinBoxMode){
		case One: if (mSpinBoxOne!=0) mSpinBoxOne->setValue(mSpinBoxOne->value()+d);
			break;
		case Two: if (mSpinBoxTwo!=0) mSpinBoxTwo->setValue(mSpinBoxTwo->value()+d);
			break;
		case Three: if (mSpinBoxThree!=0) mSpinBoxThree->setValue(mSpinBoxThree->value()+d);
			break;
		case Four: if (mSpinBoxFour!=0) mSpinBoxFour->setValue(mSpinBoxFour->value()+d);
			break;
		case Five: if (mSpinBoxFive!=0) mSpinBoxFive->setValue(mSpinBoxFive->value()+d);
			break;
		case Six: if (mSpinBoxSix!=0) mSpinBoxSix->setValue(mSpinBoxSix->value()+d);
			break;
		default:
			break;
		};
	}
	
	else event->ignore();
}

//if the user holds down certain keys, allow them to
//change various properties in the scene
void MainWindow::keyPressEvent(QKeyEvent *event){
		
	mStartDragX = mapFromGlobal(QCursor::pos()).x();
	mStartDragY = mapFromGlobal(QCursor::pos()).y();
	
	switch (event->key()){
	case Qt::Key_Y : mSpinBoxMode = One;
		break;
	case Qt::Key_U : mSpinBoxMode = Two;
		break;
	case Qt::Key_I : mSpinBoxMode = Three;
		break;
	case Qt::Key_O : mSpinBoxMode = Four;
		break;
	case Qt::Key_P : mSpinBoxMode = Five;
		break;
	default : mSpinBoxMode = None;
		break;
	};
}

void MainWindow::keyReleaseEvent(QKeyEvent *event){
	mSpinBoxMode = None;
}

void MainWindow::setSpinBoxes(QDoubleSpinBox *one,QDoubleSpinBox *two,QDoubleSpinBox *three,QDoubleSpinBox *four,QDoubleSpinBox *five,QDoubleSpinBox *six ){
	mSpinBoxOne = one;
	mSpinBoxTwo = two;
	mSpinBoxThree = three;
	mSpinBoxFour = four;
	mSpinBoxFive = five;
	mSpinBoxSix = six;
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)  {
	QString cmd;
	// The mouse was dragged or released
	// Send this event to the subroutine handling the current event, if any
	// If we are not currently doing anything, nothing will happen
	// If ALT key is pressed we are mainpulating the view which is handled by the viewport
	if ( mode != NormalMode )
		{
			switch ( mode )
				{
				case EditVertex :       // brianb
					is_editing = false;
					showModelSize(); // if a vertex was moved
					if ( active->numSelectedVertices() >= 1 )	{
						// active->clearSelectedVertices();
						// num_sel_verts = 0;
						redraw();
					}
					break;
				case SelectVertex :
					
					if ( active->numSelectedVertices() >= 1 )
						{
							// DLFLVertexPtr vp = active->getSelectedVertex(0);
							// vp->print();
							// active->clearSelectedVertices();
							// num_sel_verts = 0;
							// redraw();
						}
					break;
				case SelectEdge :
				case CutEdge:
					// if ( active->numSelectedEdges() >= 1 ) {
						// DLFLEdgePtr septr = active->getSelectedEdge(0);
						// if (septr) {
							//septr->print();
							//num_sel_edges = 0;
						// }
						// active->clearSelectedEdges();
						// redraw();
					// }
					break;
				case SelectEdgeLoop:
					if ( active->numSelectedEdges() >= 1 ){
						DLFLEdgePtr septr = active->getSelectedEdge(0);
						if (septr)
							getEdgeLoopSelection(septr);
					}
					// active->clearSelectedEdges();
					active->redraw();			
					break;
				case SelectEdgeRing:
					if ( active->numSelectedEdges() >= 1 ){
						DLFLEdgePtr septr = active->getSelectedEdge(0);
						if (septr){
							if (QApplication::keyboardModifiers() == Qt::ControlModifier){ // deselect
								edge_ring_start_edge = septr;
								getEdgeRingSelection(septr, true, NULL, false);
							}
							else { //select
								edge_ring_start_edge = septr;
								getEdgeRingSelection(septr, true, NULL, true);
							}
						}
					}
					active->redraw();
					break;
				case SelectFaceLoop:
					if ( active->numSelectedEdges() >= 1 ){
						DLFLEdgePtr septr = active->getSelectedEdge(0);
						if (septr){
							if (QApplication::keyboardModifiers() == Qt::ControlModifier){ // deselect
								face_loop_start_edge = septr;
								getFaceLoopSelection(septr, true, NULL, false);
							}
							else { //select
								face_loop_start_edge = septr;
								getFaceLoopSelection(septr, true, NULL, true);
							}
						}
					}
					active->clearSelectedEdges();
					active->redraw();
					break;
				case SelectFace :
					// if ( active->numSelectedFaces() >= 1 )
					// 	{
					// 		DLFLFacePtr fp = active->getSelectedFace(0);
					// 		// fp->print();
					// 		// active->clearSelectedFaces();
					// 		// num_sel_faces = 0;
					// 		redraw();
					// 	}
					break;
					case PaintFace:
					if ( active->numSelectedFaces() >= 1 ) {
						DLFLFacePtr fp = active->getSelectedFace(0);
						if ( !undoPush() ) { clearSelected(); redraw(); break; }
						// first search for the material in the existing list
						// DLFLMaterialPtr m = object.findMaterial(RGBColor(paint_bucket_color.redF(),paint_bucket_color.greenF(),paint_bucket_color.blueF() ));
						fp->setMaterial(object.addMaterial(RGBColor(paint_bucket_color.redF(),paint_bucket_color.greenF(),paint_bucket_color.blueF())) );
						// if ( m ){
						// 	
						// }
						// else {
						// 	
						// }
						active->clearSelectedFaces();
						redraw();
					}
					break;
					case EyeDropper:
					if ( active->numSelectedFaces() >= 1 ) {
						DLFLFacePtr fp = active->getSelectedFace(0);
						//grab the color from the face... set it in the interface
						setPaintBucketColor(QColor(fp->material()->color.r,fp->material()->color.g,fp->material()->color.b));
						//set the color over in the experimental mode interface thing...
						mExperimentalMode->setPaintBucketColor(QColor(fp->material()->color.r,fp->material()->color.g,fp->material()->color.b));
						active->clearSelectedFaces();
						redraw();
					}
					break;
					case SelectSimilar :
						if (selectionmask == MainWindow::MaskFaces){
							// cout << "select similar faces mouse release\n";
							if ( active->numSelectedFaces() >= 1 ){
								DLFLFacePtr sfptr = active->getSelectedFace(0);			
								if (sfptr){
									DLFLFacePtrArray sfptrarray;
									vector<DLFLFacePtr>::iterator it;
									DLFL::selectMatchingFaces(&object, sfptr, sfptrarray);
									for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
										if (!active->isSelected(*it)){
											active->setSelectedFace(*it);
											num_sel_faces++;
										}
									}
								}
							}
						} else if (selectionmask == MainWindow::MaskEdges){
							if ( active->numSelectedEdges() >= 1 ){
								DLFLEdgePtr septr = active->getSelectedEdge(0);
								if (septr){
									DLFLEdgePtrArray septrarray;
									vector<DLFLEdgePtr>::iterator eit;
									DLFL::selectMatchingEdges(&object, septr, septrarray);
									for (eit = septrarray.begin(); eit != septrarray.end(); eit++){
										if (!active->isSelected(*eit)){
											active->setSelectedEdge(*eit);
											num_sel_edges++;
										}
									}
								}
							}
						} else if (selectionmask == MainWindow::MaskVertices){
							if ( active->numSelectedVertices() >= 1 ){
								DLFLVertexPtr svptr = active->getSelectedVertex(0);
								if (svptr){
									if (!active->isSelected(svptr)){
										active->setSelectedVertex(svptr);
										num_sel_verts++;
									}
									DLFLVertexPtrArray svptrarray;
									vector<DLFLVertexPtr>::iterator vit;
									DLFL::selectMatchingVertices(&object, svptr, svptrarray);
									for (vit = svptrarray.begin(); vit != svptrarray.end(); vit++){
										if (!active->isSelected(*vit)){
											active->setSelectedVertex(*vit);
											num_sel_verts++;
										}
									}
								}
							}
						}
						redraw();
						break;
						case SelectFacesByArea :
							if ( active->numSelectedFaces() >= 1 ){
								DLFLFacePtr sfptr = active->getSelectedFace(0);			
								if (sfptr){
									DLFLFacePtrArray sfptrarray;
									vector<DLFLFacePtr>::iterator it;
									DLFL::selectFacesByArea(&object, sfptr, sfptrarray, MainWindow::face_area_tolerance);
									for (it = sfptrarray.begin(); it != sfptrarray.end(); it++){
										if (!active->isSelected(*it)){
											active->setSelectedFace(*it);
											num_sel_faces++;
										}
									}
									redraw();
								}
							}
							break;
				case SelectCorner :
					if ( active->numSelectedCorners() >= 1 )
						{
							active->clearSelectedCorners();
							active->clearSelectedFaces();
							num_sel_faceverts = 0; // num_sel_faces = 0;
							redraw();
						}
					break;
				case InsertEdge :
				// std::cout << "/ners = "<<active->numSelectedCorners() << "\n";
					if ( active->numSelectedCorners() >= 2 )
						{
							DLFLFaceVertexPtr sfvptr1, sfvptr2;
							sfvptr1 = active->getSelectedFaceVertex(0);
							sfvptr2 = active->getSelectedFaceVertex(1);
							if ( sfvptr1 && sfvptr2 )
								{
									DLFLMaterialPtr mptr = sfvptr1->getFacePtr()->material();
									if ( !startOperation(DLFL::Operation::InsertEdge) ) { clearSelected(); redraw(); break; }
									setModified(true);
#if WITH_PYTHON
									cmd = QString( "insertEdge((" );
									cmd += QString().setNum(sfvptr1->getFaceID()) + QString(",");
									cmd += QString().setNum(sfvptr1->getVertexID()) + QString("),(");
									cmd += QString().setNum(sfvptr2->getFaceID()) + QString(",");
									cmd += QString().setNum(sfvptr2->getVertexID()) + QString("))");
									emit echoCommand(cmd);
#endif
									DLFL::insertEdge(&object,sfvptr1,sfvptr2,false,mptr);
									active->clearSelectedFaces();
									active->clearSelectedCorners();
									num_sel_faceverts = 0; // num_sel_faces = 0;
									active->recomputePatches();
									active->recomputeNormals();
									redraw();   
								}
						}
					else if ( active->numSelectedCorners() == 1 )
						{
							num_sel_faceverts=1; num_sel_faces=1;
						}
					break;
				case DeleteEdge :
					if ( active->numSelectedEdges() >= 1 )
						{
							DLFLEdgePtr septr = active->getSelectedEdge(0);
							if ( septr )
								{
									if ( !startOperation(DLFL::Operation::DeleteEdge) ) { clearSelected(); redraw(); break; }
									setModified(true);
#if WITH_PYTHON
									cmd = QString( "deleteEdge(" );
									cmd += QString().setNum(septr->getID());
									cmd += MainWindow::delete_edge_cleanup ? QString(", True)") : QString(", False)");
									emit echoCommand(cmd);
#endif
									DLFL::deleteEdge( &object, septr, MainWindow::delete_edge_cleanup);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedEdges();
							redraw();
						}
					break;
				case SubdivideEdge :
					if ( active->numSelectedEdges() >= 1 )
						{
							DLFLEdgePtr septr = active->getSelectedEdge(0);
							if ( septr )
								{
									if ( !startOperation(DLFL::Operation::SubdivideEdge) ) { clearSelected(); redraw(); break; }
									setModified(true);
#if WITH_PYTHON
									cmd = QString( "subdivideEdge(" );
									cmd += QString().setNum(num_e_subdivs) + QString(",");
									cmd += QString().setNum(septr->getID()) + QString(")");
									emit echoCommand(cmd);
#endif
									DLFL::subdivideEdge(&object, num_e_subdivs,septr);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedEdges();
							redraw();
						}
					break;
				case CollapseEdge :
					if ( active->numSelectedEdges() >= 1 )
						{
							DLFLEdgePtr septr = active->getSelectedEdge(0);
							if ( septr )
								{
									if ( !startOperation(DLFL::Operation::CollapseEdge) ) { clearSelected(); redraw(); break; }
									setModified(true);
#if WITH_PYTHON
									cmd = QString( "collapseEdge(" );
									cmd += QString().setNum(septr->getID()) + QString(")");
									emit echoCommand(cmd);
#endif
									DLFL::collapseEdge(&object,septr);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedEdges();
							redraw();
						}
					break;
				case SpliceCorners :
					if ( active->numSelectedCorners() >= 2 )
						{
							DLFLFaceVertexPtr sfvptr1, sfvptr2;
							sfvptr1 = active->getSelectedFaceVertex(0);
							sfvptr2 = active->getSelectedFaceVertex(1);
							if ( sfvptr1 && sfvptr2 )
								{
									if ( !startOperation(DLFL::Operation::SpliceCorners) ) { clearSelected(); redraw(); break; }
									setModified(true);
									//object.spliceCorners(sfvptr1,sfvptr2);
									DLFL::spliceCorners(&object,sfvptr1,sfvptr2);
									active->clearSelectedFaces();
									active->clearSelectedCorners();
									num_sel_faceverts = 0; num_sel_faces = 0;
									active->recomputePatches();
									active->recomputeNormals();
									redraw();   
								}
						}
					else if ( active->numSelectedCorners() == 1 )
						{
							num_sel_faceverts=1; num_sel_faces=1;
						}
					break;
				case ConnectFaces :
					if ( active->numSelectedFaces() >= 2 )
						{
							DLFLFacePtr sfptr1, sfptr2;
							sfptr1 = active->getSelectedFace(0);
							sfptr2 = active->getSelectedFace(1);
							if ( sfptr1 && sfptr2 )
								{
									if ( !startOperation(DLFL::Operation::ConnectFaces) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::connectFaces(&object,sfptr1,sfptr2,num_segments);
									active->recomputePatches();
									active->recomputeNormals();
									active->clearSelectedFaces();
									redraw();   
								}
						}
					else if ( active->numSelectedFaces() == 1 )
						{
							num_sel_faces = 1;
							statusBar()->showMessage(shiftHint(mode));
						}
					break;
				case ConnectFaceVertices :
					if ( active->numSelectedCorners() >= 2 )
						{
							DLFLFaceVertexPtr sfvptr1, sfvptr2;
							sfvptr1 = active->getSelectedFaceVertex(0);
							sfvptr2 = active->getSelectedFaceVertex(1);
							if ( sfvptr1 && sfvptr2 )
								{
									if ( !startOperation(DLFL::Operation::ConnectCorners) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::connectFaces(&object,sfvptr1,sfvptr2,num_segments, max_segments);
									active->clearSelectedFaces();
									active->clearSelectedCorners();
									num_sel_faceverts = 0; num_sel_faces = 0;
									active->recomputePatches();
									active->recomputeNormals();
									redraw();   
								}
						}
					else if ( active->numSelectedCorners() == 1 )
						{
							num_sel_faceverts = 1; num_sel_faces = 1;
						}
					break;
				case ConnectEdges :
					if ( active->numSelectedEdges() >= 2 )
						{
							DLFLEdgePtr septr1, septr2;
							DLFLFacePtr sfptr1, sfptr2;
							septr1 = active->getSelectedEdge(0);
							septr2 = active->getSelectedEdge(1);
							sfptr1 = active->getSelectedFace(0);
							sfptr2 = active->getSelectedFace(1);
							if ( septr1 && septr2 )
								{
									if ( !startOperation(DLFL::Operation::ConnectEdges) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::connectEdges(&object,septr1,sfptr1,septr2,sfptr2);
									active->recomputePatches();
									active->clearSelectedEdges();
									active->clearSelectedFaces();
									num_sel_edges = 0; num_sel_faces = 0;
									redraw();   
								}
						}
					else if ( active->numSelectedEdges() == 1 )
						{
							num_sel_edges = 1; num_sel_faces = 1;
						}
					break;
				case ExtrudeFace :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::ExtrudeCubical) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::extrudeFace(&object,sfptr,extrude_dist,num_extrusions,extrude_rot,extrude_scale);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case ExtrudeMultipleFaces :
					// if (!mExtrudeMultipleAct->isChecked()){
					// 	if ( active->numSelectedFaces() >= 1 )
					// 		{
					// 			DLFLFacePtrArray sfptrarr = active->getSelectedFaces();
					// 			if ( sfptrarr[0] )
					// 				{
					// 					undoPush();
					// 					setModified(true);
					// 					vector<DLFLFacePtr>::iterator it;
					// 					for(it = sfptrarr.begin(); it != sfptrarr.end(); it++) {
					// 						DLFL::extrudeFace(&object,*it,extrude_dist,num_extrusions,extrude_rot,extrude_scale);
					// 					}
					// 					active->recomputePatches();
					// 					active->recomputeNormals();						
					// 				}
					// 			active->clearSelectedFaces();
					// 			redraw();
					// 		}
					// 	}
					break;
				case ExtrudeFaceDS :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::ExtrudeDooSabin) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::extrudeFaceDS(&object,sfptr,extrude_dist,num_extrusions, ds_ex_twist,extrude_scale);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case ExtrudeDualFace :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::ExtrudeOcta) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::extrudeDualFace(&object,sfptr,extrude_dist,num_extrusions, extrude_rot,extrude_scale, dual_mesh_edges_check);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case ExtrudeFaceDodeca :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::ExtrudeDodeca) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::extrudeFaceDodeca(&object,sfptr,extrude_angle,num_extrusions, extrude_length1,extrude_length2,extrude_length3, hexagonalize_dodeca_extrude);							
									// DLFL::extrudeFaceDodeca(&object,sfptr,extrude_dist,num_extrusions, ds_ex_twist,extrude_scale, hexagonalize_dodeca_extrude);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case ExtrudeFaceIcosa :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::ExtrudeIcosa) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::extrudeFaceIcosa(&object, sfptr, extrude_angle_icosa, num_extrusions, extrude_length1_icosa,extrude_length2_icosa,extrude_length3_icosa);
									// DLFL::extrudeFaceIcosa(&object,sfptr,extrude_dist,num_extrusions, ds_ex_twist,extrude_scale);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case StellateFace :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::StellateFace) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::stellateFace(&object,sfptr,extrude_dist);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
				case DoubleStellateFace :
				if (mSingleClickExtrude){
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									if ( !startOperation(DLFL::Operation::DoubleStellateFace) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::doubleStellateFace(&object,sfptr,extrude_dist);
									active->recomputePatches();
									active->recomputeNormals();
								}
							active->clearSelectedFaces();
							redraw();
						}
					}
					break;
					case ExtrudeFaceDome :
					if (mSingleClickExtrude){
						if ( active->numSelectedFaces() >= 1 )
							{
								DLFLFacePtr sfptr = active->getSelectedFace(0);
								if ( sfptr )
									{
										if ( !startOperation(DLFL::Operation::ExtrudeDome) ) { clearSelected(); redraw(); break; }
										setModified(true);
										DLFL::extrudeFaceDome(&object,sfptr,extrude_dist,extrude_rot,extrude_scale);
										active->recomputePatches();
										active->recomputeNormals();
									}
								active->clearSelectedFaces();
								redraw();
							}
						}
						break;
				case CrustModeling :
					if ( active->numSelectedFaces() >= 1 )
						{
							DLFLFacePtr sfptr = active->getSelectedFace(0);
							if ( sfptr )
								{
									// After an undo the faces have new ids, so more holes
									// can only be punched into a crust made again
									if ( !startOperation(DLFL::Operation::PunchHole) ) { clearSelected(); redraw(); break; }
									setModified(true);
									if ( QApplication::keyboardModifiers() == Qt::ShiftModifier )
										{
											DLFL::tagMatchingFaces(&object,sfptr);
											DLFL::punchHoles(&object);
											active->recomputePatches();
											active->recomputeNormals();
										}
									else
										{
											DLFL::cmMakeHole(&object,sfptr,crust_cleanup);
											// The patches point into the faces that went
											active->recomputePatches();
											active->recomputeNormals();
										}
								}
							active->clearSelectedFaces();
							redraw();
						}
					break;
				case BezierConnectFaces :
					if ( active->numSelectedCorners() >= 2 )
						{
							DLFLFaceVertexPtr sfvptr1, sfvptr2;
							sfvptr1 = active->getSelectedFaceVertex(0);
							sfvptr2 = active->getSelectedFaceVertex(1);
							if ( sfvptr1 && sfvptr2 )
								{
									if ( !startOperation(DLFL::Operation::BezierConnect) ) { clearSelected(); redraw(); break; }
									setModified(true);
									DLFL::bezierConnectFaces(&object,sfvptr1,sfvptr2,
																					 num_segments,nwt1,nwt2);
									active->clearSelectedFaces();
									active->clearSelectedCorners();
									num_sel_faceverts = 0; num_sel_faces = 0;
									active->recomputePatches();
									active->recomputeNormals();
									redraw();   
								}
						}
					else if ( active->numSelectedCorners() == 1 )
						{
							num_sel_faceverts = 1; num_sel_faces = 1;
						}
					break;
				case HermiteConnectFaces :
					if ( active->numSelectedCorners() >= 2 )
						{
							DLFLFaceVertexPtr sfvptr1, sfvptr2;
							sfvptr1 = active->getSelectedFaceVertex(0);
							sfvptr2 = active->getSelectedFaceVertex(1);
							if ( sfvptr1 && sfvptr2 )
								{
									if ( !startOperation(DLFL::Operation::HermiteConnect) ) { clearSelected(); redraw(); break; }
									setModified(true);
									if ( symmetric_weights )
										DLFL::hermiteConnectFaces(&object,sfvptr1,sfvptr2,
																							num_segments,nwt1,nwt1,
																							max_segments,num_extra_twists);
									else
										DLFL::hermiteConnectFaces(&object,sfvptr1,sfvptr2,
																							num_segments,nwt1,nwt2,
																							max_segments,num_extra_twists);
									active->clearSelectedFaces();
									active->clearSelectedCorners();
									num_sel_faceverts = 0; num_sel_faces = 0;
									active->recomputePatches();
									active->recomputeNormals();
									redraw();
								}
						}
					else if ( active->numSelectedCorners() == 1 )
						{
							num_sel_faceverts = 1; num_sel_faces = 1;
						}
					break;
				case ReorderFace :
					if ( active->numSelectedCorners() >= 1 )
						{
							DLFLFaceVertexPtr sfvptr = active->getSelectedFaceVertex(0);
							if ( sfvptr ) sfvptr->getFacePtr()->reorder(sfvptr);
							redraw();
						}
					break;
				case SubdivideFace :
				case MultiSelectFace :
					// num_sel_faces++;
					break;
				case MultiSelectEdge :
					break;
				case MultiSelectVertex :
					break;
				case MultiSelectCorner :
					break;
					//from ozgur
				// case CutEdge :
					// if ( active->numSelectedEdges() >= 1 )
					// 	{
					// 		DLFLEdgePtr septr = active->getSelectedEdge(0);
					// 		if ( septr )
					// 			{
					// 				undoPush();
					// 				septr->ismarked = 1- septr->ismarked;
					// 				// DLFL::cutEdge( &object, septr, peelDistance_factor,pnormalBendS_factor,pnormalBendT_factor, peel_all_edges);
					// 			}
					// 		active->clearSelectedEdges();
					// 		redraw();
					// 	}
					// break;
				case TruncateEdge :
					if ( active->numSelectedEdges() >= 1 )
						{
							DLFLEdgePtr septr = active->getSelectedEdge(0);
							if ( septr )
								{
									if ( !undoPush() ) { clearSelected(); redraw(); break; }
									septr->ismarked = 1- septr->ismarked;
									// DLFL::cutEdge( &object, septr, peelDistance_factor,pnormalBendS_factor,pnormalBendT_factor, peel_all_edges);
								}
							active->clearSelectedEdges();
							redraw();
						}
					break;
				case CutVertex :
					if ( active->numSelectedVertices() >= 1 )
						{
							DLFLVertexPtr svptr = active->getSelectedVertex(0);
							if ( svptr )
								{
									if ( !undoPush() ) { clearSelected(); redraw(); break; }
									svptr->ismarked = 1 - svptr->ismarked;
								}
							// active->clearSelectedVertices();
							redraw();
						}
					break;

				case CutEdgeandVertex :
					if ( active->numSelectedEdges() >= 1 )
						{	
							if ( active->numSelectedEdges() >= 1 ) {
								DLFLVertexPtr svptr = active->getSelectedVertex(0);
								DLFLEdgePtr septr = active->getSelectedEdge(0);
								if ( septr ) {
									if (svptr) {
										if ( !undoPush() ) { clearSelected(); redraw(); break; }
										septr->ismarked = 1- septr->ismarked;
										// DLFL::cutEdge( &object, septr, peelDistance_factor,pnormalBendS_factor,pnormalBendT_factor, peel_all_edges);
									}
								}
								active->clearSelectedEdges();
								active->clearSelectedVertices();
								redraw();
							}
						}
					break;
				case MarkEdge:
					if ( active->numSelectedEdges() >= 1 )
						{
							DLFLEdgePtr septr = active->getSelectedEdge(0);
							if ( septr )
								{
									if ( !undoPush() ) { clearSelected(); redraw(); break; }
									septr->ismarked = 1- septr->ismarked;
								}
							active->clearSelectedEdges();
							redraw();
						}
					break;

				case MarkVertex :
					if ( active->numSelectedVertices() >= 1 )
						{
							DLFLVertexPtr svptr = active->getSelectedVertex(0);
							if ( svptr )
								{
									if ( !undoPush() ) { clearSelected(); redraw(); break; }
									svptr->ismarked = 1 - svptr->ismarked;
								}
							active->clearSelectedVertices();
							redraw();
						}
					break;

				case CutFace :
					// if ( active->numSelectedFaces() >= 1 )
					// 	{
					// 		DLFLFacePtr sfptr = active->getSelectedFace(0);
					// 		if ( sfptr )
					// 			{
					// 				undoPush();
					// 				sfptr->ismarked = 1 - sfptr->ismarked;
					// 			}
					// 		active->clearSelectedFaces();
					// 		redraw();
					// 	}
					break;
					case SelectionWindow:
						active->hideSelectionWindow();
					
					break;
					default: // nothing to finish in the other modes
					break;
				}//end switch (mode)

		}//end if (mode != NormalMode)
	// else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
	// 	// event->ignore();
	// 	mBrushStartX = 0;
	// 	// mBrushStartY = 0;
	// }
	else event->ignore();
}//end function mousereleaseevent


void MainWindow::testConvexHull(void) {
	// For testing convex hull subroutine
	// Vector3dArray vertices;
	// vertices.resize(8);
	// vertices[0].set(0,0,0);
	// vertices[1].set(0,10,0);
	// vertices[2].set(10,10,0);
	// vertices[3].set(10,0,0);
	// vertices[4].set(0,0,10);
	// vertices[5].set(0,10,10);
	// vertices[6].set(10,10,10);
	// vertices[7].set(10,0,10);
	// DLFLConvexHull convexhull;
	// convexhull.createHull(vertices);
	// 
	// ofstream file;
	// file.open("convexhull.dlfl");
	// convexhull.writeDLFL(file);
	// file.close();
}

// Every tool that changes the shape of the model starts here, before anything
// else happens: from a menu, a toolbar, an option window, a shortcut, the
// command line or with the mouse. False if the model has open edges that the
// tool can't work with, or if there isn't enough memory for the undo step. The
// scripts do the same in changing() of DLFLModule.cc.
bool MainWindow::startOperation(DLFL::Operation operation) {
	return closedEnough(operation) && undoPush();
}

bool MainWindow::closedEnough(DLFL::Operation operation) {
	if ( const size_t open = DLFL::openEdgesInTheWay(object, operation) ) {
		QMessageBox::warning(this, tr("TopMod27"), tr(DLFL::needsClosedModelText).arg(open));
		return false;
	}
	return true;
}

void MainWindow::tryOperation(DLFL::Operation operation, const std::function<bool(const DLFL::BeforeChange&)>& tool, const char *text) {
	if ( !closedEnough(operation) ) return;
	bool changed = false;
	if ( !tool([&]() { return changed = undoPush(); }) )
		QMessageBox::warning(this, tr("TopMod27"), tr(text));
	if ( !changed ) return;
	active->recomputePatches();
	active->recomputeNormals();
	clearSelected();
	redraw();
}

static DLFL::Operation extrusionOperation(MainWindow::ExtrusionMode mode) {
	switch ( mode ) {
	case MainWindow::DooSabinExtrude: return DLFL::Operation::ExtrudeDooSabin;
	case MainWindow::IcosahedralExtrude: return DLFL::Operation::ExtrudeIcosa;
	case MainWindow::DodecahedralExtrude: return DLFL::Operation::ExtrudeDodeca;
	case MainWindow::OctahedralExtrude: return DLFL::Operation::ExtrudeOcta;
	case MainWindow::StellateExtrude: return DLFL::Operation::StellateFace;
	case MainWindow::DoubleStellateExtrude: return DLFL::Operation::DoubleStellateFace;
	case MainWindow::DomeExtrude: return DLFL::Operation::ExtrudeDome;
	default: return DLFL::Operation::ExtrudeCubical;
	}
}

void MainWindow::performRemeshing(void) {
	switch ( remeshingscheme )
		{
		case Dual :
			createDual();
			break;
		case Root3 :
			subdivideRoot3();
			break;
		case Triangulate :
			triangulate();
			break;
		case DualVertexTrunc :
			subdivideSqrt3();
			break;
		case GlobalStellate :
			globalStellate();
			break;
		case Star :
			subdivideStar();
			break;
		case Generic1264 :
			subdivide1264();
			break;
		case Honeycomb :
			subdivideHoneycomb();
			break;
		case VertexTrunc :
			subdivideVertexCutting();
			break;
		case DualGeneric1264 :
			subdivideDual1264();
			break;
		case LinearVertexInsertion :
			subdivideLinearVertexInsertion();
			break;
		case CatmullClark :
			subdivideCatmullClark();
			break;
		case ModifiedStellate :
			subStellate1();
			break;
		case DooSabin :
			subdivideDooSabin();
			break;
		case CornerCutting :
				subdivideCornerCutting();
				break;
		case ModifiedCornerCutting :
			subdivideModifiedCornerCutting();
			break;
		case Simplest :
			subdivideSimplest();
			break;
		case Pentagonal :
			subdividePentagonal();
			break;
		case CubicPentagonal :
			subdivideCubicPentagonal();
			break;
		case DualPentagonal :
			subdivideDualPentagonal();
			break;
		case LoopStyle :
			subdivideLoopStyle();
			break;
		case Loop :
			subdivideLoop();
			break;
		case Root4 :
			subdivideRoot4();
			break;
		case DualLoop :
			subdivideDualLoop();
			break;
		case CheckerBoard :
			subdivideCheckerBoard();
			break;
		case DualCheckerBoard :
			subdivideDualCheckerBoard();
			break;
		case PentagonPreserving :
			subdividePentagonPreserving();
			break;
		case DualPentagonPreserving :
			subdivideDualPentagonPreserving();
			break;
		case HexagonPreserving :
			subdivideRoot4();
			break;
		case DualHexagonPreserving :
			subdivideDualHexagonPreserving();
			break;
		case Fractal :
			subdivideFractal();
			break;
		case ModifiedDoubleStellate :
			subStellate2();
			break;
		case Dome :
			subdivideDome();
			break;
		case DooSabinBC :
			subdivideDooSabinBC();
			break;
		case DooSabinBCNew :
			subdivideDooSabinBCNew();
			break;
		}
	setMode(mode);
	redraw();
}

void MainWindow::performExtrusion(){
	if ( active->numSelectedFaces() >= 1 )
		{
			DLFLFacePtrArray sfptrarr = active->getSelectedFaces();
			if ( sfptrarr[0] )
				{
					if ( !startOperation(extrusionOperation(extrusionmode)) ) return;
					setModified(true);
					vector<DLFLFacePtr>::iterator it;
					for(it = sfptrarr.begin(); it != sfptrarr.end(); it++) {
						switch (extrusionmode){
							case DooSabinExtrude: DLFL::extrudeFaceDS(&object,*it,extrude_dist,num_extrusions,ds_ex_twist,extrude_scale);
							break;
							case CubicalExtrude: DLFL::extrudeFace(&object,*it,extrude_dist,num_extrusions,extrude_rot,extrude_scale);
							break;
							// case IcosahedralExtrude: DLFL::extrudeFaceIcosa(&object,*it,extrude_dist,num_extrusions, ds_ex_twist,extrude_scale);
							case IcosahedralExtrude: 
							// std::cout<< extrude_angle_icosa  << "\t" << num_extrusions  << "\t" << extrude_length1_icosa  << "\t" << extrude_length2_icosa << "\t" << extrude_length3_icosa <<"\n";
							DLFL::extrudeFaceIcosa(&object, *it, extrude_angle_icosa, num_extrusions, extrude_length1_icosa,extrude_length2_icosa,extrude_length3_icosa);
							// DLFL::extrudeFaceCubOcta(&object, *it, extrude_angle_icosa,num_extrusions, extrude_length1_icosa,extrude_length2_icosa,extrude_length3_icosa);
							break;
							// DLFLFacePtr extrudeFaceDodeca(DLFLObjectPtr obj, DLFLFacePtr fptr, double angle, int num, double ex_dist1, double ex_dist2, double ex_dist3, bool hexagonalize);
							case DodecahedralExtrude: 
							DLFL::extrudeFaceDodeca(&object,*it,extrude_angle,num_extrusions, extrude_length1,extrude_length2,extrude_length3, hexagonalize_dodeca_extrude);							
							// case DodecahedralExtrude: DLFL::extrudeFaceDodeca(&object,*it,extrude_dist,num_extrusions, ds_ex_twist,extrude_scale, hexagonalize_dodeca_extrude);							
							// DLFL::extrudeFaceSmallRhombiCubOcta(&object,*it,extrude_angle,num_extrusions, extrude_length1,extrude_length2,extrude_length3);
							break;
							case OctahedralExtrude: DLFL::extrudeDualFace(&object,*it,extrude_dist,num_extrusions, extrude_rot,extrude_scale, dual_mesh_edges_check);
							break;
							case StellateExtrude: DLFL::stellateFace(&object,*it,extrude_dist);							
							break;
							case DoubleStellateExtrude: DLFL::doubleStellateFace(&object,*it,extrude_dist);
							break;
							case DomeExtrude: DLFL::extrudeFaceDome(&object,*it,domeExtrudeLength_factor,domeExtrudeRotation_factor,domeExtrudeScale_factor);
							break;
							default: DLFL::extrudeFace(&object,*it,extrude_dist,num_extrusions,extrude_rot,extrude_scale);
							break;
						};
					}
					active->recomputePatches();
					active->recomputeNormals();						
				}
			active->clearSelectedFaces();
			redraw();
		}
}

// Change the renderer for all viewports
void MainWindow::setRenderer(DLFLRendererPtr rp) {
	active->setRenderer(rp);
}

// Return pointer to the active GLWidget
GLWidget *MainWindow::getActive() {
	return active;
}

// Override redraw() method to mark subwindows also for redraw
void MainWindow::redraw() {
	active->redraw();
}

//--- Methods to perform various operations ---//

// A click without Shift starts a new selection, so these tools take their
// second click with Shift held
QString MainWindow::shiftHint(Mode m) const {
	switch ( m ) {
	case ConnectFaces: return tr("Connect Faces: click a face, then hold Shift and click the second face");
	default: return QString();
	}
}

// Switch to specified operating mode
void MainWindow::setMode(Mode m) {
	// Say so for a tool that needs Shift; take the hint of the last one away
	const QString hint = shiftHint(m), oldHint = shiftHint(mode);
	if ( !hint.isEmpty() ) statusBar()->showMessage(hint);
	else if ( !oldHint.isEmpty() && statusBar()->currentMessage() == oldHint ) statusBar()->clearMessage();
	mode = m;
	
	switch ( mode )	{
		// case BezierMode: // brianb
		//       object.bezierDefaults();
		//       break;
	case EditVertex :    // brianb
	case SelectVertex :
	case MultiSelectVertex :
	case CutVertex :
	case MarkVertex :
		setSelectionMask(MainWindow::MaskVertices);
		MainWindow::num_sel_verts = 0;
		break; 
	case SelectEdge :
	case SelectEdgeLoop :
	case SelectEdgeRing :
	case MultiSelectEdge :
	case DeleteEdge :
	case SubdivideEdge :
	case CollapseEdge :
	case ConnectEdges :
	case CutEdge :
	case TruncateEdge :
	case MarkEdge :
		setSelectionMask(MainWindow::MaskEdges);
		// MainWindow::num_sel_edges = 0;
		break;
	case SelectFace :
	case SelectFaceLoop :
	case MultiSelectFace :
	case SelectCheckerboard :
	case ExtrudeFace :
	case ExtrudeFaceDS :
	case ExtrudeDualFace :
	case ExtrudeFaceDodeca :
	case ExtrudeFaceIcosa :
	case ExtrudeMultipleFaces :
	case StellateFace :
	case DoubleStellateFace :
	case ExtrudeFaceDome :
	case ConnectFaces :
	case ReorderFace :
	case SubdivideFace :
	case CrustModeling :
	case CutFace :
	case SelectFacesByArea:
	case SelectFacesByColor:
	case PaintFace:
	case EyeDropper:
		setSelectionMask(MainWindow::MaskFaces);
		// MainWindow::num_sel_faces = 0;
		break;
	case SelectSimilar:
	//do nothing...
	break;
	// case SelectSimilar :
	// switch(selectionmask){
	// 	case MaskEdges: 
	// 	break;
	// 	case MaskFaces:
	// 	break;
	// 	case MaskVertices:
	// 	
	// 	break;
	// 	default:
	// 	break;
	// };
	// break;
	case SelectCorner :
	case MultiSelectCorner :
	case InsertEdge :
	case SpliceCorners :
	case ConnectFaceVertices :
	case BezierConnectFaces :
	case HermiteConnectFaces :
		setSelectionMask(MainWindow::MaskCorners);
		// MainWindow::num_sel_faceverts = 0;
		break;
	case SelectionWindow:
		// set
	break;
	case NormalMode:
	default :
		// Nothing to be done for other modes except clearing selection lists
		setSelectionMask(MainWindow::MaskNone);									
		// MainWindow::clearSelected();
		break;
	}
	// if (mode != MultiSelectFace)
		// active->hideBrush();
	// else active->showBrush();	
	
	active->setModeString(modeName());
	redraw();
}

// The names that the view shows, in the language of the program
QString MainWindow::modeName() const {
	QString s;
	switch (mode){
		case NormalMode: s = tr("Normal Mode");
		break;
		case SelectVertex: s = tr("Select Vertex");
		break;
		case SelectEdge: s = tr("Select Edge");
		break;
		case SelectFace: s = tr("Select Face");
		break;
		case SelectCorner: s = tr("Select Corner");
		break;
		case MultiSelectVertex: s = tr("Multi-Select Vertex");
		break;
		case MultiSelectEdge: s = tr("Multi-Select Edge");
		break;
		case MultiSelectFace: s = tr("Multi-Select Face");
		break;
		case MultiSelectCorner: s = tr("Multi-Select Corner");
		break;
		case SelectCheckerboard: s = tr("Select Checkerboard");
		break;
		case InsertEdge: s = tr("Insert Edge");
		break;
		case DeleteEdge: s = tr("Delete Edge");
		break;
		case SubdivideEdge: s = tr("Subdivide Edge");
		break;
		case CollapseEdge: s = tr("Collapse Edge");
		break;
		case SpliceCorners: s = tr("Splice Corners");
		break;
		case ConnectEdges: s = tr("Connect Edges");
		break;
		case ExtrudeFace: s = tr("Cubical Extrusion");
		break;
		case ExtrudeFaceDS: s = tr("Doo Sabin Extrusion");
		break;
		case ExtrudeDualFace: s = tr("Dual Extrusion");
		break;
		case ExtrudeFaceDodeca: s = tr("Dodecahedral Extrusion");
		break;
		case ExtrudeFaceIcosa: s = tr("Icosahedral Extrusion");
		break;
		case ExtrudeMultipleFaces: s = tr("Extrude Multiple Faces");
		break;
		case StellateFace: s = tr("Stellate Face");
		break;
		case DoubleStellateFace : s = tr("Double Stellate Face");
		break;
		case ExtrudeFaceDome : s = tr("Dome Extrusion");
		break;
		case ConnectFaceVertices: s = tr("Connect Corners");
		break;
		case ConnectFaces: s = tr("Connect Faces");
		break;
		case BezierConnectFaces: s = tr("Bezier Connect Faces");
		break;
		case HermiteConnectFaces: s = tr("Hermite Connect Faces");
		break;
		case ReorderFace: s = tr("Reorder Face");
		break;
		case SubdivideFace: s = tr("Subdivide Face");
		break;
		case CrustModeling: s = tr("Crust Modeling");
		break;
		case CutEdge: s = tr("Cut Edge");
		break;
		case CutVertex: s = tr("Cut Vertex");
		break;
		case CutEdgeandVertex : s = tr("Cut Edge and Vertex");
		break;
		case CutFace : s = tr("Cut Face");
		break;
		case TruncateEdge: s = tr("Truncate Edge");
		break;
		case MarkEdge: s = tr("Mark Edge");
		break;
		case MarkVertex: s = tr("Mark Vertex");
		break;
		case ConvexHullMode: s = tr("Convex Hull Mode");
		break;
		case EditVertex: s = tr("Edit Vertex");
		break;
		case SelectEdgeLoop: s = tr("Select Edge Loop");
		break;
		case SelectEdgeRing: s = tr("Select Edge Ring");
		break;
		case SelectFaceLoop: s = tr("Select Face Loop");
		break;
		case SelectSimilar: s = tr("Select Similar");
		break;
		case SelectFacesByArea: s = tr("Select Faces By Surf. Area");
		break;
		case SelectionWindow: s = tr("Selection Window");
		break;
		default:	s = tr("-");
		break;
	};
	return s;
}

void MainWindow::setExtrusionMode(ExtrusionMode m){
	extrusionmode = m;
	active->setExtrusionModeString(extrusionModeName());
}

QString MainWindow::extrusionModeName() const {
	QString s;
	switch(extrusionmode){
		case DooSabinExtrude: s = ExtrusionsMode::tr("Doo Sabin");
		break;
		case CubicalExtrude: s = ExtrusionsMode::tr("Cubical");
		break;
		case DodecahedralExtrude: s = ExtrusionsMode::tr("Dodecahedral");
		break;
		case IcosahedralExtrude: s = ExtrusionsMode::tr("Icosahedral");
		break;
		case OctahedralExtrude: s = ExtrusionsMode::tr("Octahedral");
		break;
		// case Dual:
		// break;
		case StellateExtrude: s = ExtrusionsMode::tr("Stellate");
		break;
		case DoubleStellateExtrude: s = ExtrusionsMode::tr("Double Stellate");
		break;
		case DomeExtrude: s = ExtrusionsMode::tr("Dome");
		break;
		default:
		break;
	};
	return s;
}

QString MainWindow::selectionMaskName() const {
	switch ( selectionmask ) {
		case MaskVertices : return tr("Vertices");
		case MaskEdges : return tr("Edges");
		case MaskFaces : return tr("Faces");
		case MaskCorners : return tr("Corners");
		default : return tr("None");
	}
}

// After a change of the language
void MainWindow::retranslateModeNames() {
	active->setModeString(modeName());
	active->setExtrusionModeString(extrusionModeName());
	active->setSelectionMaskString(selectionMaskName());
	active->setRemeshingSchemeString(RemeshingMode::nameOf(remeshingscheme));
	active->redraw();
}

void MainWindow::setSelectionMask(SelectionMask m){
	if (selectionmask != m){
		selectionmask = m;
	
		// active->clearSelected();
		active->redraw();
		//make sure we clear all other selected objects here...
		switch(selectionmask){
		case MaskVertices : 
		active->clearSelectedEdges();
		active->clearSelectedFaces();
		active->clearSelectedCorners();
		// mSelectVerticesMaskAct->activate(QAction::Trigger);
		mSelectVerticesMaskAct->setChecked(true);
		mSelectEdgesMaskAct->setChecked(false);
		mSelectFacesMaskAct->setChecked(false);
		mSelectCornersMaskAct->setChecked(false);
		active->setSelectionMaskString(selectionMaskName());
		break;
		case MaskEdges :	
		active->clearSelectedVertices();
		active->clearSelectedFaces();
		active->clearSelectedCorners();
		// mSelectEdgesMaskAct->activate(QAction::Trigger);
		mSelectVerticesMaskAct->setChecked(false);
		mSelectEdgesMaskAct->setChecked(true);
		mSelectFacesMaskAct->setChecked(false);
		mSelectCornersMaskAct->setChecked(false);
		active->setSelectionMaskString(selectionMaskName());
		break;
		case MaskFaces :	
		active->clearSelectedEdges();
		active->clearSelectedVertices();
		active->clearSelectedCorners();
		// mSelectFacesMaskAct->activate(QAction::Trigger);
		mSelectVerticesMaskAct->setChecked(false);
		mSelectEdgesMaskAct->setChecked(false);
		mSelectFacesMaskAct->setChecked(true);
		mSelectCornersMaskAct->setChecked(false);
		active->setSelectionMaskString(selectionMaskName());
		break;
		case MaskCorners :	
		active->clearSelectedEdges();
		active->clearSelectedFaces();
		active->clearSelectedVertices();
		// mSelectCornersMaskAct->activate(QAction::Trigger);
		mSelectVerticesMaskAct->setChecked(false);
		mSelectEdgesMaskAct->setChecked(false);
		mSelectFacesMaskAct->setChecked(false);
		mSelectCornersMaskAct->setChecked(true);
		active->setSelectionMaskString(selectionMaskName());
		break;
		default:
		active->clearSelectedEdges();
		active->clearSelectedVertices();
		active->clearSelectedCorners();
		active->clearSelectedFaces();
		mSelectVerticesMaskAct->setChecked(false);
		mSelectEdgesMaskAct->setChecked(false);
		mSelectFacesMaskAct->setChecked(false);
		mSelectCornersMaskAct->setChecked(false);
		active->setSelectionMaskString(selectionMaskName());
		
		break;
		}
	}
	else {
		
	}
}

// Keeps the keys that were given to entries with a new name, and says so if an entry
// lost its key. The program doesn't wait for the answer.
void MainWindow::tellAboutShortcuts() {
	if ( !sm->hasNews() ) return;
	sm->writeXml();
	const QString news = sm->news();
	if ( news.isEmpty() ) return;
	QMessageBox *box = new QMessageBox( QMessageBox::Information, tr("Shortcuts"),
		news + "\n\n" + tr("You can change the keys in the Preferences, on the page Shortcuts."), QMessageBox::Ok, this );
	box->setAttribute( Qt::WA_DeleteOnClose );
	box->setWindowModality( Qt::NonModal );
	box->show();
}

void MainWindow::setRemeshingScheme(RemeshingScheme scheme) {
	remeshingscheme = scheme;
	active->setRemeshingSchemeString(RemeshingMode::nameOf(scheme));
}

// Read the DLFL object from a file
void MainWindow::readObject(const char * filename, const char *mtlfilename) {
	active->clearSelected();
	ifstream file(filename), mtlfile;
	if ( mtlfilename )
		mtlfile.open(mtlfilename);
	else
		mtlfile.setstate(ios::failbit);

	if ( QString(filename).endsWith(".dlfl", Qt::CaseInsensitive) )
		object.readDLFL(file, mtlfile);
	else if ( QString(filename).endsWith(".obj", Qt::CaseInsensitive) )
		object.readObject(file, mtlfile);
	file.close();
}

// Read the DLFL object from a file
void MainWindow::readObjectQFile(QString filename) {
	active->clearSelected();
	QFile file(filename);
	if ( !file.open(QIODevice::ReadOnly) ) {
		qWarning("Can't read %s", qPrintable(filename));
		return;
	}

	QByteArray ba = file.readAll();
	const char *filecontents = ba.data();
	string str(filecontents);
	istringstream filestring(str);
	
	ifstream mtlfile;
	mtlfile.setstate(ios::failbit); // there are no materials

	if ( filename.indexOf(".dlfl") == filename.length()-4 || filename.indexOf(".dlfl") == filename.length()-4 )
		object.readDLFL(filestring, mtlfile);
	else if ( filename.indexOf(".OBJ") == filename.length()-4 || filename.indexOf(".obj") == filename.length()-4 )
		object.readObject(filestring, mtlfile);
	file.close();

#ifdef WITH_PYTHON
	DLFLObjectPtr obj = &object;
	if( obj )
		emit loadedObject(obj,filename);
#endif
	active->createPatchObject( );
	
	// std::cout << "readObjectQFile end\n";
}

// Read the DLFL object from a file - use alternate OBJ reader for OBJ files
void MainWindow::readObjectAlt(const char * filename) {
	// active->clearSelected();
	// ifstream file;
	// file.open(filename);
	// if ( strstr(filename,".dlfl") || strstr(filename,".DLFL") )
	// 	object.readDLFL(file);
	// else if ( strstr(filename,".obj") || strstr(filename,".OBJ") )
	// 	object.readObjectAlt(file);
	// file.close();
}

// Write the DLFL object to a file
// Returns false if the type isn't supported or not everything could be written
bool MainWindow::writeObject(const char * filename, const char* mtlfilename, bool with_normals, bool with_tex_coords) {
	const bool isDlfl = QString(filename).endsWith(".dlfl", Qt::CaseInsensitive);
	const bool isObj = QString(filename).endsWith(".obj", Qt::CaseInsensitive);
	if ( !isDlfl && !isObj ) return false;

	ofstream file(filename);
	ofstream mtlfile(mtlfilename);
	if ( !file || !mtlfile ) return false;

	if ( isDlfl )
		object.writeDLFL(file, mtlfile);
	else
		object.writeObject(file, mtlfile, with_normals,with_tex_coords);
	file.close();
	mtlfile.close();
	return !file.fail() && !mtlfile.fail();
}

// Write the DLFL object to a file
void MainWindow::writeMTL(const char * filename) {
	ofstream file;
	file.open(filename);
	object.writeMTL(file);
	file.close();
}

/* stuart - bezier export */
void MainWindow::writePatchOBJ( const char *filename ) {
	if( active->patchobject() != NULL ) {
		ofstream file;
		file.open(filename);
		active->makePatches();
		active->patchobject()->objPatchWrite(file);
		// Without the patch view nothing else needs them
		if( !active->showsPatches() ) active->patchobject()->setOld();
	}
}

/* dave - lg3d export */
void MainWindow::writeLG3d( const char *filename, bool selected ) {
	// if( active->patchobject() != NULL ) {
	ofstream file;
	file.open(filename);
	object.writeLG3d(file, selected);
	file.close();
	// }
}

/* dave - lg3d export */
void MainWindow::writeSTL( const char *filename) {
	ofstream file;
	file.open(filename);
	object.writeSTL(file);
	file.close();
}

// void MainWindow::writeObjectDLFL(const char * filename) {
// 	ofstream file;
// 	file.open(filename);
// 	object.writeDLFL(file);
// 	file.close();
// }

// File handling
void MainWindow::openFile(void) {
	QString fileName = QFileDialog::getOpenFileName(this, tr("Open File..."),
		mSaveDirectory, tr("All Supported Files (*.obj *.dlfl *.stl *.ply *.off);;Wavefront OBJ Files (*.obj);;DLFL Files (*.dlfl);;STL Files (*.stl);;PLY Files (*.ply);;OFF Files (*.off);;All Files (*)"));
	if (!fileName.isEmpty())
		openFile(fileName);
}

// False for a new object, and for a primitive that hasn't been saved: its name,
// such as cube.obj, could belong to another file of the user. False too for an
// STL, PLY or OFF file: Save writes none of these, and the file stays as it is.
bool MainWindow::hasOwnFile() {
	return !curFile.isEmpty() && curFile != "untitled" && !mWasPrimitive && importType(curFile) == MeshFile::None;
}

// The material file that goes with an OBJ or DLFL file
QString MainWindow::materialFile(const QString& fileName) {
	QFileInfo info(fileName);
	return info.path() + "/" + info.completeBaseName() + ".mtl";
}

// Writes the object and its materials, and tells the user if that fails
bool MainWindow::writeFile(const QString& fileName, bool with_normals, bool with_tex_coords) {
	statusBar()->showMessage(tr("Saving File..."),3000);
	QByteArray name = QFile::encodeName(fileName), mtlName = QFile::encodeName(materialFile(fileName));
	if ( !writeObject(name.constData(), mtlName.constData(), with_normals, with_tex_coords) ) {
		statusBar()->clearMessage();
		QMessageBox::warning(this, tr("TopMod27"), tr("Can't save %1").arg(QDir::toNativeSeparators(fileName)));
		setModified(true);
		return false;
	}
	modelSaved();
	statusBar()->showMessage(tr("File saved"), 2000);
	return true;
}

bool MainWindow::saveFile(bool with_normals, bool with_tex_coords) {
	if (!hasOwnFile())
		return saveFileAs(with_normals, with_tex_coords);

	QString curFileTemp(curFile);
	if (mIncrementalSave){
		if (incremental_save_count >= mIncrementalSaveMax){
			//go back to zero, start overwriting files...
			incremental_save_count = 0;
			//insert 00 at the end of hte name before the last dot
			if (curFileTemp.lastIndexOf(".") > -1)
				curFileTemp.insert(curFileTemp.lastIndexOf("."),"000");
			else curFileTemp.append("000");
		}
		else {
			//add the leading zeros for numbers less than 10
			QString t;
			if (incremental_save_count < 10)
				t = QString("00%1").arg(incremental_save_count);
			else t = QString("0%1").arg(incremental_save_count);
			curFileTemp.insert(curFileTemp.lastIndexOf("."),t);
		}
	}
	bool saved = writeFile(mSaveDirectory + "/" + curFileTemp, with_normals, with_tex_coords);
	if (saved && mIncrementalSave)
		incremental_save_count++;
	return saved;
}

bool MainWindow::saveFileAs(bool with_normals, bool with_tex_coords) {
	// The model of cube.stl is offered as cube.obj
	const QString name = importType(curFile) == MeshFile::None ? curFile : QFileInfo(curFile).completeBaseName() + ".obj";
	QString fileName = QFileDialog::getSaveFileName(this, tr("Save File As..."),
		mSaveDirectory + "/" + name,
		tr("All Supported Files (*.obj *.dlfl);;Wavefront OBJ Files (*.obj);;DLFL Files (*.dlfl);;All Files (*)"));
	if (fileName.isEmpty())
		return false;

	// The extension decides on the format, so there has to be one
	QString type = QFileInfo(fileName).suffix().toLower();
	if (type != "obj" && type != "dlfl") {
		fileName.append(".obj");
		// The dialog asked about the name without the extension
		if (QFile::exists(fileName) &&
				QMessageBox::question(this, tr("TopMod27"), tr("%1 already exists. Do you want to replace it?").arg(QFileInfo(fileName).fileName())) != QMessageBox::Yes)
			return false;
	}

	//reset the incremental save count no matter what...?
	incremental_save_count = 0;
	if (mIncrementalSave)
		fileName.insert(fileName.lastIndexOf("."),"000");
	const FileState before = fileState();
	setCurrentFile(fileName);
	mWasPrimitive = mIsPrimitive = false;

	mSaveDirectory = QFileInfo(fileName).absolutePath();
	mPreferencesDialog->setSaveDirectory(mSaveDirectory);
	renameUndoSteps(before);

	bool saved = writeFile(fileName, with_normals, with_tex_coords);
	if (saved && mIncrementalSave)
		incremental_save_count++;
	return saved;
}

void MainWindow::setCurrentFile(QString fileName) {

	curFile = QFileInfo(fileName).fileName();

	//dir name for mtl loading...??? dave 11.07
	QString dirName = QFileInfo(fileName).absolutePath();
	QByteArray ba2 = QFile::encodeName(dirName);
	const char *dirname = ba2.data();
	object.setDirname(dirname);

	//base file name for the mtllib thing...
	QString baseName = QFileInfo(fileName).completeBaseName();
	QByteArray ba = QFile::encodeName(baseName);
	const char *filename = ba.data();
	object.setFilename(filename);

	QString shownName;
	if (curFile.isEmpty())
		shownName = "untitled.obj";
	else
		shownName = curFile;

	setWindowTitle( tr("%1[*] - %2").arg(shownName).arg(tr("TopMod27")));
	setModified(false);
}


/* stuart - bezier export */
bool MainWindow::saveFileBezierOBJ( ) {
	QString fileName = QFileDialog::getSaveFileName(this,
																									tr("Save Bezier Patch (OBJ)..."),
																									mSaveDirectory+ "/" + curFile,
																									tr("Wavefront OBJ Files (*.obj);;All Files (*)"));
	if (!fileName.isEmpty()){
		QByteArray ba = QFile::encodeName(fileName);
		const char *filename = ba.data();
		writePatchOBJ(filename);
		return true;
	}
	return false;
}

/* dave - lg3d export */
bool MainWindow::saveFileLG3d( ) {
	QString fileName = QFileDialog::getSaveFileName(this,
																									tr("Export to LiveGraphics3D  (M)..."),
																									mSaveDirectory+ "/" + curFile,
																									tr("Mathematica Graphics3D Files (*.m);;All Files (*)"));
	if (!fileName.isEmpty()){
		QByteArray ba = QFile::encodeName(fileName);
		const char *filename = ba.data();
		writeLG3d(filename, false);
		return true;
	}
	return false;
}


bool MainWindow::saveFileLG3dSelected( ) {
	QString fileName = QFileDialog::getSaveFileName(this,
																									tr("Export Selected Faces to LiveGraphics3D  (M)..."),
																									mSaveDirectory+ "/" + curFile,
																									tr("Mathematica Graphics3D Files (*.m);;All Files (*)"));
	if (!fileName.isEmpty()){
		QByteArray ba = QFile::encodeName(fileName);
		const char *filename = ba.data();
		writeLG3d(filename, true);
		return true;
	}
	return false;
}

/* dave - stl export */
bool MainWindow::saveFileSTL( ) {
	QString fileName = QFileDialog::getSaveFileName(this,
																									tr("Export STL..."),
																									mSaveDirectory+ "/" + curFile,
																									tr("STL Files (*.stl);;All Files (*)"));
	if ( fileName.isEmpty() ) return false;
	return saveFileSTL(fileName);
}

// STL holds only triangles: faces with more sides are written as several. The
// model, the undo list and the "modified" mark stay as they are.
bool MainWindow::saveFileSTL(QString fileName) {
	ofstream file(QFile::encodeName(fileName).constData());
	if ( file ) object.writeSTL(file);
	file.close();
	if ( file.fail() ) {
		QMessageBox::warning(this, tr("TopMod27"), tr("Can't save %1").arg(QDir::toNativeSeparators(fileName)));
		return false;
	}
	return true;
}

bool MainWindow::exportPLY() {
	return exportFileAs(tr("Export PLY..."), ".ply", tr("PLY Files (*.ply);;All Files (*)"));
}

bool MainWindow::exportOFF() {
	return exportFileAs(tr("Export OFF..."), ".off", tr("OFF Files (*.off);;All Files (*)"));
}

bool MainWindow::exportFileAs(const QString& title, const QString& suffix, const QString& filter) {
	QString fileName = QFileDialog::getSaveFileName(this, title,
		mSaveDirectory + "/" + QFileInfo(curFile).completeBaseName() + suffix, filter);
	if ( fileName.isEmpty() ) return false;
	if ( !fileName.endsWith(suffix, Qt::CaseInsensitive) ) {
		fileName.append(suffix);
		// The dialog asked about the name without the extension
		if ( QFile::exists(fileName) &&
				QMessageBox::question(this, tr("TopMod27"), tr("%1 already exists. Do you want to replace it?").arg(QFileInfo(fileName).fileName())) != QMessageBox::Yes )
			return false;
	}
	return exportFile(fileName);
}

// Writes a PLY or OFF file. The model, its name, the undo list and the
// "modified" mark stay as they are.
bool MainWindow::exportFile(const QString& fileName) {
	if ( MeshFile::write(fileName.toStdString(), object) ) return true;
	QMessageBox::warning(this, tr("TopMod27"), tr("Can't save %1").arg(QDir::toNativeSeparators(fileName)));
	return false;
}

/* dave - png opengl viewport screenshot export */
bool MainWindow::viewportScreenshot( ) {
	
	// viewportPixmap = QPixmap::grabWidget(active,0,0,active->width(),active->height());
	// viewportPixmap = QPixmap::grabWindow(active->winId(),/*mapToGlobal(active->pos()).x()*/0,/*mapToGlobal(active->pos()).y()*/0,active->width(),active->height());
	QImage image = active->grabFramebuffer();
	QString format = "png";
	QString initialPath = mSaveDirectory + "/untitled." + format;

	QString fileName = QFileDialog::getSaveFileName(this, tr("Save Viewport Screenshot As"),
																									initialPath,
																									tr("%1 Files (*.%2);;All Files (*)")
																									.arg(format.toUpper())
																									.arg(format));
	if (!fileName.isEmpty()){
		image.save(fileName, format.toLatin1());
		return true;
	}
	return false;
}

bool MainWindow::appScreenshot(){
	// appPixmap = QPixmap::grabWidget(this);
	appPixmap = this->grab();
	
	QString format = "png";
	QString initialPath = mSaveDirectory + "/untitled." + format;

	QString fileName = QFileDialog::getSaveFileName(this, tr("Save App Screenshot As"),
																									initialPath,
																									tr("%1 Files (*.%2);;All Files (*)")
																									.arg(format.toUpper())
																									.arg(format));
	if (!fileName.isEmpty()){
		appPixmap.save(fileName, format.toLatin1());
		return true;
	}
	return false;
}

// A primitive replaces the model as a file does: it asks about the changes
// first, and Cancel keeps the model, its name and its undo steps. The model
// it replaces is an undo step, changed or not.
bool MainWindow::loadPrimitive(const QString& name) {
	if (!maybeSave())
		return false;
	if (!undoPush())
		return false;
	mIsPrimitive = true;
	mWasPrimitive = true;
	setCurrentFile(name);
	readObjectQFile(":/" + name);
	modelReplaced();
	//active->recomputePatches();
	active->recomputeNormals();
	active->redraw();
	return true;
}

void MainWindow::loadCube() { loadPrimitive("cube.obj"); }
void MainWindow::loadOctahedron() { loadPrimitive("octahedron.obj"); }
void MainWindow::loadTetrahedron() { loadPrimitive("tetrahedron.obj"); }
void MainWindow::loadDodecahedron() { loadPrimitive("dodecahedron.obj"); }
void MainWindow::loadIcosahedron() { loadPrimitive("icosahedron.obj"); }
void MainWindow::loadSoccerball() { loadPrimitive("soccerball.obj"); }
void MainWindow::loadGeodesic() { loadPrimitive("geodesic.obj"); }

bool MainWindow::isModified(){
	return mIsModified;
}

// True: the model changed, into a state that it hasn't had before. False only
// takes the mark away.
void MainWindow::setModified(bool isModified){
	if (isModified)
		mModelState = ++mLastState;
	showModified(isModified);
}

// The mark alone, as an undo or redo sets it
void MainWindow::showModified(bool modified) {
	mIsModified = modified;
	setWindowModified(mIsModified);
}

// The file holds the model as it is now
void MainWindow::modelSaved() {
	mSavedState = mModelState;
	showModified(false);
}

// The limits of the thicknesses follow the size of the model. This comes after each
// change of it, and goes through its points only if it is in another state than last time.
void MainWindow::showModelSize() {
	if ( mSizedState == mModelState ) return;
	mSizedState = mModelState;
	double size = 0;
	if ( object.num_vertices() > 0 ) {
		Vector3d low, high;
		object.boundingBox(low, high);
		for ( int k = 0; k < 3; k++ ) size = qMax(size, high[k] - low[k]);
	}
	mHighgenusMode->showModelSize(qIsFinite(size) ? size : 0);
}

// A model from a file or the primitives, or a new one, in place of the last
void MainWindow::modelReplaced() {
	mModelState = ++mLastState;
	mFramed = false;
	restoreTransforms({ Vector3d(), Vector3d(1, 1, 1), Quaternion(), Transformation() });
	modelSaved();
}

void MainWindow::switchPerspView(){
	active->resetCamera();
	// active->switchTo(VPPersp);
	active->redraw();
}

void MainWindow::switchTopView(){
	// active->switchTo(VPTop);
	active->redraw();
}

void MainWindow::switchBottomView(){
	// active->switchTo(VPBottom);
	active->redraw();
}

void MainWindow::switchRightView(){
	// active->switchTo(VPRight);
	active->redraw();
}

void MainWindow::switchLeftView(){
	// active->switchTo(VPLeft);
	active->redraw();
}

void MainWindow::switchFrontView(){
	// active->switchTo(VPFront);
	active->redraw();
}

void MainWindow::switchBackView(){
	// active->switchTo(VPBack);
	active->redraw();
}

//recurse through selected faces to get a list of checkerboard selection for the entire object
void MainWindow::getCheckerboardSelection(DLFLFacePtr fptr) {
	if (fptr){
		int numShared = 0;
		DLFLFacePtrArray fparray;
		vector<DLFLFacePtr>::iterator it;
		fptr->getNeighboringFaces(fparray);
		for ( it = fparray.begin(); it != fparray.end(); it++){
			if (fptr->sharesOneVertex((*it)) && !active->isSelected(*it)){
				numShared++;
				if (deselect_edges){
					active->clearSelectedFace(*it);
					num_sel_faces--;
				}
				else {
					active->setSelectedFace(*it);
					num_sel_faces++;					
				}
				getCheckerboardSelection((*it));
			}
		}//end for loop
		if (numShared == 0) return; //break out of recursive loop is there are no one vertex sharing faces
	}		
}

//recurse through selected edge to get a list of 
void MainWindow::getEdgeLoopSelection(DLFLEdgePtr eptr) {
	if (eptr){
		//first check to see if edge only connects to only three other edges
		DLFLVertexPtr vp1, vp2;
		DLFLEdgePtrArray eparray;
		vector<DLFLEdgePtr>::iterator it;
		eptr->getVertexPointers(vp1,vp2);
		if (vp1->valence() == 4 && vp2->valence() == 4){
			//get edges conected to vertex 1
			eparray.clear();
			vp1->getEdges(eparray);
			//loop through them to find the one that doesn't share a face
			for (it = eparray.begin(); it != eparray.end(); it++){
				if ( !coFacial(*it,eptr) ){
					if (deselect_edges){
						active->clearSelectedEdge(*it);
						num_sel_edges--;
						getEdgeLoopSelection(*it);
					}
					else if (!active->isSelected(*it)){
						active->setSelectedEdge(*it);
						num_sel_edges++;
						getEdgeLoopSelection(*it);
					}
				}
			}//end for loop
			//get edges conected to vertex 2
			eparray.clear();
			vp2->getEdges(eparray);
			//loop through them to find the one that doesn't share a face
			for (it = eparray.begin(); it != eparray.end(); it++){
				if ( !coFacial(*it,eptr) ){
					if (deselect_edges){
						active->clearSelectedEdge(*it);
						num_sel_edges--;
						getEdgeLoopSelection(*it);
					}
					else if (!active->isSelected(*it)){
						active->setSelectedEdge(*it);
						num_sel_edges++;
						getEdgeLoopSelection(*it);
					}
				}
			}//end for loop
			return;
		}//end if vp->valence
		return;
	}	
}

//recurse through selected edge to get a list of 
void MainWindow::getFaceLoopSelection(DLFLEdgePtr eptr, bool start, DLFLFacePtr face_loop_marker, bool select_face_loop) {
	if ( (eptr == face_loop_start_edge) && !start) 
		return;

	int idx = 0;
	DLFLEdgePtrArray edges;
	vector<DLFLEdgePtr>::iterator it;
	DLFLFacePtr fptr1, fptr2;
	//get the two faces corresponding to this edge ptr
	eptr->getFacePointers(fptr1,fptr2);
	//check if the two faces are quads
	if (fptr1 && fptr1->numFaceVertexes() == 4 && !(fptr1 == face_loop_marker) ){
		if (!active->isSelected(fptr1)){
			active->setSelectedFace(num_sel_faces,fptr1);
			num_sel_faces++;
		}
		fptr1->getEdges(edges);
		idx =0;
		for (it = edges.begin(); it != edges.end(); it++){
			if (*it == eptr){
				getFaceLoopSelection(edges[(idx+2)%4],false,fptr1, select_face_loop);
			}
			idx++;
		}//end for loop
	}
	if (fptr2 && fptr2->numFaceVertexes() == 4 && !(fptr2 == face_loop_marker) ){
		if (!active->isSelected(fptr2)){
			active->setSelectedFace(num_sel_faces,fptr2);
			num_sel_faces++;
		}
		fptr2->getEdges(edges);
		idx =0;
		for (it = edges.begin(); it != edges.end(); it++){
			if (*it == eptr){
				getFaceLoopSelection(edges[(idx+2)%4], false, fptr2, select_face_loop);
				// return;
			}
			idx++;
		}//end for loop
	}
}

//recurse through selected edge to get a list of 
void MainWindow::getEdgeRingSelection(DLFLEdgePtr eptr, bool start, DLFLFacePtr face_loop_marker, bool select_face_loop) {
	if ( (eptr == edge_ring_start_edge) && !start) 
		return;

	int idx = 0;
	DLFLEdgePtrArray edges;
	vector<DLFLEdgePtr>::iterator it;
	DLFLFacePtr fptr1, fptr2;
	if (!active->isSelected(eptr)){
		active->setSelectedEdge(eptr);
		num_sel_edges++;
	}
	//get the two faces corresponding to this edge ptr
	eptr->getFacePointers(fptr1,fptr2);
	//check if the two faces are quads
	if (fptr1 && fptr1->numFaceVertexes() == 4 && !(fptr1 == face_loop_marker) ){
		fptr1->getEdges(edges);
		idx =0;
		for (it = edges.begin(); it != edges.end(); it++){
			if (*it == eptr){
				getEdgeRingSelection(edges[(idx+2)%4],false,fptr1, select_face_loop);
			}
			idx++;
		}//end for loop
	}
	if (fptr2 && fptr2->numFaceVertexes() == 4 && !(fptr2 == face_loop_marker) ){
		fptr2->getEdges(edges);
		idx =0;
		for (it = edges.begin(); it != edges.end(); it++){
			if (*it == eptr){
				getEdgeRingSelection(edges[(idx+2)%4], false, fptr2, select_face_loop);
				// return;
			}
			idx++;
		}//end for loop
	}
}

void MainWindow::setLanguageSpanish(){
	changeLanguage("es");
}

void MainWindow::setLanguageFrench(){
	changeLanguage("fr");
}

void MainWindow::setLanguageGerman(){
	changeLanguage("de");
}

void MainWindow::setLanguageItalian(){
	changeLanguage("it");
}

void MainWindow::setLanguageHindi(){
	changeLanguage("hi");
}

void MainWindow::setLanguageEnglish(){
	changeLanguage("en");
}

// The languages of the menu, as topmod_de.ts names them, and what their entries are
QList<std::pair<QString, QAction*>> MainWindow::languages() const {
	return { { "en", englishAct }, { "es", spanishAct }, { "de", germanAct }, { "fr", frenchAct }, { "it", italianAct }, { "hi", hindiAct } };
}

void MainWindow::showLanguage(const QString& language) {
	// Only one language at a time: a text that is missing in the new one is shown
	// in English then, and not in the language before
	QCoreApplication::removeTranslator(mTranslator);
	if ( language != "en" && mTranslator->load(":/lang/topmod_" + language) )
		QCoreApplication::installTranslator(mTranslator);
	for ( const auto& [name, entry] : languages() )
		if ( name == language ) entry->setChecked(true);
}

// The user's choice, which is kept for the next start
void MainWindow::changeLanguage(const QString& language) {
	showLanguage(language);
	mSettings->setValue("Language", language);
}

/**
* \brief realtime app translation function
* 
* \todo all translatable text will eventually go in this function, but that would take forever! we'll see if there's another 
* way to handle that. it's probably going to be a matter of putting all the QAction->setText() and 
* QAction->setTooltip() calls into one function. This is going to be a pain but could be beneficial in the long run
* I'm testing it out right now. we'll see how this goes...
* 
*/
void MainWindow::retranslateUi() {

	//retranslate all the operating mode classes
	mBasicsMode->retranslateUi();
	mExtrusionsMode->retranslateUi();
	mRemeshingMode->retranslateUi();
	setRemeshingScheme(remeshingscheme); // its name in the view
	mTexturingMode->retranslateUi();
	mHighgenusMode->retranslateUi();
	mConicalMode->retranslateUi();
	mExperimentalMode->retranslateUi();
	
	if ( QWidget *options = mToolOptionsStackedWidget->currentWidget() )
		mToolOptionsDockWidget->setWindowTitle(tr("Tool Options - ") + options->windowTitle());
	mAnimatedHelpDockWidget->setWindowTitle(tr("TopMod27 Animated Help"));

	#ifdef WITH_PYTHON
	mScriptEditor->retranslateUi();
	mScriptEditorDockWidget->setWindowTitle(tr("Script Editor"));
	mShowScriptEditorAct->setStatusTip( tr("Show the script editor to execute DLFL commands") );
	#endif

	//from createMenus()
	mFileMenu->setTitle(tr("&File"));
	mEditMenu->setTitle(tr("&Edit"));
	mDisplayMenu->setTitle(tr("&Display"));
	mRendererMenu->setTitle(tr("&Renderer"));
	mShowIDsMenu->setTitle(tr("&Show IDs"));
	mNewMenu->setTitle(tr("&New"));
	mExportMenu->setTitle(tr("&Export"));
	mPrimitivesMenu->setTitle(tr("&Primitives"));
	if ( mGeneratorsMenu ) mGeneratorsMenu->setTitle(tr("&Generators"));
	mSelectionMenu->setTitle(tr("&Selection"));
	mToolsMenu->setTitle(tr("&Tools"));
	mObjectMenu->setTitle(tr("&Object"));
	mSelectionMaskMenu->setTitle(tr("Selection &Masks"));
	mWindowMenu->setTitle(tr("&Window"));
	mHelpMenu->setTitle(tr("&Help"));
	mLanguageMenu->setTitle(tr("&Language"));


	//from creatActions()!
	mNewFileAct->setText(tr("&New File..."));
	mNewFileAct->setStatusTip(tr("Open a blank file and clear the undo list"));
	mOpenAct->setText(tr("&Open..."));
	mOpenAct->setStatusTip(tr("Open an existing file"));
	mSaveAct->setText(tr("&Save"));
	mSaveAct->setStatusTip(tr("Save the document to disk"));
	mSaveAsAct->setText(tr("Save &As..."));
	mSaveAsAct->setStatusTip(tr("Save the document under a new name"));
	mSavePatchesAct->setText(tr("Save &Patch OBJ..."));
	mSavePatchesAct->setStatusTip(tr("Save a bezier patch .obj file"));
	mSaveLG3dAct->setText(tr("Export LiveGrahpics3D..."));
	mSaveLG3dAct->setStatusTip(tr("Export a LiveGraphics3D (*.m) file for embedding into the TopMod Wiki, Warning: you cannot import this file back into TopMod27"));
	mSaveLG3dSelectedAct->setText(tr("Export LG3d (Sel. Faces)..."));
	mSaveLG3dSelectedAct->setStatusTip(tr("Export a LiveGraphics3D (*.m) of the current selected faces file for embedding into the TopMod Wiki, Warning: you cannot import this file back into TopMod27"));
	mExportSTLAct->setText(tr("Export STL..."));
	mExportSTLAct->setStatusTip(tr("Export a stereolithography (*.stl) file for use with various rapid prototyping software and hardware"));
	mExportPLYAct->setText(tr("Export PLY..."));
	mExportPLYAct->setStatusTip(tr("Export a polygon (*.ply) file, which keeps faces with more than 3 sides"));
	mExportOFFAct->setText(tr("Export OFF..."));
	mExportOFFAct->setStatusTip(tr("Export an object file format (*.off) file, which keeps faces with more than 3 sides"));
	mScreenshotAppAct->setText(tr("Save App Screenshot..."));
	mScreenshotAppAct->setStatusTip(tr("Save a screenshot of the entire main application window (*.png)"));
	mScreenshotViewportAct->setText(tr("Save Viewport Screenshot..."));
	mScreenshotViewportAct->setStatusTip(tr("Save a screenshot of the contents of the OpenGL viewport (*.png)"));
	loadTextureAct->setText(tr("Load &Texture..."));
	loadTextureAct->setStatusTip(tr("Load Texture from file"));
	printInfoAct->setText(tr("Print &Information"));
	printInfoAct->setStatusTip(tr("Print Information to the console"));
	printFaceListAct->setText(tr("Print &Face List"));
	printFaceListAct->setStatusTip(tr("Print Face List to the console"));
	printVertexListAct->setText(tr("Print &Vertex List"));
	printVertexListAct->setStatusTip(tr("Save the document under a new name"));
	printEdgeListAct->setText(tr("Print &Edge List"));
	printEdgeListAct->setStatusTip(tr("Print Edge list to the console"));
	mPrintCVListAct->setText(tr("Print &CV List"));
	mPrintCVListAct->setStatusTip(tr("Print CV list to the console"));
	mExitAct->setText(tr("E&xit"));
	mExitAct->setStatusTip(tr("Exit the application"));


	//quick command quicksilver like interface
	#ifdef QCOMPLETER
	mQuickCommandAct->setText(tr("Quick Command"));
	mQuickCommandAct->setStatusTip(tr("Quick Command Access with Autocompletion"));
	#endif		
	//Edit Menu Actions
	mDeleteSelectedAct->setText(/*QIcon(":images/edit-undo.png"),*/ tr("&Delete Selected"));
	mDeleteSelectedAct->setStatusTip(tr("Delete Selected"));
	mUndoAct->setText(tr("&Undo"));
	mRedoAct->setText(tr("&Redo"));
	mClearUndoListAct->setText(tr("&Clear Undo List"));
	//View Menu Actions
	mPerspViewAct->setText( tr("&Reset Camera"));
	mZoomOutAct->setText( tr("Zoom Out"));
	mZoomInAct->setText( tr("Zoom In"));
	// mTopViewAct->setText( tr("&Top View"));
	// 	mBottomViewAct->setText( tr("&Bottom View"));
	// 	mFrontViewAct->setText( tr("&Front View"));
	// 	mBackViewAct->setText( tr("B&ack View"));
	// 	mLeftViewAct->setText( tr("&Left View"));
	// 	mRightViewAct->setText( tr("&Right View"));

	//Display Menu Actions
	mFullscreenAct->setText(tr("&Full Screen"));
	mFullscreenAct->setStatusTip(tr("Toggle Full Screen"));
	showVerticesAct->setText(tr("Show &Vertices"));
	mShowFaceIDsAct->setText(tr("Show &Face IDs"));
	mShowEdgeIDsAct->setText(tr("Show &Edge IDs"));
	mShowVertexIDsAct->setText(tr("Show &Vertex IDs"));
	mShowSelectedIDsAct->setText(tr("Show &Selected IDs"));
	showSilhouetteAct->setText(tr("Show &Silhouette"));
	showWireframeAct->setText(tr("Show &Wireframe"));
	showGridAct->setText(tr("Show &Grid"));
	showCoordinateAxesAct->setText(tr("Show &Coordinate Axes"));
	objectOrientationAct->setText(tr("Reverse Object"));
	mShowNormalsAct->setText(tr("Show &Normals"));
	mShowFaceCentroidsAct->setText(tr("Show &Face Centroids"));
	showHUDAct->setText(tr("Show &Heads Up Display"));
	showHUDAct->setStatusTip(tr("Show the Heads Up Display"));
	mAntialiasingAct->setText(tr("Toggle &Antialiasing"));
	mAntialiasingAct->setStatusTip(tr("Toggle Antialiasing"));

	#ifdef WITH_PYTHON
	mShowScriptEditorAct->setStatusTip( tr("Show the script editor to execute DLFL commands") );
	#endif

	mShowToolOptionsAct->setStatusTip( tr("Show the tool options window") );
	mShowAnimatedHelpAct->setStatusTip( tr("Show/Hide the animated help window") );

	//Renderer Menu Actions
	wireframeRendererAct->setText(tr("&Wireframe Renderer"));
	wireframeRendererAct->setStatusTip(tr("Switch the current renderer to Wireframe"));
	normalRendererAct->setText(tr("&Normal Renderer"));
	normalRendererAct->setStatusTip(tr("Switch the current renderer to Normal"));
	lightedRendererAct->setText(tr("&Lighted Renderer"));
	lightedRendererAct->setStatusTip(tr("Switch the current renderer to Lighted"));
	texturedRendererAct->setText(tr("&Textured Renderer"));
	texturedRendererAct->setStatusTip(tr("Switch the current renderer to Textured"));
	texturedLightedAct->setText(tr("Te&xtured Lighted Renderer"));
	texturedLightedAct->setStatusTip(tr("Switch the current renderer to Textured Lit"));
	patchRendererAct->setText(tr("&Patch Renderer"));
	patchRendererAct->setStatusTip(tr("Switch the current renderer to Patch"));
	colorableRendererAct->setText(tr("&Colorable Renderer"));
	colorableRendererAct->setStatusTip(tr("Switch the current renderer to Colorable"));

	//PRIMITIVES MENU ACTIONS
	pCubeAct->setText(tr("&Cube"));
	pCubeAct->setStatusTip(tr("Load a Cube"));
	pOctahedronAct->setText(tr("&Octahedron"));
	pOctahedronAct->setStatusTip(tr("Load an octahedron"));
	pTetrahedronAct->setText(tr("&Tetrahedron"));
	pTetrahedronAct->setStatusTip(tr("Load a tetrahedron"));
	pDodecahedronAct->setText(tr("&Dodecahedron"));
	pDodecahedronAct->setStatusTip(tr("Load a dodecahedron"));
	pIcosahedronAct->setText(tr("&Icosahedron"));
	pIcosahedronAct->setStatusTip(tr("Load an icosahedron"));
	pSoccerBallAct->setText(tr("&Soccer ball"));
	pSoccerBallAct->setStatusTip(tr("Load a soccer ball"));
	pGeodesicAct->setText(tr("&Geodesic Dome"));
	pGeodesicAct->setStatusTip(tr("Load a geodesic dome"));
	//Object Menu Actions
	subdivideAllEdgesAct->setText(tr("Subdivide All &Edges"));
	planarizeAllFacesAct->setText(tr("Planarize All &Faces"));
	makeObjectSphericalAct->setText(tr("Make &Object Spherical"));
	mCleanup2gonsAct->setText(tr("Cleanup 2-gons"));
	mCleanupWingedVerticesAct->setText(tr("Remove valence-2 vertices"));
	mSplitValence2VerticesAct->setText(tr("Split valence-2 vertices"));
	makeObjectSmoothAct->setText(tr("Make Object &Smooth"));
	mPerformCuttingAct->setText(tr("Perform Cutting"));
	mPerformCuttingAct->setStatusTip(tr("Cut selected faces, edges, or vertices based on the current selection mask"));
	createCrustScalingAct->setText(tr("&Create Crust (Scaling)"));
	createCrustScalingAct->setStatusTip(tr("Create a crust using the currently selected faces with scaling mode"));
	createCrustThicknessAct->setText(tr("Create Crust (&Thickness)"));
	createCrustThicknessAct->setStatusTip(tr("Create a crust using the currently selected faces with thickness mode"));
	makeWireframeAct->setText(tr("Create Wireframe"));
	makeWireframeAct->setStatusTip(tr("Create a wireframe model using the current options"));
	makeColumnsAct->setText(tr("Create Columns"));
	makeColumnsAct->setStatusTip(tr("Create a column model using the current options"));
	makeSierpinskiAct->setText(tr("Create Sierpinski"));
	makeSierpinskiAct->setStatusTip(tr("Create a sierpinski tetrahedra"));
	computeLightingAct->setText(tr("Compute &Lighting"));
	computeNormalsAndLightingAct->setText(tr("Compute &Normals and Lighting"));
	mTextureCoordinatesMenu->setTitle(tr("Assign &Texture Coordinates"));
	wholePictureAct->setText(tr("&Whole Picture on Each Face"));
	wholePictureAct->setStatusTip(tr("Texture coordinates that show the whole texture upright on every face"));
	pictureAroundAct->setText(tr("&Around the Model"));
	pictureAroundAct->setStatusTip(tr("Texture coordinates that lay the texture on the model from six sides"));
	randomTilesAct->setText(tr("&Random Tiles"));
	randomTilesAct->setStatusTip(tr("Texture coordinates that show a random tile of the texture on every face"));
	//SELECTION MENU ACTIONS
	selectVertexAct->setText(tr("Select &Vertex"));
	selectVertexAct->setStatusTip(tr("Select a Vertex"));
	selectMultipleVerticesAct->setText(tr("Select Multiple Vertices"));
	selectMultipleVerticesAct->setStatusTip(tr("Select multiple vertices"));
	mEditVertexAct->setText(tr("Edit Verte&x"));
	mEditVertexAct->setStatusTip(tr("Select and Move Vertices One at a time."));
	selectFaceAct->setText(tr("Select &Face"));
	selectFaceAct->setStatusTip(tr("Select One Face. Just for practice. :)"));
	selectFaceLoopAct->setText(tr("Select Face Loo&p"));
	selectFaceLoopAct->setStatusTip(tr("Select a Face Loop."));
	selectEdgeRingAct->setText(tr("Select Edge &Ring"));
	selectEdgeRingAct->setStatusTip(tr("Select an Edge Ring."));
	selectMultipleFacesAct->setText(tr("Select &Multiple Faces"));
	selectSimilarFacesAct->setText(tr("Select &Similar Faces"));
	selectFacesByAreaAct->setText(tr("Select Faces By Surf. Area"));
	selectFacesByColorAct->setText(tr("Select Faces By Color"));
	mSelectionWindowAct->setText(tr("Selection Window"));
	selectCheckerboardFacesAct->setText(tr("C&heckerboard Select Faces"));
	selectAllAct->setText(tr("Select &All"));
	mGrowSelectionAct->setText(tr("Grow Selection"));
	mShrinkSelectionAct->setText(tr("Shrink Selection"));
	selectInverseAct->setText(tr("Select &Inverse"));
	selectEdgeAct->setText(tr("Select &Edge"));
	selectEdgeAct->setStatusTip(tr("Select one Edge"));
	mCollapseSelectedEdgesAct->setText(tr("Collapse Selected Edges"));
	mCollapseSelectedEdgesAct->setStatusTip(tr("Collapse Selected Edges"));
	selectMultipleEdgesAct->setText(tr("Select Multiple Edges"));
	selectMultipleEdgesAct->setStatusTip(tr("Select multiple edges"));
	selectEdgeLoopAct->setText(tr("Select Edge &Loop"));
	selectEdgeLoopAct->setStatusTip(tr("Select an Edge Loop"));
	selectCornerAct->setText(tr("Select &Corner"));
	selectCornerAct->setStatusTip(tr("Select a Corner"));
	exitSelectionModeAct->setText(tr("E&xit Selection Mode"));
	clearSelectedModeAct->setText(tr("&Clear Selected"));
	mSelectVerticesMaskAct->setText(tr("Select &Vertices"));
	mSelectVerticesMaskAct->setStatusTip(tr("Select by Component type: Vertices"));
	mSelectEdgesMaskAct->setText(tr("Select &Edges"));
	mSelectEdgesMaskAct->setStatusTip(tr("Select by Component type: Edges"));
	mSelectFacesMaskAct->setText(tr("Select &Faces"));
	mSelectFacesMaskAct->setStatusTip(tr("Select by Component type: Faces"));
	mSelectCornersMaskAct->setText(tr("Select &Corners"));
	mSelectCornersMaskAct->setStatusTip(tr("Select by Component type: Corners"));

	//SETTINGS ACTIONS	
	mPreferencesAct->setText(tr("&Preferences"));
	mPreferencesAct->setStatusTip(tr("Open the Preferences Dialog"));

	//LANGUAGE MENU BAR ACTIONS
	englishAct->setText(tr("English"));
	spanishAct->setText(tr("Spanish"));
	germanAct->setText(tr("German"));
	frenchAct->setText(tr("French"));
	italianAct->setText(tr("Italian"));
	hindiAct->setText(tr("Hindi"));


	mSubdivideSelectedFacesAct->setText(tr("Subdivide Selected Faces"));
	mSubdivideSelectedFacesAct->setStatusTip( tr("Subdivide all Selected Faces") );
	mPaintSelectedFacesAct->setText(tr("Paint Selected Faces"));
	mPaintSelectedFacesAct->setStatusTip( tr("Paint all Selected Faces") );
	mClearMaterialsAct->setText(tr("Clear Materials"));
	mClearMaterialsAct->setStatusTip( tr("Clear Materials") );
	mSubdivideSelectedEdgesAct->setText(tr("Subdivide Selected Edges"));
	mSubdivideSelectedEdgesAct->setStatusTip( tr("Subdivide all Selected Edges") );
	mPerformRemeshingAct->setText(tr("Perform Remeshing"));
	mPerformRemeshingAct->setStatusTip( tr("Perform the current remeshing scheme") );
	mPerformExtrusionAct->setText(tr("Perform Extrusion"));
	mPerformExtrusionAct->setStatusTip( tr("Perform the current extrusion operator on the selected faces") );
	mExtrudeMultipleAct->setText(tr("Extrude Multiple Faces"));
	mExtrudeMultipleAct->setStatusTip( tr("Check this if you want to be able to select multiple faces and then hit CTRL+X to extrude the selected faces") );

	//help menu actions
	mHelpAct->setText(tr("&Online Help"));
	mHelpAct->setStatusTip( tr("Read about TopMod27 and its keys on GitHub") );
	mTopModWebAct->setText(tr("&TopMod27 on the Web"));
	mTopModWebAct->setStatusTip( tr("Go to the page of TopMod27 on GitHub") );
	mMeshModelingWebAct->setText(tr("Topological Mesh Modeling (Texas A&&M)"));
	mMeshModelingWebAct->setStatusTip( tr("Go to the page of the research behind TopMod") );
	mTopMod3DWebAct->setText(tr("TopMod 3D by AMAXIMAL (separate project)"));
	mTopMod3DWebAct->setStatusTip( tr("Go to the page of TopMod 3D on GitHub, a new program inspired by TopMod") );
	mCheckForUpdatesAct->setText(tr("&Check for Updates"));
	mCheckForUpdatesAct->setStatusTip( tr("See the versions of TopMod27 on GitHub") );
	mAboutAct->setText(tr("&About TopMod27"));
	mAboutAct->setStatusTip( tr("About TopMod27") );
	mAboutQtAct->setText(tr("About &Qt"));
	mAboutQtAct->setStatusTip( tr("About Qt") );
	mHideToolBarsAct->setText(tr("Hide All ToolBars"));
	mHideToolBarsAct->setStatusTip( tr("Hide All ToolBars") );
	mShowToolBarsAct->setText(tr("Show All ToolBars"));
	mShowToolBarsAct->setStatusTip( tr("Show All ToolBars") );

	//from createAnimatedHelp
	
	
	//from creatToolbars()
	mEditToolBar->setWindowTitle(tr("Edit"));
	mSelectionMaskToolBar->setWindowTitle(tr("Selection Masks"));
	mPrimitivesToolBar->setWindowTitle(tr("Primitives"));
	mToolsToolBar->setWindowTitle(tr("Tools"));
	mExtrusionToolBar->setWindowTitle(tr("Extrusion Tools"));
	mConicalToolBar->setWindowTitle(tr("Conical Tools"));
	mHighgenusToolBar->setWindowTitle(tr("High Genus Tools"));
	mTexturingToolBar->setWindowTitle(tr("Texturing Tools"));
	mRemeshingToolBar->setWindowTitle(tr("Remeshing Tools"));
	mExperimentalToolBar->setWindowTitle(tr("Experimental Tools"));

	mUndoAct->setStatusTip(tr("Undo the last operation"));
	mRedoAct->setStatusTip(tr("Redo the last operation"));
	mClearUndoListAct->setStatusTip(tr("Clear the Undo List to free up some memory"));
	mPerspViewAct->setStatusTip(tr("Reset Camera Position to default"));
	mZoomInAct->setStatusTip(tr("Zoom in on the Model"));
	mZoomOutAct->setStatusTip(tr("Zoom in on the Model"));
	mSelectMultipleAct->setText(tr("Select Multiple"));
	mSelectMultipleAct->setStatusTip(tr("Select multiple"));
	mSelectSimilarAct->setText(tr("Select Similar"));
	selectEdgesFromFacesAct->setText(tr("Select Edges from Faces"));
	selectEdgesFromVerticesAct->setText(tr("Select Edges from Vertices"));
	selectFacesFromEdgesAct->setText(tr("Select Faces from Edges"));
	selectFacesFromVerticesAct->setText(tr("Select Faces from Vertices"));
	selectVerticesFromEdgesAct->setText(tr("Select Vertices from Edges"));
	selectVerticesFromFacesAct->setText(tr("Select Vertices from Faces"));

}//end retranslateUi
