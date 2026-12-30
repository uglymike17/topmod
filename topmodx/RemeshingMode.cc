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

#include <QtWidgets>

#include "RemeshingMode.hh"

namespace {

// The Remeshing menu, in its order: also that of the toolbar. The view shows the same names.
// The tips say what each of them makes; tests/remeshing_tests.cc counts it. The quick
// command list has the name and the tip, so that the name can be typed.
struct Entry {
	const char *group;                             // the submenu; NULL: in the menu itself
	bool line;                                     // a separator above it
	int scheme;                                    // -1: a mode, not a scheme
	const char *name, *tip;
	QAction *RemeshingMode::*action;
	QWidget *RemeshingMode::*options;
	void (RemeshingMode::*trigger)();
};

const char *const smooth = QT_TRANSLATE_NOOP("RemeshingMode", "Smooth");
const char *const triangles = QT_TRANSLATE_NOOP("RemeshingMode", "Make All Triangles");
const char *const quads = QT_TRANSLATE_NOOP("RemeshingMode", "Make All Quads");
const char *const pentagons = QT_TRANSLATE_NOOP("RemeshingMode", "Make All Pentagons");
const char *const refine = QT_TRANSLATE_NOOP("RemeshingMode", "Refine, Keep Face Type");
const char *const sameEdges = QT_TRANSLATE_NOOP("RemeshingMode", "Same Edges at Every Vertex");
const char *const special = QT_TRANSLATE_NOOP("RemeshingMode", "Special");

#define ENTRY(member) &RemeshingMode::m##member##Action, &RemeshingMode::m##member##Widget, &RemeshingMode::trigger##member

const Entry entries[] = {
	{ NULL, false, MainWindow::Dual, QT_TRANSLATE_NOOP("RemeshingMode", "Dual"),
		QT_TRANSLATE_NOOP("RemeshingMode", "A corner in the middle of each face, and a face around each old corner."),
		ENTRY(Dual) },
	{ smooth, false, MainWindow::CatmullClark, QT_TRANSLATE_NOOP("RemeshingMode", "Catmull-Clark"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Rounds the model. It gets only quads: one at each corner of each face."),
		ENTRY(CatmullClark) },
	{ smooth, false, MainWindow::Loop, QT_TRANSLATE_NOOP("RemeshingMode", "Loop"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Rounds the model. Each face gets a triangle at each corner and keeps its number of sides in the middle."),
		ENTRY(LoopSubdivision) },
	{ smooth, false, MainWindow::DooSabin, QT_TRANSLATE_NOOP("RemeshingMode", "Doo-Sabin"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Rounds the model. The faces get smaller, with a quad at each old edge and a face at each old corner."),
		ENTRY(DooSabin) },
	{ smooth, false, MainWindow::CornerCutting, QT_TRANSLATE_NOOP("RemeshingMode", "Corner Cutting"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Rounds the model, with the faces of Doo-Sabin. A smaller Alpha cuts off more."),
		ENTRY(CornerCutting) },
	{ triangles, false, MainWindow::Root3, QT_TRANSLATE_NOOP("RemeshingMode", "Root-3"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: two across each old edge, between the middles of its two faces."),
		ENTRY(RootThree) },
	{ triangles, false, MainWindow::Triangulate, QT_TRANSLATE_NOOP("RemeshingMode", "Triangulate"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: joins the middle of each face to its corners. Triangles stay as they are."),
		ENTRY(Triangulate) },
	{ triangles, false, MainWindow::DualVertexTrunc, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Vertex Truncation"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: those of Root-3, with the old corners where they were."),
		ENTRY(DualVertexTruncation) },
	{ triangles, false, MainWindow::GlobalStellate, QT_TRANSLATE_NOOP("RemeshingMode", "Stellate"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: joins the middle of every face to its corners."),
		ENTRY(Stellation) },
	{ triangles, false, MainWindow::Star, QT_TRANSLATE_NOOP("RemeshingMode", "Double Stellate"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: Stellate done twice, which makes six for each old edge."),
		ENTRY(DoubleStellation) },
	{ triangles, false, MainWindow::Generic1264, QT_TRANSLATE_NOOP("RemeshingMode", "12.6.4"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: four around a point on each old edge."),
		ENTRY(TwelveSixFour) },
	{ triangles, false, MainWindow::Fractal, QT_TRANSLATE_NOOP("RemeshingMode", "Fractal"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only triangles: one at each corner of each face, and a pyramid on the rest of it."),
		ENTRY(Fractal) },
	{ quads, false, MainWindow::LinearVertexInsertion, QT_TRANSLATE_NOOP("RemeshingMode", "Linear Vertex Insertion"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only quads: one at each corner of each face, as Catmull-Clark, but without rounding."),
		ENTRY(LinearVertex) },
	{ quads, false, MainWindow::ModifiedStellate, QT_TRANSLATE_NOOP("RemeshingMode", "Stellate with Edge Removal"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only quads: one for each old edge, between its ends and the middles of its two faces."),
		ENTRY(StellateEdgeRemoval) },
	{ quads, false, MainWindow::ModifiedDoubleStellate, QT_TRANSLATE_NOOP("RemeshingMode", "Double Stellate (Quads)"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only quads: three for each old edge."),
		ENTRY(DoubleStellateMisc) },
	{ pentagons, false, MainWindow::Pentagonal, QT_TRANSLATE_NOOP("RemeshingMode", "Pentagonalization"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only pentagons: one at each corner of each face."),
		ENTRY(Pentagonalization) },
	{ pentagons, false, MainWindow::CubicPentagonal, QT_TRANSLATE_NOOP("RemeshingMode", "Cubic Pentagonalization"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Only pentagons: those of Pentagonalization, with the model rounded."),
		ENTRY(CubicPentagonalization) },
	{ refine, false, MainWindow::LoopStyle, QT_TRANSLATE_NOOP("RemeshingMode", "Loop Style"),
		QT_TRANSLATE_NOOP("RemeshingMode", "A triangle at each corner of each face. What is left in the middle keeps its number of sides."),
		ENTRY(LoopStyleRemeshing) },
	{ refine, false, MainWindow::DualHexagonPreserving, QT_TRANSLATE_NOOP("RemeshingMode", "Loop Style with Twist"),
		QT_TRANSLATE_NOOP("RemeshingMode", "The faces of Loop Style. Twist turns those in the middle."),
		ENTRY(LoopStyleRemeshingSix) },
	{ refine, true, MainWindow::CheckerBoard, QT_TRANSLATE_NOOP("RemeshingMode", "Checkerboard"),
		QT_TRANSLATE_NOOP("RemeshingMode", "The old faces get smaller and keep their number of sides, with four quads for each old edge around them."),
		ENTRY(Checkerboard) },
	{ refine, false, MainWindow::DualCheckerBoard, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Checkerboard"),
		QT_TRANSLATE_NOOP("RemeshingMode", "The faces of Checkerboard, made on the dual of the model."),
		ENTRY(DualCheckerboard) },
	{ refine, true, MainWindow::PentagonPreserving, QT_TRANSLATE_NOOP("RemeshingMode", "Pentagon Preserving"),
		QT_TRANSLATE_NOOP("RemeshingMode", "A pentagon at each corner of each face. What is left in the middle keeps its number of sides."),
		ENTRY(PentagonPreserving) },
	{ refine, true, MainWindow::Root4, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Loop Style"),
		QT_TRANSLATE_NOOP("RemeshingMode", "A hexagon at each old edge. The old faces keep their number of sides."),
		ENTRY(DualLoopStyleRemeshing) },
	{ refine, false, MainWindow::DualLoop, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Loop"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Rounds the model, with the faces of Dual Loop Style: a hexagon at each old edge."),
		ENTRY(DualLoopSubdivision) },
	{ sameEdges, false, MainWindow::Honeycomb, QT_TRANSLATE_NOOP("RemeshingMode", "Honeycomb"),
		QT_TRANSLATE_NOOP("RemeshingMode", "3 edges at every vertex. A new face at each old corner: a hexagon where 3 edges met. The old faces keep their number of sides."),
		ENTRY(Honeycomb) },
	{ sameEdges, false, MainWindow::VertexTrunc, QT_TRANSLATE_NOOP("RemeshingMode", "Vertex Truncation"),
		QT_TRANSLATE_NOOP("RemeshingMode", "3 edges at every vertex. Cuts off each corner, so the old faces get twice as many sides."),
		ENTRY(VertexTruncation) },
	{ sameEdges, false, MainWindow::DualGeneric1264, QT_TRANSLATE_NOOP("RemeshingMode", "Dual 12.6.4"),
		QT_TRANSLATE_NOOP("RemeshingMode", "3 edges at every vertex. A quad at each old edge, and the old faces get twice as many sides."),
		ENTRY(DualTwelveSixFour) },
	{ sameEdges, true, MainWindow::ModifiedCornerCutting, QT_TRANSLATE_NOOP("RemeshingMode", "Modified Corner Cutting"),
		QT_TRANSLATE_NOOP("RemeshingMode", "4 edges at every vertex. The faces of Doo-Sabin; a larger Thickness cuts off more."),
		ENTRY(ModifiedCornerCutting) },
	{ sameEdges, false, MainWindow::Simplest, QT_TRANSLATE_NOOP("RemeshingMode", "Simplest"),
		QT_TRANSLATE_NOOP("RemeshingMode", "4 edges at every vertex. Cuts off each corner at the middle of its edges; the old faces keep their number of sides."),
		ENTRY(Simplest) },
	{ sameEdges, true, MainWindow::DualPentagonal, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Pentagonalization"),
		QT_TRANSLATE_NOOP("RemeshingMode", "5 edges at every vertex. Two triangles at each old edge; the old faces keep their number of sides."),
		ENTRY(DualPentagonalization) },
	{ special, false, MainWindow::Dome, QT_TRANSLATE_NOOP("RemeshingMode", "Dome"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Raises a dome of quads on each face."),
		ENTRY(Dome) },
	{ special, false, MainWindow::DooSabinBC, QT_TRANSLATE_NOOP("RemeshingMode", "Doo-Sabin BC"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Two quads at each old edge and a face at each old corner; the old faces get twice as many sides."),
		ENTRY(DooSabinBC) },
	{ special, false, MainWindow::DooSabinBCNew, QT_TRANSLATE_NOOP("RemeshingMode", "Doo-Sabin BC New"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Two pentagons at each old edge; the old faces get twice as many sides."),
		ENTRY(DooSabinBCNew) },
	{ special, false, MainWindow::DualPentagonPreserving, QT_TRANSLATE_NOOP("RemeshingMode", "Dual Pentagon Preserving"),
		QT_TRANSLATE_NOOP("RemeshingMode", "A quad and two triangles at each old edge; the old faces keep their number of sides."),
		ENTRY(DualPentagonPreserving) },
	{ special, false, -1, QT_TRANSLATE_NOOP("RemeshingMode", "Subdivide Face"),
		QT_TRANSLATE_NOOP("RemeshingMode", "Divides only the faces that you select, into quads or triangles."),
		ENTRY(SubdivideFace) },
};

#undef ENTRY

// Two boxes for one value of MainWindow, which two operations use
void showTheSame(QDoubleSpinBox *a, QDoubleSpinBox *b) {
	QObject::connect(a, &QDoubleSpinBox::valueChanged, b, &QDoubleSpinBox::setValue);
	QObject::connect(b, &QDoubleSpinBox::valueChanged, a, &QDoubleSpinBox::setValue);
}

} // namespace

/*!
	\ingroup gui
	@{
	
	\class RemeshingMode
	\brief Remeshing Operations GUI elements.
	
	\note 
	
	\see RemeshingMode
*/

/*!
* \brief Constructor
* 
* @param parent the MainWindow widget
* @param sm the shortcut manager class for adding a custom shortcut to each menu action or icon
* @param actionList the master list of actions for use with the CommandCompleter class
* 
*/
RemeshingMode::RemeshingMode(QWidget *parent, QShortcutManager *sm, QWidget *actionList)
		: QWidget(parent)
{		
	setParent(0);
	mParent = parent;
	
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Dual);
	
	//setup stacked widget pages here, 
	setupDual();
	setupThreeConversion();
	setupFourConversion();
	setupFiveConversion();
	setupThreePreservation();
	setupFourPreservation();
	setupFivePreservation();			
	setupSixPreservation();
	setupMiscellaneous();
	
	// The names of 1.1 and before
	sm->takeOver("Remeshing", "remeshing1.2", {
		{ "Catmull Clark", "Catmull-Clark" },
		{ "Loop Subdivision", "Loop" },
		{ "Doo Sabin", "Doo-Sabin" },
		{ "Doo Sabin BC", "Doo-Sabin BC" },
		{ "Doo Sabin BC New", "Doo-Sabin BC New" },
		{ "Loop Style", "Loop Style with Twist" },
		{ "Loop Style Remeshing", "Loop Style" },
		{ "Dual Loop Style", "Dual Loop Style" },
		{ "Dual Loop Style Remeshing", "Dual Loop Style" },
		{ "Dual Loop Subdivision", "Dual Loop" } });
	
	for ( const Entry& e : entries ) {
		QAction *action = this->*e.action = new QAction(tr(e.name), this);
		action->setCheckable(true);
		sm->registerAction(action, "Remeshing", "");
		connect(action, &QAction::triggered, this, e.trigger);
		actionList->addAction(action);
	}
	translateEntries();
}

/*!
* \brief The name of a scheme in the menu, which the view shows too
*/
QString RemeshingMode::nameOf(int scheme){
	// Another number for the same operation
	if ( scheme == MainWindow::HexagonPreserving ) scheme = MainWindow::Root4;
	for ( const Entry& e : entries )
		if ( e.scheme == scheme && scheme >= 0 ) return tr(e.name);
	return QString();
}

void RemeshingMode::translateEntries(){
	for ( const Entry& e : entries ) {
		QAction *action = this->*e.action;
		action->setText(tr(e.name));
		action->setStatusTip(tr(e.tip));
		//: A command and what it makes, such as "Dual: A corner in the middle of each face"
		action->setToolTip(tr("%1: %2").arg(tr(e.name), tr(e.tip)));
		(this->*e.options)->setWindowTitle(tr(e.name));
	}
}

QMenu* RemeshingMode::getMenu(){
	
	mRemeshingMenu = new QMenu(tr("Remeshing"));
	
	for ( const Entry& e : entries ) {
		QMenu *menu = mRemeshingMenu;
		if ( e.group ) {
			if ( mGroupMenus.isEmpty() || mGroupMenus.last().second != e.group )
				mGroupMenus << qMakePair(mRemeshingMenu->addMenu(tr(e.group)), e.group);
			menu = mGroupMenus.last().first;
		}
		if ( e.line ) menu->addSeparator();
		menu->addAction(this->*e.action);
	}
	
	return mRemeshingMenu;
}

void RemeshingMode::addActions(QActionGroup *actionGroup, QToolBar *toolBar, QStackedWidget *stackedWidget){
	
	for ( const Entry& e : entries ) {
		actionGroup->addAction(this->*e.action);
		toolBar->addAction(this->*e.action);
		stackedWidget->addWidget(this->*e.options);
	}
}

QDoubleSpinBox *RemeshingMode::createDoubleSpinBox(QGridLayout *layout, QLabel *label, QString s, double low, double high, double step, double value, double decimals, int row, int col){
	// label = new QLabel(s,this);
	label->setText(s);
	QDoubleSpinBox *spinbox = new QDoubleSpinBox(this);
	spinbox->setAccelerated(true);
	spinbox->setRange(low, high);
	spinbox->setSingleStep(step);
	spinbox->setValue(value);
	spinbox->setDecimals(decimals);
	spinbox->setMaximumSize(75,25);
	layout->addWidget(label,row,col);
  layout->addWidget(spinbox,row,col+1);

	return spinbox;
}

void RemeshingMode::setupDual(){
	
	mDualWidget = new QWidget;
	mDualLayout = new QGridLayout;
	mDualLayout->setVerticalSpacing(1);
	mDualLayout->setHorizontalSpacing(1);
	
	dualFasterCheckBox = new QCheckBox(tr("Use Faster Method"));					
	connectCheckState(dualFasterCheckBox, ((MainWindow*)mParent), &MainWindow::toggleAccurateDualFlag);
	mDualLayout->addWidget(dualFasterCheckBox,0,0);
	//create crust button
	dualCreateButton = new QPushButton(tr("Create Dual"), this);
	connect(dualCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualLayout->addWidget(dualCreateButton,1,0,1,2);	
	
	mDualLayout->setRowStretch(2,1);
	mDualLayout->setColumnStretch(2,1);
	mDualWidget->setLayout(mDualLayout);
}

void RemeshingMode::triggerDual(){

	((MainWindow*)mParent)->setToolOptions(mDualWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Dual);
}

void RemeshingMode::setupThreeConversion(){

	mRootThreeWidget = new QWidget;
	mTriangulateWidget = new QWidget;
	mDualVertexTruncationWidget = new QWidget;
	mStellationWidget = new QWidget;
	mDoubleStellationWidget = new QWidget;
	mTwelveSixFourWidget = new QWidget;
	mHoneycombWidget = new QWidget;
	mVertexTruncationWidget = new QWidget;
	mDualTwelveSixFourWidget = new QWidget;

	//create the panels for each of these three conversion schemes
	
	//root 3
	mRootThreeLayout = new QGridLayout;
	mRootThreeLayout->setVerticalSpacing(1);
	mRootThreeLayout->setHorizontalSpacing(1);
	// mRootThreeLayout->setMargin(0);
	rootThreeCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(rootThreeCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mRootThreeLayout->addWidget(rootThreeCreateButton,0,0);

	mRootThreeLayout->setRowStretch(1,1);
	mRootThreeLayout->setColumnStretch(1,1);
	mRootThreeWidget->setLayout(mRootThreeLayout);

	//triangulate
	mTriangulateLayout = new QGridLayout;
	mTriangulateLayout->setVerticalSpacing(1);
	mTriangulateLayout->setHorizontalSpacing(1);
	triangulateCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(triangulateCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mTriangulateLayout->addWidget(triangulateCreateButton,0,0);

	mTriangulateLayout->setRowStretch(1,1);
	mTriangulateLayout->setColumnStretch(1,1);
	mTriangulateWidget->setLayout(mTriangulateLayout);
	
	//dual vertex truncation
	mDualVertexTruncationLayout = new QGridLayout;
	mDualVertexTruncationLayout->setVerticalSpacing(1);
	mDualVertexTruncationLayout->setHorizontalSpacing(1);
	// mDualVertexTruncationLayout->setMargin(0);
	dualVertexTruncationButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualVertexTruncationButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualVertexTruncationLayout->addWidget(dualVertexTruncationButton,0,0);

	mDualVertexTruncationLayout->setRowStretch(1,1);
	mDualVertexTruncationLayout->setColumnStretch(1,1);
	mDualVertexTruncationWidget->setLayout(mDualVertexTruncationLayout);

	//stellation
	mStellationLayout = new QGridLayout;
	mStellationLayout->setVerticalSpacing(1);
	mStellationLayout->setHorizontalSpacing(1);
	// mStellationLayout->setMargin(0);
	stellationButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(stellationButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mStellationLayout->addWidget(stellationButton,0,0);

	mStellationLayout->setRowStretch(1,1);
	mStellationLayout->setColumnStretch(1,1);
	mStellationWidget->setLayout(mStellationLayout);

	//double stellate
	mDoubleStellationLayout = new QGridLayout;
	mDoubleStellationLayout->setVerticalSpacing(1);
	mDoubleStellationLayout->setHorizontalSpacing(1);
	// mDoubleStellationLayout->setMargin(0);
	//scale factor
	starLabel = new QLabel(this);
	starSpinBox = createDoubleSpinBox(mDoubleStellationLayout, starLabel, tr("Offset:"), 0.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(starSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeStarOffset(double)) );	
	//create button
	starButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(starButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDoubleStellationLayout->addWidget(starButton,1,0,1,2);

	mDoubleStellationLayout->setRowStretch(2,1);
	mDoubleStellationLayout->setColumnStretch(2,1);
	mDoubleStellationWidget->setLayout(mDoubleStellationLayout);
	
	//12.6.4
	mTwelveSixFourLayout = new QGridLayout;
	mTwelveSixFourLayout->setVerticalSpacing(1);
	mTwelveSixFourLayout->setHorizontalSpacing(1);
	// mTwelveSixFourLayout->setMargin(0);
	twelveSixFourLabel = new QLabel(this);
	twelveSixFourSpinBox = createDoubleSpinBox(mTwelveSixFourLayout, twelveSixFourLabel, tr("Offset:"), 0.0, 1.0, 0.01, 0.7, 3, 0,0);
	connect(twelveSixFourSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDual1264Scale(double)) );	
	//create button
	twelveSixFourButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(twelveSixFourButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mTwelveSixFourLayout->addWidget(twelveSixFourButton,1,0,1,2);

	mTwelveSixFourLayout->setRowStretch(2,1);
	mTwelveSixFourLayout->setColumnStretch(2,1);
	mTwelveSixFourWidget->setLayout(mTwelveSixFourLayout);
	
	//honeycomb
	mHoneycombLayout = new QGridLayout;
	mHoneycombLayout->setVerticalSpacing(1);
	mHoneycombLayout->setHorizontalSpacing(1);
	
	// mHoneycombLayout->setMargin(0);
	honeycombButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(honeycombButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mHoneycombLayout->addWidget(honeycombButton,0,0);

	mHoneycombLayout->setRowStretch(1,1);
	mHoneycombLayout->setColumnStretch(2,1);
	mHoneycombWidget->setLayout(mHoneycombLayout);
	
	//vertexTruncation
	mVertexTruncationLayout = new QGridLayout;
	mVertexTruncationLayout->setVerticalSpacing(1);
	mVertexTruncationLayout->setHorizontalSpacing(1);
	// mVertexTruncationLayout->setMargin(0);
	//scale factor
	vertexTruncationLabel = new QLabel(this);
	vertexTruncationSpinBox = createDoubleSpinBox(mVertexTruncationLayout, vertexTruncationLabel, tr("Offset:"), 0.0, 0.5, 0.01, 0.25, 3, 0,0);
	connect(vertexTruncationSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeVertexCuttingOffset(double)) );	
	vertexTruncationButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(vertexTruncationButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mVertexTruncationLayout->addWidget(vertexTruncationButton,1,0);
	mVertexTruncationLayout->setRowStretch(4,1);
	mVertexTruncationLayout->setColumnStretch(2,1);
	mVertexTruncationWidget->setLayout(mVertexTruncationLayout);
		
	//dual 12.6.4
	mDualTwelveSixFourLayout = new QGridLayout;
	mDualTwelveSixFourLayout->setVerticalSpacing(1);
	mDualTwelveSixFourLayout->setHorizontalSpacing(1);
	// mDualTwelveSixFourLayout->setMargin(0);
	//scale factor
	dualTwelveSixFourLabel = new QLabel(this);
	dualTwelveSixFourSpinBox = createDoubleSpinBox(mDualTwelveSixFourLayout, dualTwelveSixFourLabel, tr("Offset:"), 0.0, 1.0, 0.01, 0.7, 3, 0,0);
	connect(dualTwelveSixFourSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDual1264Scale(double)) );	
	showTheSame(twelveSixFourSpinBox, dualTwelveSixFourSpinBox);
	//create button
	dualTwelveSixFourButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualTwelveSixFourButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualTwelveSixFourLayout->addWidget(dualTwelveSixFourButton,1,0,1,2);
	mDualTwelveSixFourLayout->setRowStretch(2,1);
	mDualTwelveSixFourLayout->setColumnStretch(2,1);
	mDualTwelveSixFourWidget->setLayout(mDualTwelveSixFourLayout);
}

void RemeshingMode::triggerRootThree(){

	((MainWindow*)mParent)->setToolOptions(mRootThreeWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Root3);
}

void RemeshingMode::triggerTriangulate(){

	((MainWindow*)mParent)->setToolOptions(mTriangulateWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Triangulate);
}

void RemeshingMode::triggerDualVertexTruncation(){

	((MainWindow*)mParent)->setToolOptions(mDualVertexTruncationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualVertexTrunc);
}

void RemeshingMode::triggerStellation(){

	((MainWindow*)mParent)->setToolOptions(mStellationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::GlobalStellate);
}

void RemeshingMode::triggerDoubleStellation(){

	((MainWindow*)mParent)->setToolOptions(mDoubleStellationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Star);
}

void RemeshingMode::triggerTwelveSixFour(){

	((MainWindow*)mParent)->setToolOptions(mTwelveSixFourWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Generic1264);
}

void RemeshingMode::triggerHoneycomb(){

	((MainWindow*)mParent)->setToolOptions(mHoneycombWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Honeycomb);
}

void RemeshingMode::triggerVertexTruncation(){

	((MainWindow*)mParent)->setToolOptions(mVertexTruncationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::VertexTrunc);
}

void RemeshingMode::triggerDualTwelveSixFour(){

	((MainWindow*)mParent)->setToolOptions(mDualTwelveSixFourWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualGeneric1264);
}

void RemeshingMode::setupFourConversion(){
	
  mLinearVertexWidget = new QWidget;
  mCatmullClarkWidget = new QWidget;
  mStellateEdgeRemovalWidget = new QWidget;
  mDooSabinWidget = new QWidget;
	mCornerCuttingWidget = new QWidget;
	mModifiedCornerCuttingWidget = new QWidget;
  mSimplestWidget = new QWidget;

	//linear vertex insertion
	mLinearVertexLayout = new QGridLayout;
	mLinearVertexLayout->setVerticalSpacing(1);
	mLinearVertexLayout->setHorizontalSpacing(1);
	// mLinearVertexLayout->setMargin(0);
	linearVertexCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(linearVertexCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mLinearVertexLayout->addWidget(linearVertexCreateButton,0,0);
	mLinearVertexLayout->setRowStretch(1,1);
	mLinearVertexLayout->setColumnStretch(2,1);
	mLinearVertexWidget->setLayout(mLinearVertexLayout);

	//catmull clark
	mCatmullClarkLayout = new QGridLayout;
	mCatmullClarkLayout->setVerticalSpacing(1);
	mCatmullClarkLayout->setHorizontalSpacing(1);
	// mCatmullClarkLayout->setMargin(0);
	catmullClarkCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(catmullClarkCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mCatmullClarkLayout->addWidget(catmullClarkCreateButton,0,0);
	mCatmullClarkLayout->setRowStretch(1,1);
	mCatmullClarkLayout->setColumnStretch(2,1);
	mCatmullClarkWidget->setLayout(mCatmullClarkLayout);
	
	//stellate with edge removal
	mStellateEdgeRemovalLayout = new QGridLayout;
	mStellateEdgeRemovalLayout->setVerticalSpacing(1);
	mStellateEdgeRemovalLayout->setHorizontalSpacing(1);
	// mStellateEdgeRemovalLayout->setMargin(0);
	stellateEdgeRemovalCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(stellateEdgeRemovalCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mStellateEdgeRemovalLayout->addWidget(stellateEdgeRemovalCreateButton,0,0);
	mStellateEdgeRemovalLayout->setRowStretch(1,1);
	mStellateEdgeRemovalLayout->setColumnStretch(2,1);
	mStellateEdgeRemovalWidget->setLayout(mStellateEdgeRemovalLayout);
	
	//doo sabin
	mDooSabinLayout = new QGridLayout;
	mDooSabinLayout->setVerticalSpacing(1);
	mDooSabinLayout->setHorizontalSpacing(1);
	// mDooSabinLayout->setMargin(0);
	dooSabinCheckBox = new QCheckBox(tr("Check for multiple edges"));
	mDooSabinLayout->addWidget(dooSabinCheckBox,0,0);
	//connect the checkbox
	connectCheckState(dooSabinCheckBox, ((MainWindow*)mParent), &MainWindow::toggleDooSabinEdgeFlag);
	dooSabinCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dooSabinCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDooSabinLayout->addWidget(dooSabinCreateButton,1,0);
	mDooSabinLayout->setRowStretch(1,1);
	mDooSabinLayout->setColumnStretch(2,1);
	mDooSabinWidget->setLayout(mDooSabinLayout);
	
	//corner cutting
	mCornerCuttingLayout = new QGridLayout;
	mCornerCuttingLayout->setVerticalSpacing(1);
	mCornerCuttingLayout->setHorizontalSpacing(1);
	// mCornerCuttingLayout->setMargin(0);
	cornerCuttingAlphaLabel = new QLabel(this);
	cornerCuttingAlphaSpinBox = createDoubleSpinBox(mCornerCuttingLayout, cornerCuttingAlphaLabel, tr("Alpha:"), 0.333, .999, 0.01, 0.5625, 3, 0,0);
	connect(cornerCuttingAlphaSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeCornerCuttingAlpha(double)) );
	cornerCuttingCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(cornerCuttingCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mCornerCuttingLayout->addWidget(cornerCuttingCreateButton,1,0,1,2);
	mCornerCuttingLayout->setRowStretch(2,1);
	mCornerCuttingLayout->setColumnStretch(2,1);
	mCornerCuttingWidget->setLayout(mCornerCuttingLayout);

	//modified corner cutting
	mModifiedCornerCuttingLayout = new QGridLayout;
	mModifiedCornerCuttingLayout->setVerticalSpacing(1);
	mModifiedCornerCuttingLayout->setHorizontalSpacing(1);
	// mCornerCuttingLayout->setMargin(0);
	//offset spinbox
	modifiedCornerCuttingLabel = new QLabel(this);
	modifiedCornerCuttingSpinBox = createDoubleSpinBox(mModifiedCornerCuttingLayout, modifiedCornerCuttingLabel, tr("Thickness:"), 0.0, 1.0, 0.01, 0.25, 3, 0,0);
	connect(modifiedCornerCuttingSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeModifiedCornerCuttingThickness(double)) );
	modifiedCornerCuttingCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(modifiedCornerCuttingCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mModifiedCornerCuttingLayout->addWidget(modifiedCornerCuttingCreateButton,1,0,1,2);
	mModifiedCornerCuttingLayout->setRowStretch(2,1);
	mModifiedCornerCuttingLayout->setColumnStretch(2,1);
	mModifiedCornerCuttingWidget->setLayout(mModifiedCornerCuttingLayout);
	
	//simplest
	mSimplestLayout = new QGridLayout;
	mSimplestLayout->setVerticalSpacing(1);
	mSimplestLayout->setHorizontalSpacing(1);
	// mSimplestLayout->setMargin(0);
	simplestCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(simplestCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mSimplestLayout->addWidget(simplestCreateButton,0,0);

	mSimplestLayout->setRowStretch(1,1);
	mSimplestLayout->setColumnStretch(2,1);
	mSimplestWidget->setLayout(mSimplestLayout);	
}

void RemeshingMode::triggerLinearVertex(){

	((MainWindow*)mParent)->setToolOptions(mLinearVertexWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::LinearVertexInsertion);
}

void RemeshingMode::triggerCatmullClark(){

	((MainWindow*)mParent)->setToolOptions(mCatmullClarkWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::CatmullClark);
}

void RemeshingMode::triggerStellateEdgeRemoval(){

	((MainWindow*)mParent)->setToolOptions(mStellateEdgeRemovalWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::ModifiedStellate);
}

void RemeshingMode::triggerDooSabin(){

	((MainWindow*)mParent)->setToolOptions(mDooSabinWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DooSabin);
}

void RemeshingMode::triggerCornerCutting(){

	((MainWindow*)mParent)->setToolOptions(mCornerCuttingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::CornerCutting);
}

void RemeshingMode::triggerModifiedCornerCutting(){

	((MainWindow*)mParent)->setToolOptions(mModifiedCornerCuttingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::ModifiedCornerCutting);
}

void RemeshingMode::triggerSimplest(){

	((MainWindow*)mParent)->setToolOptions(mSimplestWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Simplest);
}

void RemeshingMode::setupFiveConversion(){
	
	//create the stacked widget and all child widget pages
  mPentagonalizationWidget = new QWidget;
  mCubicPentagonalizationWidget = new QWidget;
  mDualPentagonalizationWidget = new QWidget;

	//pentagonalization
	mPentagonalizationLayout = new QGridLayout;
	mPentagonalizationLayout->setVerticalSpacing(1);
	mPentagonalizationLayout->setHorizontalSpacing(1);
	// mPentagonalizationLayout->setMargin(0);
	//offset spinbox
	pentagonalizationLabel = new QLabel(this);
	pentagonalizationSpinBox = createDoubleSpinBox(mPentagonalizationLayout, pentagonalizationLabel, tr("Offset:"), 0.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(pentagonalizationSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changePentagonalOffset(double)) );
	//button
	pentagonalizationCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(pentagonalizationCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mPentagonalizationLayout->addWidget(pentagonalizationCreateButton,1,0,1,2);
	mPentagonalizationLayout->setRowStretch(2,1);
	mPentagonalizationLayout->setColumnStretch(2,1);
	mPentagonalizationWidget->setLayout(mPentagonalizationLayout);

	//cubic Pentagonalization
	mCubicPentagonalizationLayout = new QGridLayout;
	mCubicPentagonalizationLayout->setVerticalSpacing(1);
	mCubicPentagonalizationLayout->setHorizontalSpacing(1);
	// mCubicPentagonalizationLayout->setMargin(0);
	//offset spinbox
	cubicPentagonalizationLabel = new QLabel(this);
	cubicPentagonalizationSpinBox = createDoubleSpinBox(mCubicPentagonalizationLayout, cubicPentagonalizationLabel, tr("Offset:"), 0.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(cubicPentagonalizationSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changePentagonalOffset(double)) );
	cubicPentagonalizationCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(cubicPentagonalizationCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mCubicPentagonalizationLayout->addWidget(cubicPentagonalizationCreateButton,1,0,1,2);
	mCubicPentagonalizationLayout->setRowStretch(2,1);
	mCubicPentagonalizationLayout->setColumnStretch(2,1);
	mCubicPentagonalizationWidget->setLayout(mCubicPentagonalizationLayout);
	
	//dual pentagonalization
	mDualPentagonalizationLayout = new QGridLayout;
	mDualPentagonalizationLayout->setVerticalSpacing(1);
	mDualPentagonalizationLayout->setHorizontalSpacing(1);
	// mDualPentagonalizationLayout->setMargin(0);
	dualPentagonalizationCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualPentagonalizationCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualPentagonalizationLayout->addWidget(dualPentagonalizationCreateButton,0,0);
	mDualPentagonalizationLayout->setRowStretch(1,1);
	mDualPentagonalizationLayout->setColumnStretch(2,1);
	mDualPentagonalizationWidget->setLayout(mDualPentagonalizationLayout);
}

void RemeshingMode::triggerPentagonalization(){

	((MainWindow*)mParent)->setToolOptions(mPentagonalizationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Pentagonal);
}

void RemeshingMode::triggerCubicPentagonalization(){

	((MainWindow*)mParent)->setToolOptions(mCubicPentagonalizationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::CubicPentagonal);
}

void RemeshingMode::triggerDualPentagonalization(){

	((MainWindow*)mParent)->setToolOptions(mDualPentagonalizationWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualPentagonal);
}

void RemeshingMode::setupThreePreservation(){
	
	//create the stacked widget and all child widget pages
  mLoopStyleRemeshingWidget = new QWidget;
  mLoopSubdivisionWidget = new QWidget;
  mDualLoopStyleRemeshingWidget = new QWidget;
  mDualLoopSubdivisionWidget = new QWidget;

	//loop-style remeshing
	mLoopStyleRemeshingLayout = new QGridLayout;
	mLoopStyleRemeshingLayout->setVerticalSpacing(1);
	mLoopStyleRemeshingLayout->setHorizontalSpacing(1);
	// mLoopStyleRemeshingLayout->setMargin(0);
	//offset spinbox
	loopStyleRemeshingLabel = new QLabel(this);
	loopStyleRemeshingSpinBox = createDoubleSpinBox(mLoopStyleRemeshingLayout, loopStyleRemeshingLabel, tr("Length:"), 0.0, 1.0, 0.01, 1.0, 3, 0,0);
	connect(loopStyleRemeshingSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeLoopStyleSubdivisionLength(double)) );
	loopStyleRemeshingButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(loopStyleRemeshingButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mLoopStyleRemeshingLayout->addWidget(loopStyleRemeshingButton,1,0,1,2);
	mLoopStyleRemeshingLayout->setRowStretch(4,1);
	mLoopStyleRemeshingLayout->setColumnStretch(2,1);
	mLoopStyleRemeshingWidget->setLayout(mLoopStyleRemeshingLayout);

	//loop subdivision
	mLoopSubdivisionLayout = new QGridLayout;
	mLoopSubdivisionLayout->setVerticalSpacing(1);
	mLoopSubdivisionLayout->setHorizontalSpacing(1);
	// mLoopSubdivisionLayout->setMargin(0);
	loopSubdivisionCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(loopSubdivisionCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mLoopSubdivisionLayout->addWidget(loopSubdivisionCreateButton,0,0);
	mLoopSubdivisionLayout->setRowStretch(1,1);
	mLoopSubdivisionLayout->setColumnStretch(2,1);
	mLoopSubdivisionWidget->setLayout(mLoopSubdivisionLayout);
	
	//dual of loop-style remeshing
	mDualLoopStyleRemeshingLayout = new QGridLayout;
	mDualLoopStyleRemeshingLayout->setVerticalSpacing(1);
	mDualLoopStyleRemeshingLayout->setHorizontalSpacing(1);
	// mDualLoopStyleRemeshingLayout->setMargin(0);
	dualLoopStyleRemeshingTwistLabel = new QLabel(this);
	dualLoopStyleRemeshingTwistSpinBox = createDoubleSpinBox(mDualLoopStyleRemeshingLayout, dualLoopStyleRemeshingTwistLabel, tr("Twist:"), 0.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(dualLoopStyleRemeshingTwistSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeRoot4Twist(double)) );	
	dualLoopStyleRemeshingWeightLabel = new QLabel(this);
	dualLoopStyleRemeshingWeightSpinBox = createDoubleSpinBox(mDualLoopStyleRemeshingLayout, dualLoopStyleRemeshingWeightLabel, tr("Weight:"), 0.0, 1.0, 0.01, 0.0, 3, 1,0);
	connect(dualLoopStyleRemeshingWeightSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeRoot4Weight(double)) );
	dualLoopStyleRemeshingButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualLoopStyleRemeshingButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );					
	mDualLoopStyleRemeshingLayout->addWidget(dualLoopStyleRemeshingButton,2,0,1,2);
	mDualLoopStyleRemeshingLayout->setRowStretch(3,1);
	mDualLoopStyleRemeshingLayout->setColumnStretch(2,1);
	mDualLoopStyleRemeshingWidget->setLayout(mDualLoopStyleRemeshingLayout);
	
	//dual of loop subdivision
	mDualLoopSubdivisionLayout = new QGridLayout;
	mDualLoopSubdivisionLayout->setVerticalSpacing(1);
	mDualLoopSubdivisionLayout->setHorizontalSpacing(1);
	// mDualLoopSubdivisionLayout->setMargin(0);
	dualLoopSubdivisionCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualLoopSubdivisionCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualLoopSubdivisionLayout->addWidget(dualLoopSubdivisionCreateButton,0,0);
	mDualLoopSubdivisionLayout->setRowStretch(1,1);
	mDualLoopSubdivisionLayout->setColumnStretch(1,1);
	mDualLoopSubdivisionWidget->setLayout(mDualLoopSubdivisionLayout);

}

void RemeshingMode::triggerLoopStyleRemeshing(){

	((MainWindow*)mParent)->setToolOptions(mLoopStyleRemeshingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::LoopStyle);
}

void RemeshingMode::triggerLoopSubdivision(){

	((MainWindow*)mParent)->setToolOptions(mLoopSubdivisionWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Loop);
}

void RemeshingMode::triggerDualLoopStyleRemeshing(){

	((MainWindow*)mParent)->setToolOptions(mDualLoopStyleRemeshingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Root4);
}

void RemeshingMode::triggerDualLoopSubdivision(){

	((MainWindow*)mParent)->setToolOptions(mDualLoopSubdivisionWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualLoop);
}

void RemeshingMode::setupFourPreservation(){
	
  mCheckerboardWidget = new QWidget;
  mDualCheckerboardWidget = new QWidget;

	//checkerboard
	mCheckerboardLayout = new QGridLayout;
	mCheckerboardLayout->setVerticalSpacing(1);
	mCheckerboardLayout->setHorizontalSpacing(1);
	// mCheckerboardLayout->setMargin(0);
	checkerboardCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(checkerboardCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mCheckerboardLayout->addWidget(checkerboardCreateButton,0,0);
	mCheckerboardLayout->setRowStretch(1,1);
	mCheckerboardLayout->setColumnStretch(1,1);
	mCheckerboardWidget->setLayout(mCheckerboardLayout);
	
	//dual of checkerboard remeshing
	mDualCheckerboardLayout = new QGridLayout;
	mDualCheckerboardLayout->setVerticalSpacing(1);
	mDualCheckerboardLayout->setHorizontalSpacing(1);
	// mDualCheckerboardLayout->setMargin(0);
	dualCheckerboardCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualCheckerboardCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualCheckerboardLayout->addWidget(dualCheckerboardCreateButton,0,0);
	mDualCheckerboardLayout->setRowStretch(1,1);
	mDualCheckerboardLayout->setColumnStretch(2,1);
	mDualCheckerboardWidget->setLayout(mDualCheckerboardLayout);
}

void RemeshingMode::triggerCheckerboard(){

	((MainWindow*)mParent)->setToolOptions(mCheckerboardWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::CheckerBoard);
}

void RemeshingMode::triggerDualCheckerboard(){

	((MainWindow*)mParent)->setToolOptions(mDualCheckerboardWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualCheckerBoard);
}

void RemeshingMode::setupFivePreservation(){

	//create the stacked widget and all child widget pages
  mPentagonPreservingWidget = new QWidget;
  mDualPentagonPreservingWidget = new QWidget;

	//Pentagon Preserving
	mPentagonPreservingLayout = new QGridLayout;
	mPentagonPreservingLayout->setVerticalSpacing(1);
	mPentagonPreservingLayout->setHorizontalSpacing(1);
	// mPentagonPreservingLayout->setMargin(0);
	pentagonPreservingLabel = new QLabel(this);
	pentagonPreservingSpinBox = createDoubleSpinBox(mPentagonPreservingLayout, pentagonPreservingLabel, tr("Scale Factor:"), 0.0, 1.0, 0.01, 0.75, 3, 0,0);
	connect(pentagonPreservingSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changePentagonalScaleFactor(double)) );	
	pentagonPreservingButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(pentagonPreservingButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mPentagonPreservingLayout->addWidget(pentagonPreservingButton,1,0,1,2);
	mPentagonPreservingLayout->setRowStretch(2,1);
	mPentagonPreservingLayout->setColumnStretch(2,1);
	mPentagonPreservingWidget->setLayout(mPentagonPreservingLayout);

	//dual of Pentagon Preserving
	mDualPentagonPreservingLayout = new QGridLayout;
	mDualPentagonPreservingLayout->setVerticalSpacing(1);
	mDualPentagonPreservingLayout->setHorizontalSpacing(1);
	// mDualPentagonPreservingLayout->setMargin(0);
	dualPentagonPreservingCreateButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dualPentagonPreservingCreateButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDualPentagonPreservingLayout->addWidget(dualPentagonPreservingCreateButton,0,0);
	mDualPentagonPreservingLayout->setRowStretch(1,1);
	mDualPentagonPreservingLayout->setColumnStretch(2,1);
	mDualPentagonPreservingWidget->setLayout(mDualPentagonPreservingLayout);
}

void RemeshingMode::triggerPentagonPreserving(){

	((MainWindow*)mParent)->setToolOptions(mPentagonPreservingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::PentagonPreserving);
}

void RemeshingMode::triggerDualPentagonPreserving(){

	((MainWindow*)mParent)->setToolOptions(mDualPentagonPreservingWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualPentagonPreserving);
}

void RemeshingMode::setupSixPreservation(){
	
  mLoopStyleRemeshingSixWidget = new QWidget;

	//loop-style remeshing
	mLoopStyleRemeshingSixLayout = new QGridLayout;
	mLoopStyleRemeshingSixLayout->setVerticalSpacing(1);
	mLoopStyleRemeshingSixLayout->setHorizontalSpacing(1);
	// mLoopStyleRemeshingSixLayout->setMargin(0);
	loopStyleRemeshingSixTwistLabel = new QLabel(this);
	loopStyleRemeshingSixTwistSpinBox = createDoubleSpinBox(mLoopStyleRemeshingSixLayout, loopStyleRemeshingSixTwistLabel, tr("Twist:"), 0.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(loopStyleRemeshingSixTwistSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeRoot4Twist(double)) );
	loopStyleRemeshingSixWeightLabel = new QLabel(this);
	loopStyleRemeshingSixWeightSpinBox = createDoubleSpinBox(mLoopStyleRemeshingSixLayout, loopStyleRemeshingSixWeightLabel, tr("Weight:"), 0.0, 1.0, 0.01, 0.0, 3, 1,0);
	connect(loopStyleRemeshingSixWeightSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeRoot4Weight(double)) );
	showTheSame(dualLoopStyleRemeshingTwistSpinBox, loopStyleRemeshingSixTwistSpinBox);
	showTheSame(dualLoopStyleRemeshingWeightSpinBox, loopStyleRemeshingSixWeightSpinBox);
	loopStyleRemeshingSixButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(loopStyleRemeshingSixButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mLoopStyleRemeshingSixLayout->addWidget(loopStyleRemeshingSixButton,2,0,1,2);
	mLoopStyleRemeshingSixLayout->setRowStretch(3,1);
	mLoopStyleRemeshingSixLayout->setColumnStretch(2,1);
	mLoopStyleRemeshingSixWidget->setLayout(mLoopStyleRemeshingSixLayout);
}

void RemeshingMode::triggerLoopStyleRemeshingSix(){
	((MainWindow*)mParent)->setToolOptions(mLoopStyleRemeshingSixWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DualHexagonPreserving);
}

void RemeshingMode::setupMiscellaneous(){
	
  mFractalWidget = new QWidget;
  mDoubleStellateMiscWidget = new QWidget;
  mDooSabinBCWidget = new QWidget;
  mDooSabinBCNewWidget = new QWidget;
  mDomeWidget = new QWidget;
  mSubdivideFaceWidget = new QWidget;

	//Fractal
	mFractalLayout = new QGridLayout;
	mFractalLayout->setVerticalSpacing(1);
	mFractalLayout->setHorizontalSpacing(1);
	// mFractalLayout->setMargin(0);
	fractalMultiplierLabel = new QLabel(this);
	fractalMultiplierSpinBox = createDoubleSpinBox(mFractalLayout, fractalMultiplierLabel, tr("Multiplier:"), 0.0, 2.0, 0.01, 1.0, 3, 0,0);
	connect(fractalMultiplierSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeFractalOffset(double)) );	
	fractalButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(fractalButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mFractalLayout->addWidget(fractalButton,1,0,1,2);
	mFractalLayout->setRowStretch(2,1);
	mFractalLayout->setColumnStretch(2,1);
	mFractalWidget->setLayout(mFractalLayout);
	
	//double stellate with Edge Removal
	mDoubleStellateMiscLayout = new QGridLayout;
	mDoubleStellateMiscLayout->setVerticalSpacing(1);
	mDoubleStellateMiscLayout->setHorizontalSpacing(1);
	// mDoubleStellateMiscLayout->setMargin(0);
	doubleStellateMiscHeightLabel = new QLabel(this);
	doubleStellateMiscHeightSpinBox = createDoubleSpinBox(mDoubleStellateMiscLayout, doubleStellateMiscHeightLabel, tr("Height:"), -1.0, 1.0, 0.01, 0.0, 3, 0,0);
	connect(doubleStellateMiscHeightSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeSubStellateAmount(double)) );	
	doubleStellateMiscCurveLabel = new QLabel(this);
	doubleStellateMiscCurveSpinBox = createDoubleSpinBox(mDoubleStellateMiscLayout, doubleStellateMiscCurveLabel, tr("Curve:"), -1.0, 1.0, 0.01, 0.0, 3, 1,0);
	connect(doubleStellateMiscCurveSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeSubStellateCurve(double)) );	
	doubleStellateMiscButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(doubleStellateMiscButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDoubleStellateMiscLayout->addWidget(doubleStellateMiscButton,2,0,1,2);
	mDoubleStellateMiscLayout->setRowStretch(3,1);
	mDoubleStellateMiscLayout->setColumnStretch(2,1);
	mDoubleStellateMiscWidget->setLayout(mDoubleStellateMiscLayout);
	
	//doo sabin bc
	mDooSabinBCLayout = new QGridLayout;
	mDooSabinBCLayout->setVerticalSpacing(1);
	mDooSabinBCLayout->setHorizontalSpacing(1);
	// mDooSabinBCLayout->setMargin(0);
	dooSabinBCButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dooSabinBCButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDooSabinBCLayout->addWidget(dooSabinBCButton,0,0);
	mDooSabinBCLayout->setRowStretch(1,1);
	mDooSabinBCLayout->setColumnStretch(1,1);
	mDooSabinBCWidget->setLayout(mDooSabinBCLayout);
	
	//doo sabin bc new
	mDooSabinBCNewLayout = new QGridLayout;
	mDooSabinBCNewLayout->setVerticalSpacing(1);
	mDooSabinBCNewLayout->setHorizontalSpacing(1);
	// mDooSabinBCNewLayout->setMargin(0);
	dooSabinBCNewScaleLabel = new QLabel(this);
	dooSabinBCNewScaleSpinBox = createDoubleSpinBox(mDooSabinBCNewLayout, dooSabinBCNewScaleLabel, tr("Scale:"), 0.0, 2.0, 0.01, 1.0, 3, 0,0);
	connect(dooSabinBCNewScaleSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDooSabinBCnewScale(double)) );	
	dooSabinBCNewLengthLabel = new QLabel(this);
	dooSabinBCNewLengthSpinBox = createDoubleSpinBox(mDooSabinBCNewLayout, dooSabinBCNewLengthLabel, tr("Length:"), 0.0, 1.0, 0.01, 1.0, 3, 1,0);
	connect(dooSabinBCNewLengthSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDooSabinBCnewLength(double)) );	
	dooSabinBCNewButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(dooSabinBCNewButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDooSabinBCNewLayout->addWidget(dooSabinBCNewButton,2,0);
	mDooSabinBCNewLayout->setRowStretch(3,1);
	mDooSabinBCNewLayout->setColumnStretch(2,1);
	mDooSabinBCNewWidget->setLayout(mDooSabinBCNewLayout);
	
	//dome
	mDomeLayout = new QGridLayout;
	mDomeLayout->setVerticalSpacing(1);
	mDomeLayout->setHorizontalSpacing(1);
	// mDomeLayout->setMargin(0);
	domeHeightLabel = new QLabel(this);
	domeHeightSpinBox = createDoubleSpinBox(mDomeLayout, domeHeightLabel, tr("Height:"), 0.0, 2.0, 0.01, 1.0, 3, 0,0);
	connect(domeHeightSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDomeSubdivisionLength(double)) );	
	domeScaleLabel = new QLabel(this);
	domeScaleSpinBox = createDoubleSpinBox(mDomeLayout, domeScaleLabel, tr("Scale:"), 0.0, 2.0, 0.01, 1.0, 3, 1,0);
	connect(domeScaleSpinBox, SIGNAL(valueChanged(double)), ((MainWindow*)mParent),SLOT(changeDomeSubdivisionScale(double)) );	
	domeButton = new QPushButton(tr("Perform Remeshing"), this);
	connect(domeButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(performRemeshing()) );
	mDomeLayout->addWidget(domeButton,2,0,1,2);
	mDomeLayout->setRowStretch(3,1);
	mDomeLayout->setColumnStretch(2,1);
	mDomeWidget->setLayout(mDomeLayout);
	
	//subdivide face
	mSubdivideFaceLayout = new QGridLayout;
	mSubdivideFaceLayout->setVerticalSpacing(1);
	mSubdivideFaceLayout->setHorizontalSpacing(1);
	// mSubdivideFaceLayout->setMargin(0);
	subdivideFaceCheckBox = new QCheckBox(tr("Use Quads (off -> triangles)"));
	connectCheckState(subdivideFaceCheckBox, ((MainWindow*)mParent), &MainWindow::toggleUseQuadsFlag);
	mSubdivideFaceLayout->addWidget(subdivideFaceCheckBox,0,0);
	subdivideFaceCheckBox->setChecked(true);
	subdivideFaceButton = new QPushButton(tr("Subdivide Selected Faces"), this);
	connect(subdivideFaceButton, SIGNAL(clicked()), ((MainWindow*)mParent),SLOT(subdivideSelectedFaces()) );
	mSubdivideFaceLayout->addWidget(subdivideFaceButton,1,0);
	mSubdivideFaceLayout->setRowStretch(2,1);
	mSubdivideFaceLayout->setColumnStretch(1,1);
	mSubdivideFaceWidget->setLayout(mSubdivideFaceLayout);
}

void RemeshingMode::triggerFractal(){

	((MainWindow*)mParent)->setToolOptions(mFractalWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Fractal);
}

void RemeshingMode::triggerDoubleStellateMisc(){

	((MainWindow*)mParent)->setToolOptions(mDoubleStellateMiscWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::ModifiedDoubleStellate);
}

void RemeshingMode::triggerDooSabinBC(){

	((MainWindow*)mParent)->setToolOptions(mDooSabinBCWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DooSabinBC);
}

void RemeshingMode::triggerDooSabinBCNew(){

	((MainWindow*)mParent)->setToolOptions(mDooSabinBCNewWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::DooSabinBCNew);
}

void RemeshingMode::triggerDome(){

	((MainWindow*)mParent)->setToolOptions(mDomeWidget);
	((MainWindow*)mParent)->setRemeshingScheme(MainWindow::Dome);
}

void RemeshingMode::triggerSubdivideFace(){

	((MainWindow*)mParent)->setToolOptions(mSubdivideFaceWidget);
	((MainWindow*)mParent)->setMode(MainWindow::SubdivideFace);
}

void RemeshingMode::retranslateUi(){
	translateEntries();
	mRemeshingMenu->setTitle(tr("Remeshing"));
	for ( const auto& group : mGroupMenus ) group.first->setTitle(tr(group.second));
	
	// widgets and stuff
	//!< \todo add buttons and spinbox labels to retranslate function for remeshingmode.cc .. .done i think... dave
	dualFasterCheckBox->setText(tr("Use Faster Method"));					
	dualCreateButton->setText(tr("Create Dual"));
	rootThreeCreateButton->setText(tr("Perform Remeshing"));
	triangulateCreateButton->setText(tr("Perform Remeshing"));
	dualVertexTruncationButton->setText(tr("Perform Remeshing"));
	stellationButton->setText(tr("Perform Remeshing"));
	starLabel->setText(tr("Offset:"));
	starButton->setText(tr("Perform Remeshing"));
	twelveSixFourLabel->setText(tr("Offset:"));
	twelveSixFourButton->setText(tr("Perform Remeshing"));
	honeycombButton->setText(tr("Perform Remeshing"));
	vertexTruncationLabel->setText(tr("Offset:"));
	vertexTruncationButton->setText(tr("Perform Remeshing"));
	dualTwelveSixFourLabel->setText(tr("Offset:"));
	dualTwelveSixFourButton->setText(tr("Perform Remeshing"));
	linearVertexCreateButton->setText(tr("Perform Remeshing"));
	catmullClarkCreateButton->setText(tr("Perform Remeshing"));
	stellateEdgeRemovalCreateButton->setText(tr("Perform Remeshing"));
	dooSabinCheckBox->setText(tr("Check for multiple edges"));
	dooSabinCreateButton->setText(tr("Perform Remeshing"));
	cornerCuttingCreateButton->setText(tr("Perform Remeshing"));
	modifiedCornerCuttingLabel->setText(tr("Thickness:"));
	modifiedCornerCuttingCreateButton->setText(tr("Perform Remeshing"));
	simplestCreateButton->setText(tr("Perform Remeshing"));
	pentagonalizationLabel->setText(tr("Offset:"));
	pentagonalizationCreateButton->setText(tr("Perform Remeshing"));
	cubicPentagonalizationLabel->setText(tr("Offset:"));
	cubicPentagonalizationCreateButton->setText(tr("Perform Remeshing"));
	dualPentagonalizationCreateButton->setText(tr("Perform Remeshing"));
	loopStyleRemeshingLabel->setText(tr("Length:"));
	loopStyleRemeshingButton->setText(tr("Perform Remeshing"));
	loopSubdivisionCreateButton->setText(tr("Perform Remeshing"));
	dualLoopStyleRemeshingTwistLabel->setText(tr("Twist:"));
	dualLoopStyleRemeshingWeightLabel->setText(tr("Weight:"));
	dualLoopStyleRemeshingButton->setText(tr("Perform Remeshing"));
	dualLoopSubdivisionCreateButton->setText(tr("Perform Remeshing"));
	checkerboardCreateButton->setText(tr("Perform Remeshing"));
	dualCheckerboardCreateButton->setText(tr("Perform Remeshing"));
	pentagonPreservingLabel->setText(tr("Scale Factor:"));
	pentagonPreservingButton->setText(tr("Perform Remeshing"));
	dualPentagonPreservingCreateButton->setText(tr("Perform Remeshing"));
	loopStyleRemeshingSixTwistLabel->setText(tr("Twist:"));
	loopStyleRemeshingSixWeightLabel->setText(tr("Weight:"));
	loopStyleRemeshingSixButton->setText(tr("Perform Remeshing"));
	fractalMultiplierLabel->setText(tr("Multiplier:"));
	fractalButton->setText(tr("Perform Remeshing"));
	doubleStellateMiscHeightLabel->setText(tr("Height:"));
	doubleStellateMiscCurveLabel->setText(tr("Curve:"));
	doubleStellateMiscButton->setText(tr("Perform Remeshing"));
	dooSabinBCButton->setText(tr("Perform Remeshing"));
	dooSabinBCNewScaleLabel->setText(tr("Scale:"));
	dooSabinBCNewLengthLabel->setText(tr("Length:"));
	dooSabinBCNewButton->setText(tr("Perform Remeshing"));
	domeHeightLabel->setText(tr("Height:"));
	domeScaleLabel->setText(tr("Scale:"));
	domeButton->setText(tr("Perform Remeshing"));
	subdivideFaceCheckBox->setText(tr("Use Quads (off -> triangles)"));
	subdivideFaceButton->setText(tr("Subdivide Selected Faces"));

}
