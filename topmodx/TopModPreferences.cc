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

#include "TopModPreferences.hh"
#include "ColorDialog.hh"
#include "ColorMode.hh"

namespace {

// On one line where there is room, and on more where there isn't. QLabel itself would
// wrap a long text also with room beside it.
class WrappingLabel : public QLabel {
public:
	WrappingLabel(){ setWordWrap(true); }
	QSize sizeHint() const override {
		const QMargins m = contentsMargins();
		return fontMetrics().size(0, text()) + QSize(m.left() + m.right() + 2*margin() + 4, m.top() + m.bottom() + 2*margin());
	}
};

// Scrolls down when the window is lower than what is in it, and never sideways
class ScrollingPage : public QScrollArea {
public:
	explicit ScrollingPage(QWidget *contents){
		setFrameShape(NoFrame);
		setWidgetResizable(true);
		setWidget(contents);
		// The background of the tabs, as without scrolling
		contents->setAutoFillBackground(false);
		viewport()->setAutoFillBackground(false);
	}
	QSize sizeHint() const override { return widget()->sizeHint(); }
	QSize minimumSizeHint() const override {
		return QSize(widget()->minimumSizeHint().width() + verticalScrollBar()->sizeHint().width(), 100);
	}
};

}

// In English first: the text is put into the language of the program each time that
// changes, by retranslateUi()
template <class T> T *TopModPreferences::inLanguage(T *widget, const char *text){
	widget->setText(tr(text));
	mTexts.append({ widget, text });
	return widget;
}

TopModPreferences::TopModPreferences(QSettings *settings, QShortcutManager *sm, QWidget *parent) 
:	QDialog(parent) {
	
	mSettings = settings;
	mParent = parent;
	setSizeGripEnabled(false);
	setWindowTitle(tr("TopMod27 Preferences"));
	// setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
		
	// mMainTab = new QWidget;
	mShortcutsManager = sm;
	mShortcutsTab = sm->getShortcutDialog();
	
	mPrefTabs = new QTabWidget;
	//setup layouts
	QVBoxLayout *mainLayout = new QVBoxLayout;
	mainLayout->addWidget(mPrefTabs,1);
	QHBoxLayout *lowLayout = new QHBoxLayout;
	mainLayout->addLayout(lowLayout);
	lowLayout->addStretch(1);
	
	mOkButton = inLanguage(new QPushButton, QT_TR_NOOP("OK"));
	// mOkButton->setDefault(true);
	connect(mOkButton, SIGNAL(clicked()), this, SLOT(saveSettings()));
	mCancelButton = inLanguage(new QPushButton, QT_TR_NOOP("Cancel"));
	connect(mCancelButton, SIGNAL(clicked()), this, SLOT(discardSettings()));
	lowLayout->addWidget(mOkButton);
	lowLayout->addWidget(mCancelButton);
	setLayout(mainLayout);

	createTabs();
	readSettings();
	setupColors();
	setupMain();
	setupMode();

}

void TopModPreferences::retranslateUi(){
	setWindowTitle(tr("TopMod27 Preferences"));
	for ( const auto& [widget, text] : mTexts )
		widget->setProperty("text", tr(text));
	mPrefTabs->setTabText(mPrefTabs->indexOf(pageOf(mMainTab)), tr("Main"));
	mPrefTabs->setTabText(mPrefTabs->indexOf(pageOf(mColorsTab)), tr("Colors"));
	mPrefTabs->setTabText(mPrefTabs->indexOf((QWidget*)mShortcutsTab), tr("Shortcuts"));
	mPrefTabs->setTabText(mPrefTabs->indexOf(pageOf(mModeTab)), tr("Mode"));
#ifdef WITH_PYTHON
	mPrefTabs->setTabText(mPrefTabs->indexOf(pageOf(mScriptEditTab)), tr("Script Editor"));
#endif
}

// The page of the tabs that scrolls these contents
QWidget *TopModPreferences::pageOf(const QWidget *contents) const {
	for ( int i = 0; i < mPrefTabs->count(); i++ )
		if ( mPrefTabs->widget(i)->isAncestorOf(contents) ) return mPrefTabs->widget(i);
	return nullptr;
}

// The texts are longer in some languages, and wider in the fonts of some systems. The
// window grows with them as far as the screen allows; then labels wrap and pages scroll.
void TopModPreferences::fitTexts(){
	ensurePolished();
	for ( QWidget *w : findChildren<QWidget*>() ) w->ensurePolished();
	for ( QDoubleSpinBox *box : findChildren<QDoubleSpinBox*>() ) box->setMaximumSize(box->sizeHint().expandedTo(QSize(100,25)));
	mShortcutsTab->fitTexts();
	layout()->invalidate();
	QSize room = mRoom;
	if ( room.isEmpty() )
		// The frame of this window is only known when it is shown: that of the main window
		room = mParent->screen()->availableGeometry().size() - (mParent->frameGeometry().size() - mParent->size());
	setFixedSize(layout()->totalSizeHint().expandedTo(QSize(700,600)).boundedTo(room));
}

void TopModPreferences::changeEvent(QEvent *event){
	if ( event->type() == QEvent::LanguageChange ) {
		retranslateUi();
		if ( isVisible() ) fitTexts();
	}
	QDialog::changeEvent(event);
}

TopModPreferences::~TopModPreferences(){

}

int TopModPreferences::display(){
	
	mShortcutsTab->exec();
	mModeBefore = ColorMode::instance()->choice();
	mModeButtons->button(mModeBefore)->setChecked(true);
	fitTexts();
	return exec();
}

void TopModPreferences::createTabs(){

	mMainTab = new QWidget;
	mColorsTab = new QWidget;
	mModeTab = new QWidget;
	 
	mPrefTabs->addTab(new ScrollingPage(mMainTab),tr("Main"));
	mPrefTabs->addTab(new ScrollingPage(mColorsTab),tr("Colors"));
	mPrefTabs->addTab(((QWidget*)mShortcutsTab),tr("Shortcuts"));
	mPrefTabs->addTab(new ScrollingPage(mModeTab),tr("Mode"));
#ifdef WITH_PYTHON
	mScriptEditTab = new QWidget;
	mPrefTabs->addTab(new ScrollingPage(mScriptEditTab),tr("Script Editor"));
#endif
}


void TopModPreferences::saveSettings(){
	mSettings->beginGroup("Colors");
	mSettings->setValue("ViewportColor", mViewportColor);
	mSettings->setValue("RenderColor",mRenderColor);
	mSettings->setValue("CoolLightColor",mCoolLightColor);
	mSettings->setValue("WarmLightColor",mWarmLightColor);
	mSettings->setValue("WireframeColor",mWireframeColor);
	mSettings->setValue("SilhouetteColor",mSilhouetteColor);
	mSettings->setValue("PatchBoundaryColor",mPatchBoundaryColor);
	mSettings->setValue("SelectedVertexColor",mSelectedVertexColor);
	mSettings->setValue("SelectedEdgeColor",mSelectedEdgeColor);
	mSettings->setValue("SelectedFaceColor",mSelectedFaceColor);
	mSettings->setValue("VertexIDBgColor",mVertexIDBgColor);
	mSettings->setValue("EdgeIDBgColor",mEdgeIDBgColor);
	mSettings->setValue("NormalColor",mNormalColor);
	mSettings->setValue("FaceCentroidColor",mFaceCentroidColor);
	mSettings->setValue("FaceIDBgColor",mFaceIDBgColor);
	mLightIntensity = mLightIntensitySpinBox->value();
	mSettings->setValue("LightIntensity",mLightIntensity);
	mSettings->endGroup();
	
	mSettings->beginGroup("Display");
	mSettings->setValue("NormalThickness", mNormalThickness);
	mSettings->setValue("FaceCentroidThickness", mFaceCentroidThickness);
	mSettings->setValue("NormalLength", mNormalLength);
	mSettings->setValue("SilhouetteThickness", mSilhouetteThickness);
	mSettings->setValue("VertexThickness", mVertexThickness);
	mSettings->setValue("SelectedVertexThickness", mSelectedVertexThickness);
	mSettings->setValue("SelectedEdgeThickness", mSelectedEdgeThickness);
	mSettings->endGroup();

	mSettings->beginGroup("Camera");
	mSettings->setValue("NearPlane",mCameraNearPlaneSpinBox->value());
	mSettings->setValue("FarPlane",mCameraFarPlaneSpinBox->value());	
	mSettings->setValue("Fov",mCameraFovSpinBox->value());
	mSettings->endGroup();
	
	mSettings->beginGroup("Save Options");
	mSettings->setValue("SaveDirectory", mSaveDirectoryLineEdit->text());
	mSettings->setValue("AutoSave", mAutoSaveCheckBox->checkState());
	mSettings->setValue("AutoSaveDelay", mAutoSaveDelaySpinBox->value());
	mSettings->setValue("IncrementalSave", mIncrementalSaveCheckBox->checkState());
	mSettings->setValue("IncrementalSaveMax", mIncrementalSaveMaxSpinBox->value());
	mSettings->endGroup();
	
	mSettings->beginGroup("MainWindow");
	mSettings->setValue("pos", ((MainWindow*)mParent)->pos());
	mSettings->setValue("size", ((MainWindow*)mParent)->size());
	// std::cout << "size = " << ((MainWindow*)mParent)->size().width();
	mSettings->setValue("toolOptionsPos", ((MainWindow*)mParent)->mToolOptionsDockWidget->pos());
	mSettings->setValue("CommandCompleterIndex", mCommandCompleterIndexToggle->checkState());
	mSettings->setValue("SingleClickExtrude", mSingleClickExtrudeCheckBox->checkState());
	
	#ifdef WITH_PYTHON
	mSettings->setValue("scriptEditorPos", ((MainWindow*)mParent)->mScriptEditorDockWidget->pos());
	mSettings->setValue("scriptEditorSize", ((MainWindow*)mParent)->mScriptEditorDockWidget->size());
	#endif
	mSettings->endGroup();
	
	ColorMode::instance()->save();

	accept();
}

// A color of the light. The default of older versions, which never showed, was saved for
// everybody: it counts as never chosen.
static QColor savedLightColor(const QSettings *settings, const QString &key, const QColor &standard, const QColor &oldStandard){
	const QColor saved = settings->value(key).value<QColor>();
	return saved.isValid() && saved.rgb() != oldStandard.rgb() ? saved : standard;
}

void TopModPreferences::readSettings(){

	//load the settings file and set defaults if values don't exist
	mSettings->beginGroup("Colors");
	mViewportColorDefault = QColor(67,68,88); //this is where you set defaults now. only one time in the code it
	mViewportColor = mSettings->value("ViewportColor", mViewportColorDefault).value<QColor>();
	mRenderColorDefault = QColor(255,151,92);
	mRenderColor = mSettings->value("RenderColor", mRenderColorDefault).value<QColor>();
	mCoolLightColorDefault = GLWidget::startCoolLight();
	mCoolLightColor = savedLightColor(mSettings, "CoolLightColor", mCoolLightColorDefault, QColor(27,26,23));
	mWarmLightColorDefault = GLWidget::startWarmLight();
	mWarmLightColor = savedLightColor(mSettings, "WarmLightColor", mWarmLightColorDefault, QColor(255,250,226));
	mLightIntensityDefault = GLWidget::startLightIntensity;
	bool isNumber = false;
	mLightIntensity = mSettings->value("LightIntensity", mLightIntensityDefault).toDouble(&isNumber);
	mLightIntensity = isNumber ? qBound(0.0, mLightIntensity, 10.0) : mLightIntensityDefault;
	mWireframeColorDefault = QColor(0,0,0,255);
	mWireframeColor = mSettings->value("WireframeColor", mWireframeColorDefault).value<QColor>();
	mSilhouetteColorDefault = QColor(0,0,0,255);
	mSilhouetteColor = mSettings->value("SilhouetteColor", mSilhouetteColorDefault).value<QColor>();
	mPatchBoundaryColorDefault = QColor(0,0,0);
	mPatchBoundaryColor = mSettings->value("PatchBoundaryColor", mPatchBoundaryColor).value<QColor>();
	mSelectedVertexColorDefault = QColor(0,255,0,127);
	mSelectedVertexColor = mSettings->value("SelectedVertexColor", mSelectedVertexColorDefault).value<QColor>();
	mSelectedEdgeColorDefault = QColor(255,0,0,127);
	mSelectedEdgeColor = mSettings->value("SelectedEdgeColor", mSelectedEdgeColorDefault).value<QColor>();
	mSelectedFaceColorDefault = QColor(247,0,229,127);
	mSelectedFaceColor = mSettings->value("SelectedFaceColor", mSelectedFaceColorDefault).value<QColor>();
	mVertexIDBgColorDefault = QColor(127,0,0,127);
	mVertexIDBgColor = mSettings->value("VertexIDBgColor", mVertexIDBgColorDefault).value<QColor>();
	mEdgeIDBgColorDefault = QColor(0,127,0,127);
	mEdgeIDBgColor = mSettings->value("EdgeIDBgColor", mEdgeIDBgColorDefault).value<QColor>();
	mNormalColorDefault = QColor(127,127,0);
	mNormalColor = mSettings->value("NormalColor", mNormalColorDefault).value<QColor>();
	mFaceCentroidColorDefault = QColor(127,0,127);
	mFaceCentroidColor = mSettings->value("FaceCentroidColor", mFaceCentroidColorDefault).value<QColor>();
	mFaceIDBgColorDefault = QColor(0,0,127,127);
	mFaceIDBgColor = mSettings->value("FaceIDBgColor", mFaceIDBgColorDefault).value<QColor>();
	mSettings->endGroup();
	
	mSettings->beginGroup("Display");
	mWireframeThicknessDefault = 0.1;
	mWireframeThickness = mSettings->value("WireframeThickness", mWireframeThicknessDefault).toDouble();
	mSilhouetteThicknessDefault = 6.0;
	mSilhouetteThickness = mSettings->value("SilhouetteThickness", mSilhouetteThicknessDefault).toDouble();
	mVertexThicknessDefault = 5.0;
	mVertexThickness = mSettings->value("VertexThickness",mVertexThicknessDefault).toDouble();
	mSelectedVertexThicknessDefault = 8.0;
	mSelectedVertexThickness = mSettings->value("SelectedVertexThickness", mSelectedVertexThicknessDefault).toDouble();
	mSelectedEdgeThicknessDefault = 5.0;
	mSelectedEdgeThickness = mSettings->value("SelectedEdgeThickness", mSelectedEdgeThicknessDefault).toDouble();
	mNormalThicknessDefault = 0.1;
	mNormalThickness = mSettings->value("NormalThickness", mNormalThicknessDefault).toDouble();
	mNormalLengthDefault = 1.0;
	mNormalLength = mSettings->value("NormalLength", mNormalLengthDefault).toDouble();
	mFaceCentroidThicknessDefault = 5.0;
	mFaceCentroidThickness = mSettings->value("FaceCentroidThickness", mFaceCentroidThicknessDefault).toDouble();
	mSettings->endGroup();
	
	mSettings->beginGroup("Camera");
	mCameraNearPlaneDefault = 1.0;
	mCameraNearPlane = mSettings->value("NearPlane", mCameraNearPlaneDefault).toDouble();
	mCameraFarPlaneDefault = 200;
	mCameraFarPlane = mSettings->value("FarPlane", mCameraFarPlaneDefault).toDouble();
	mCameraFovDefault = 60;
	mCameraFov = mSettings->value("Fov", mCameraFovDefault).toDouble();
	mSettings->endGroup();
	
	mSettings->beginGroup("Save Options");
	// std::cout<< QDir::currentPath().toLatin1().data() << "\n";
	// mSaveDirectory = QDir::currentPath();
	mSaveDirectoryDefault = QDir::currentPath();
	mSaveDirectory = mSettings->value("SaveDirectory", mSaveDirectoryDefault).toString();
	// std::cout<< mSaveDirectory.toLatin1().data() << "\n";
	mAutoSaveDefault = false;
	mAutoSave = mSettings->value("AutoSave", mAutoSaveDefault).toBool();
	mAutoSaveDelayDefault = 5;
	mAutoSaveDelay = mSettings->value("AutoSaveDelay", mAutoSaveDelayDefault).toDouble();
	mIncrementalSaveDefault = false;
	mIncrementalSave = mSettings->value("IncrementalSave", mIncrementalSaveDefault).toBool();
	mIncrementalSaveMaxDefault = 20;
	mIncrementalSaveMax = mSettings->value("IncrementalSaveMax", mIncrementalSaveMaxDefault).toDouble();
	mSettings->endGroup();

	mSettings->beginGroup("MainWindow");
	QPoint pos = mSettings->value("pos", QPoint(100, 100)).toPoint();
	if (pos.y()==0) pos.setY(pos.y()+20);
	QSize size = mSettings->value("size", QSize(800, 600)).toSize();
	
	mCommandCompleterIndexDefault = false;
	mCommandCompleterIndex = mSettings->value("CommandCompleterIndex", mCommandCompleterIndexDefault).toBool();

	mSingleClickExtrudeDefault = false;
	mSingleClickExtrude = mSettings->value("SingleClickExtrude", mSingleClickExtrudeDefault).toBool();
	
	#ifdef WITH_PYTHON
	QSize scriptEditorSize = mSettings->value("scriptEditorSize", QSize(500,300)).toSize();
	QPoint scriptEditorPos = mSettings->value("scriptEditorPos", QPoint(20, QGuiApplication::primaryScreen()->availableGeometry().height()-500)).toPoint();	
	#endif
	mSettings->endGroup();

	((MainWindow*)mParent)->resize(size.width(),size.height());
	((MainWindow*)mParent)->move(pos);
	((MainWindow*)mParent)->mToolOptionsDockWidget->setGeometry(10 + ((MainWindow*)mParent)->x(),((MainWindow*)mParent)->y()+150,((MainWindow*)mParent)->mToolOptionsDockWidget->width(),((MainWindow*)mParent)->mToolOptionsDockWidget->height());	
	#ifdef WITH_PYTHON
	((MainWindow*)mParent)->mScriptEditorDockWidget->resize(scriptEditorSize.width(),scriptEditorSize.height());
	((MainWindow*)mParent)->mScriptEditorDockWidget->move(scriptEditorPos);	
	#endif
	
	//initialize the settings
	((MainWindow*)mParent)->getActive()->setViewportColor(mViewportColor);
	((MainWindow*)mParent)->getActive()->setRenderColor(mRenderColor);
	((MainWindow*)mParent)->getActive()->setCoolLightColor(mCoolLightColor);
	((MainWindow*)mParent)->getActive()->setWarmLightColor(mWarmLightColor);
	((MainWindow*)mParent)->getActive()->setLightIntensity(mLightIntensity);
	((MainWindow*)mParent)->getActive()->setWireframeColor(mWireframeColor);
	((MainWindow*)mParent)->getActive()->setSilhouetteColor(mSilhouetteColor);
	((MainWindow*)mParent)->getActive()->setSelectedVertexColor(mSelectedVertexColor);
	((MainWindow*)mParent)->getActive()->setSelectedEdgeColor(mSelectedEdgeColor);
	((MainWindow*)mParent)->getActive()->setSelectedFaceColor(mSelectedFaceColor);
	// ((MainWindow*)mParent)->getActive()->setPatchBoundaryColor(mPatchBoundaryColor);
	((MainWindow*)mParent)->getActive()->setVertexIDBgColor(mVertexIDBgColor);
	((MainWindow*)mParent)->getActive()->setEdgeIDBgColor(mEdgeIDBgColor);
	((MainWindow*)mParent)->getActive()->setNormalColor(mNormalColor);
	((MainWindow*)mParent)->getActive()->setFaceCentroidColor(mFaceCentroidColor);
	((MainWindow*)mParent)->getActive()->setFaceIDBgColor(mFaceIDBgColor);
	((MainWindow*)mParent)->getActive()->setFaceCentroidColor(mFaceCentroidColor);
	((MainWindow*)mParent)->getActive()->setNormalColor(mNormalColor);
	((MainWindow*)mParent)->getActive()->setNormalThickness(mNormalThickness);	
	((MainWindow*)mParent)->getActive()->setFaceCentroidThickness(mFaceCentroidThickness);	
	((MainWindow*)mParent)->getActive()->setNormalLength(mNormalLength);	
	((MainWindow*)mParent)->getActive()->setWireframeThickness(mWireframeThickness);	
	((MainWindow*)mParent)->getActive()->setSilhouetteThickness(mSilhouetteThickness);	
	((MainWindow*)mParent)->getActive()->setVertexThickness(mVertexThickness);	
	((MainWindow*)mParent)->getActive()->setSelectedVertexThickness(mSelectedVertexThickness);	
	((MainWindow*)mParent)->getActive()->setSelectedEdgeThickness(mSelectedEdgeThickness);
	
	((MainWindow*)mParent)->getActive()->setNearPlane(mCameraNearPlane);
	((MainWindow*)mParent)->getActive()->setFarPlane(mCameraFarPlane);
	((MainWindow*)mParent)->getActive()->setFOV(mCameraFov);
		//save options
	((MainWindow*)mParent)->setSaveDirectory(mSaveDirectory);
	((MainWindow*)mParent)->setAutoSave(mAutoSave);
	((MainWindow*)mParent)->setAutoSaveDelay(mAutoSaveDelay);
	((MainWindow*)mParent)->setIncrementalSave(mIncrementalSave);
	((MainWindow*)mParent)->setIncrementalSaveMax(mIncrementalSaveMax);
	((MainWindow*)mParent)->setCommandCompleterIndexToggle(mCommandCompleterIndex);
	((MainWindow*)mParent)->setSingleClickExtrude(mSingleClickExtrude);

}

void TopModPreferences::discardSettings(){
	reject();
}

// Also for the Esc key and the button that closes the window
void TopModPreferences::reject(){
	ColorMode::instance()->setChoice(ColorMode::Choice(mModeBefore));
	QDialog::reject();
}

void TopModPreferences::setButtonColor(QColor color, ColorButton *button){
	button->setColor(color);
}

/*!
* \brief load all the default settings and attach this as a signal for a reset button
*/
void TopModPreferences::loadDefaults(){

	mViewportColor = mViewportColorDefault;
	((MainWindow*)mParent)->getActive()->setViewportColor(mViewportColor);
	setButtonColor(mViewportColor, mViewportColorButton);

	mRenderColor = mRenderColorDefault;
	((MainWindow*)mParent)->getActive()->setRenderColor(mRenderColor);
	setButtonColor(mRenderColor, mRenderColorButton);

	mCoolLightColor = mCoolLightColorDefault;
	((MainWindow*)mParent)->getActive()->setCoolLightColor(mCoolLightColor);
	setButtonColor(mCoolLightColor, mCoolLightColorButton);

	mWarmLightColor = mWarmLightColorDefault;
	((MainWindow*)mParent)->getActive()->setWarmLightColor(mWarmLightColor);
	setButtonColor(mWarmLightColor, mWarmLightColorButton);

	mWireframeColor = mWireframeColorDefault;
	((MainWindow*)mParent)->getActive()->setWireframeColor(mWireframeColor);
	setButtonColor(mWireframeColor, mWireframeColorButton);

	mSilhouetteColor = mSilhouetteColorDefault;
	((MainWindow*)mParent)->getActive()->setSilhouetteColor(mSilhouetteColor);
	setButtonColor(mSilhouetteColor, mSilhouetteColorButton);

	mPatchBoundaryColor = mPatchBoundaryColorDefault;
	// ((MainWindow*)mParent)->getActive()->setPatchBoundaryColor(mPatchBoundaryColor);
	setButtonColor(mPatchBoundaryColor, mPatchBoundaryColorButton);
	
	mSelectedVertexColor = mSelectedVertexColorDefault;
	((MainWindow*)mParent)->getActive()->setSelectedVertexColor(mSelectedVertexColor);
	setButtonColor(mSelectedVertexColor, mSelectedVertexColorButton);
	
	mSelectedEdgeColor = mSelectedEdgeColorDefault;
	((MainWindow*)mParent)->getActive()->setSelectedEdgeColor(mSelectedEdgeColor);
	setButtonColor(mSelectedEdgeColor, mSelectedEdgeColorButton);
	
	mSelectedFaceColor = mSelectedFaceColorDefault;
	((MainWindow*)mParent)->getActive()->setSelectedFaceColor(mSelectedFaceColor);
	setButtonColor(mSelectedFaceColor, mSelectedFaceColorButton);
	
	mVertexIDBgColor = mVertexIDBgColorDefault;
	((MainWindow*)mParent)->getActive()->setVertexIDBgColor(mVertexIDBgColor);
	setButtonColor(mVertexIDBgColor, mVertexIDBgColorButton);
	
	mNormalColor = mNormalColorDefault;
	((MainWindow*)mParent)->getActive()->setNormalColor(mNormalColor);
	setButtonColor(mNormalColor, mNormalColorButton);

	mFaceCentroidColor = mFaceCentroidColorDefault;
	((MainWindow*)mParent)->getActive()->setFaceCentroidColor(mFaceCentroidColor);
	setButtonColor(mFaceCentroidColor, mFaceCentroidColorButton);
	
	mFaceIDBgColor = mFaceIDBgColorDefault;
	((MainWindow*)mParent)->getActive()->setFaceIDBgColor(mFaceIDBgColor);
	setButtonColor(mFaceIDBgColor, mFaceIDBgColorButton);
	
	mLightIntensity = mLightIntensityDefault;
	mLightIntensitySpinBox->setValue(mLightIntensity); 
	
	mWireframeThickness = mWireframeThicknessDefault;
	mWireframeThicknessSpinBox->setValue(mWireframeThickness);	
	
	mSilhouetteThickness = mSilhouetteThicknessDefault;
	mSilhouetteThicknessSpinBox->setValue(mSilhouetteThickness);
	
	mNormalThickness = mNormalThicknessDefault;
	mNormalThicknessSpinBox->setValue(mNormalThickness);	

	mNormalLength = mNormalLengthDefault;
	mNormalLengthSpinBox->setValue(mNormalLength);	

	mFaceCentroidThickness = mFaceCentroidThicknessDefault;
	mFaceCentroidThicknessSpinBox->setValue(mFaceCentroidThickness);	

	mVertexThickness = mVertexThicknessDefault;
	mVertexThicknessSpinBox->setValue(mVertexThickness);	
	
	mSelectedVertexThickness = mSelectedVertexThicknessDefault;
	mVertexThicknessSpinBox->setValue(mSelectedVertexThickness);
	
	mSelectedEdgeThickness = mSelectedEdgeThicknessDefault;
	mSelectedEdgeThicknessSpinBox->setValue(mSelectedVertexThickness);
	
	
	//camera stuff
	mCameraNearPlane = mCameraNearPlaneDefault;
	((MainWindow*)mParent)->getActive()->setNearPlane(mCameraNearPlane);
	
	mCameraFarPlane = mCameraFarPlaneDefault;
	((MainWindow*)mParent)->getActive()->setFarPlane(mCameraFarPlane);
	
	mCameraFov = mCameraFovDefault;
	((MainWindow*)mParent)->getActive()->setFOV(mCameraFov);
	
	//save options!
	mSaveDirectory = mSaveDirectoryDefault;
	((MainWindow*)mParent)->setSaveDirectory(mSaveDirectory);

	mAutoSave = mAutoSaveDefault;
	((MainWindow*)mParent)->setAutoSave(mAutoSave);
	
	mAutoSaveDelay = mAutoSaveDelayDefault;
	((MainWindow*)mParent)->setAutoSaveDelay(mAutoSaveDelay);

	mIncrementalSave = mIncrementalSaveDefault;
	((MainWindow*)mParent)->setIncrementalSave(mIncrementalSave);
	
	mIncrementalSaveMax = mIncrementalSaveMaxDefault;
	((MainWindow*)mParent)->setIncrementalSaveMax(mIncrementalSaveMax);
	
	mCommandCompleterIndex = mCommandCompleterIndexDefault;
	((MainWindow*)mParent)->setCommandCompleterIndexToggle(mCommandCompleterIndex);

	mSingleClickExtrude = mSingleClickExtrudeDefault;
	((MainWindow*)mParent)->setSingleClickExtrude(mSingleClickExtrude);
	
}

void TopModPreferences::setupMain(){

	QGridLayout *mMainLayout = new QGridLayout;
	
	// mResetCameraButton = new QPushButton(tr("Reset"));
	// connect(mResetCameraButton,SIGNAL(clicked()),
	// 				((MainWindow*)mParent), SLOT(switchPerspView()));
	
	QPalette p;

	//camera nearplane
	mCameraNearPlaneSpinBox = addSpinBoxPreference(QT_TR_NOOP("Near Plane:"), 0.0, 100, 0.1, mCameraNearPlane, 1, mMainLayout, 0, 0);
	connect(mCameraNearPlaneSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setNearPlane(double)));

	//camera farplane
	mCameraFarPlaneSpinBox = addSpinBoxPreference(QT_TR_NOOP("Far Plane:"), 10, 1000, 0.1, mCameraFarPlane, 1, mMainLayout, 1, 0);
	connect(mCameraFarPlaneSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setFarPlane(double)));

	//camera nearplane
	mCameraFovSpinBox = addSpinBoxPreference(QT_TR_NOOP("Field of View:"), 15, 100, 1, mCameraFov, 0, mMainLayout, 2, 0);
	connect(mCameraFovSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setFOV(double)));
	
	//auto save toggle
	mAutoSaveCheckBox = inLanguage(new QCheckBox(this), QT_TR_NOOP("Auto Save:"));
	mAutoSaveCheckBox->setChecked(mAutoSave);
	connectCheckState(mAutoSaveCheckBox, ((MainWindow*)mParent), &MainWindow::setAutoSave);
	mMainLayout->addWidget(mAutoSaveCheckBox,3,0);
	
	//auto save delay in minutes
	mAutoSaveDelaySpinBox = addSpinBoxPreference(QT_TR_NOOP("Auto Save Delay\n(in minutes):"), 1, 30, 1, mAutoSaveDelay, 0, mMainLayout, 4, 0);
	connect(mAutoSaveDelaySpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent), SLOT(setAutoSaveDelay(double)));

	//incremental save toggle
	mIncrementalSaveCheckBox = inLanguage(new QCheckBox(this), QT_TR_NOOP("Incremental Save:"));
	mIncrementalSaveCheckBox->setChecked(mIncrementalSave);
	connectCheckState(mIncrementalSaveCheckBox, ((MainWindow*)mParent), &MainWindow::setIncrementalSave);
	mMainLayout->addWidget(mIncrementalSaveCheckBox,5,0);

	//max incremental save files on disk
	mIncrementalSaveMaxSpinBox = addSpinBoxPreference(QT_TR_NOOP("Max Incremental Saves:"), 2, 50, 1, mIncrementalSaveMax, 0, mMainLayout, 6, 0);
	connect(mIncrementalSaveMaxSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent), SLOT(setIncrementalSaveMax(double)));
	
	//default save directory
	mSaveDirectoryLabel = inLanguage(new WrappingLabel, QT_TR_NOOP("Default Save Directory"));
	mSaveDirectoryLineEdit = new QLineEdit(this);
	mSaveDirectoryLineEdit->setText(mSaveDirectory);
	connect(mSaveDirectoryLineEdit, SIGNAL(textEdited(QString)),((MainWindow*)mParent), SLOT(setSaveDirectory(QString)));
	connect(mSaveDirectoryLineEdit, SIGNAL(editingFinished()),((MainWindow*)mParent), SLOT(checkSaveDirectory()));
	mMainLayout->addWidget(mSaveDirectoryLabel,7,0);
	mMainLayout->addWidget(mSaveDirectoryLineEdit,8,0,1,3);
	
	//command completer word typing toggle
	mCommandCompleterIndexToggle  = inLanguage(new QCheckBox(this), QT_TR_NOOP("Command Completer\nSingle Word Completion"));
	mCommandCompleterIndexToggle->setChecked(mCommandCompleterIndex);
	connectCheckState(mCommandCompleterIndexToggle, ((MainWindow*)mParent), &MainWindow::setCommandCompleterIndexToggle);
	mMainLayout->addWidget(mCommandCompleterIndexToggle,9,0);

	//single click extrude word typing toggle
	mSingleClickExtrudeCheckBox  = inLanguage(new QCheckBox(this), QT_TR_NOOP("Single Click Extrusions"));
	mSingleClickExtrudeCheckBox->setChecked(mSingleClickExtrude);
	connectCheckState(mSingleClickExtrudeCheckBox, ((MainWindow*)mParent), &MainWindow::setSingleClickExtrude);
	mMainLayout->addWidget(mSingleClickExtrudeCheckBox,10,0);
	
	mMainLayout->setRowStretch(11,2);
	mMainLayout->setColumnStretch(4,2);
	
	mMainTab->setLayout(mMainLayout);
	// mMainLayout->addWidget(mResetCameraButton,0,0);
	
	// persp->switchTo(VPPersp);
}

ColorButton* TopModPreferences::addColorPreference(const char *text, QColor color, QGridLayout *layout, int row, int col){
	
	QLabel *label = inLanguage(new WrappingLabel, text);
	ColorButton *button = new ColorButton(color, mColorsTab);
	layout->addWidget(label,row,col);
	layout->addWidget(button,row,col+1);
	return button;
}

QDoubleSpinBox* TopModPreferences::addSpinBoxPreference(const char *text, double low, double high, double step, double value, int decimals, QGridLayout *layout, int row, int col){
	QLabel *label = inLanguage(new WrappingLabel, text);
	QDoubleSpinBox *spinbox = new QDoubleSpinBox;
	spinbox->setRange(low, high);
	spinbox->setSingleStep(step);
	spinbox->setValue(value);
	spinbox->setDecimals(decimals);
	layout->addWidget(label,row,col);
	layout->addWidget(spinbox,row,col+1);
	return spinbox;
}

// Light or dark. A click shows it at once; Cancel takes it back.
void TopModPreferences::setupMode(){
	mModeButtons = new QButtonGroup(this);
	mModeButtons->addButton(inLanguage(new QRadioButton, QT_TR_NOOP("Default (follows the system)")), ColorMode::Default);
	mModeButtons->addButton(inLanguage(new QRadioButton, QT_TR_NOOP("Light")), ColorMode::Light);
	mModeButtons->addButton(inLanguage(new QRadioButton, QT_TR_NOOP("Dark")), ColorMode::Dark);
	mModeBefore = ColorMode::instance()->choice();
	mModeButtons->button(mModeBefore)->setChecked(true);
	QVBoxLayout *layout = new QVBoxLayout(mModeTab);
	for ( QAbstractButton *button : mModeButtons->buttons() )
		layout->addWidget(button);
	layout->addStretch(1);
	connect(mModeButtons, &QButtonGroup::idToggled, this, [](int id, bool checked) {
		if ( checked ) ColorMode::instance()->setChoice(ColorMode::Choice(id));
	});
}

void TopModPreferences::setupColors(){
	
	//layout for colors tab page
	QGridLayout *mColorsLayout = new QGridLayout;

	//viewport background color
	mViewportColorButton = addColorPreference(QT_TR_NOOP("Viewport Background:"), mViewportColor, mColorsLayout, 0, 0);
	connect(mViewportColorButton,SIGNAL(clicked()),this,SLOT(setViewportColor()));
	//object render color
	mRenderColorButton = addColorPreference(QT_TR_NOOP("Object Render Color:"), mRenderColor, mColorsLayout, 1, 0);
	connect(mRenderColorButton,SIGNAL(clicked()),this,SLOT(setRenderColor()));
	//CoolLight  color
	mCoolLightColorButton = addColorPreference(QT_TR_NOOP("Cool Light Color:"), mCoolLightColor, mColorsLayout, 2, 0);
	connect(mCoolLightColorButton,SIGNAL(clicked()),this,SLOT(setCoolLightColor()));
	//WarmLight  color
	mWarmLightColorButton = addColorPreference(QT_TR_NOOP("Warm Light Color:"), mWarmLightColor, mColorsLayout, 3, 0);
	connect(mWarmLightColorButton,SIGNAL(clicked()),this,SLOT(setWarmLightColor()));
	//Wireframe  color
	mWireframeColorButton = addColorPreference(QT_TR_NOOP("Wireframe Color:"), mWireframeColor, mColorsLayout, 4, 0);
	connect(mWireframeColorButton,SIGNAL(clicked()),this,SLOT(setWireframeColor()));
	//Silhouette  color
	mSilhouetteColorButton = addColorPreference(QT_TR_NOOP("Silhouette Color:"), mSilhouetteColor, mColorsLayout, 5, 0);
	connect(mSilhouetteColorButton,SIGNAL(clicked()),this,SLOT(setSilhouetteColor()));
	//PatchBoundary  color
	mPatchBoundaryColorButton = addColorPreference(QT_TR_NOOP("Patch Boundary Color:"), mPatchBoundaryColor, mColorsLayout, 6, 0);
	connect(mPatchBoundaryColorButton,SIGNAL(clicked()),this,SLOT(setPatchBoundaryColor()));
	//SelectedVertex  color
	mSelectedVertexColorButton = addColorPreference(QT_TR_NOOP("Selected Vertex Color:"), mSelectedVertexColor, mColorsLayout, 7, 0);
	connect(mSelectedVertexColorButton,SIGNAL(clicked()),this,SLOT(setSelectedVertexColor()));
	//SelectedEdge  color
	mSelectedEdgeColorButton = addColorPreference(QT_TR_NOOP("Selected Edge Color:"), mSelectedEdgeColor, mColorsLayout, 8, 0);
	connect(mSelectedEdgeColorButton,SIGNAL(clicked()),this,SLOT(setSelectedEdgeColor()));
	//SelectedFace  color
	mSelectedFaceColorButton = addColorPreference(QT_TR_NOOP("Selected Face Color:"), mSelectedFaceColor, mColorsLayout, 9, 0);
	connect(mSelectedFaceColorButton,SIGNAL(clicked()),this,SLOT(setSelectedFaceColor()));
	//VertexIDBg  color
	mVertexIDBgColorButton = addColorPreference(QT_TR_NOOP("Vertex ID Bg Color:"), mVertexIDBgColor, mColorsLayout, 10, 0);
	connect(mVertexIDBgColorButton,SIGNAL(clicked()),this,SLOT(setVertexIDBgColor()));
	//FaceIDBg  color
	mFaceIDBgColorButton = addColorPreference(QT_TR_NOOP("Face ID Bg Color:"), mFaceIDBgColor, mColorsLayout, 11, 0);
	connect(mFaceIDBgColorButton,SIGNAL(clicked()),this,SLOT(setFaceIDBgColor()));
	//EdgeIDBg  color
	mEdgeIDBgColorButton = addColorPreference(QT_TR_NOOP("Edge ID Bg Color:"), mEdgeIDBgColor, mColorsLayout, 12, 0);
	connect(mEdgeIDBgColorButton,SIGNAL(clicked()),this,SLOT(setEdgeIDBgColor()));
	//Normal  color
	mNormalColorButton = addColorPreference(QT_TR_NOOP("Normal Color:"), mNormalColor, mColorsLayout, 13, 0);
	connect(mNormalColorButton,SIGNAL(clicked()),this,SLOT(setNormalColor()));
	//FaceCentroid  color
	mFaceCentroidColorButton = addColorPreference(QT_TR_NOOP("Face Centroid Color:"), mFaceCentroidColor, mColorsLayout, 14, 0);
	connect(mFaceCentroidColorButton,SIGNAL(clicked()),this,SLOT(setFaceCentroidColor()));
	
	//new column
	
	//light intensity
	mLightIntensitySpinBox = addSpinBoxPreference(QT_TR_NOOP("Light Intensity:"), 0.0, 10.0, 0.1, mLightIntensity, 1, mColorsLayout, 0, 2);
	connect(mLightIntensitySpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setLightIntensity(double)));
	//wireframe thickness
	mWireframeThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Wireframe Thickness:"), 0.1, 30.0, 0.1, mWireframeThickness, 1, mColorsLayout, 1, 2);
	connect(mWireframeThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setWireframeThickness(double)));
	//vertex thickness
	mVertexThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Vertex Size:"), 0.1, 10.0, 0.5, mVertexThickness, 1, mColorsLayout, 2, 2);
	connect(mVertexThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setVertexThickness(double)));
	//silhouette thickness
	mSilhouetteThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Silhouette Thickness:"), 0.1, 15.0, 0.5, mSilhouetteThickness, 1, mColorsLayout, 3, 2);
	connect(mSilhouetteThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setSilhouetteThickness(double)));
	//SelectedVertex thickness
	mSelectedVertexThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Selected Vertex Size:"), 0.1, 15.0, 0.5, mSelectedVertexThickness, 1, mColorsLayout, 4, 2);
	connect(mSelectedVertexThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setSelectedVertexThickness(double)));
	//SelectedEdge thickness
	mSelectedEdgeThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Selected Edge Thickness:"), 0.1, 15.0, 0.5, mSelectedEdgeThickness, 1, mColorsLayout, 5, 2);
	connect(mSelectedEdgeThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setSelectedEdgeThickness(double)));
	//Normal Size
	mNormalThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Normal Thickness:"), 0.1, 15.0, 0.5, mNormalThickness, 1, mColorsLayout, 6, 2);
	connect(mNormalThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setNormalThickness(double)));
	//SelectedEdge thickness
	mNormalLengthSpinBox = addSpinBoxPreference(QT_TR_NOOP("Normal Length:"), 0.1, 15.0, 0.5, mNormalLength, 1, mColorsLayout, 7, 2);
	connect(mNormalLengthSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setNormalLength(double)));
	//SelectedEdge thickness
	mFaceCentroidThicknessSpinBox = addSpinBoxPreference(QT_TR_NOOP("Face Centroid Thickness:"), 0.1, 15.0, 0.5, mFaceCentroidThickness, 1, mColorsLayout, 8, 2);
	connect(mFaceCentroidThicknessSpinBox, SIGNAL(valueChanged(double)),((MainWindow*)mParent)->getActive(), SLOT(setFaceCentroidThickness(double)));

	//reset button
	mResetColorsButton = inLanguage(new QPushButton, QT_TR_NOOP("Reset"));
	connect(mResetColorsButton,SIGNAL(clicked()),this, SLOT(loadDefaults()));
	// Below both columns: its text can be longer than the number fields are wide
	mColorsLayout->addWidget(mResetColorsButton,14,2,1,2,Qt::AlignRight);
	
	mColorsLayout->setRowStretch(15,17);
	mColorsLayout->setColumnStretch(4,10);

	// mColorsLayout->addStretch(1);
	mColorsTab->setLayout(mColorsLayout);	
	
}

void TopModPreferences::setViewportColor(){
	mViewportColor = chooseColor(mViewportColor, this);
	if (mViewportColor.isValid()){
		((MainWindow*)mParent)->getActive()->setViewportColor(mViewportColor);
		setButtonColor(mViewportColor, mViewportColorButton);
	}
}

void TopModPreferences::setRenderColor(){
	mRenderColor = chooseColor(mRenderColor, this);
	if (mRenderColor.isValid()){
		((MainWindow*)mParent)->getActive()->setRenderColor(mRenderColor);
		setButtonColor(mRenderColor, mRenderColorButton);
	}
}

void TopModPreferences::setCoolLightColor(){
	mCoolLightColor = chooseColor(mCoolLightColor, this);
	if (mCoolLightColor.isValid()){
		((MainWindow*)mParent)->getActive()->setCoolLightColor(mCoolLightColor);
		setButtonColor(mCoolLightColor, mCoolLightColorButton);
	}
}

void TopModPreferences::setWarmLightColor(){
	mWarmLightColor = chooseColor(mWarmLightColor, this);
	if (mWarmLightColor.isValid()){
		((MainWindow*)mParent)->getActive()->setWarmLightColor(mWarmLightColor);
		setButtonColor(mWarmLightColor, mWarmLightColorButton);
	}
}

void TopModPreferences::setWireframeColor(){
	mWireframeColor = chooseColor(mWireframeColor, this);
	if (mWireframeColor.isValid()){
		((MainWindow*)mParent)->getActive()->setWireframeColor(mWireframeColor);
		setButtonColor(mWireframeColor, mWireframeColorButton);
	}
}

void TopModPreferences::setSilhouetteColor(){
	mSilhouetteColor = chooseColor(mSilhouetteColor, this);
	if (mSilhouetteColor.isValid()){
		((MainWindow*)mParent)->getActive()->setSilhouetteColor(mSilhouetteColor);
		setButtonColor(mSilhouetteColor, mSilhouetteColorButton);
	}
}

void TopModPreferences::setPatchBoundaryColor(){
	mPatchBoundaryColor = chooseColor(mPatchBoundaryColor, this);
	if (mPatchBoundaryColor.isValid()){
		// ((MainWindow*)mParent)->getActive()->setPatchBoundaryColor(mPatchBoundaryColor);
		setButtonColor(mPatchBoundaryColor, mPatchBoundaryColorButton);
	}
}

void TopModPreferences::setSelectedVertexColor(){
	mSelectedVertexColor = chooseColor(mSelectedVertexColor, this);
	if (mSelectedVertexColor.isValid()){
		((MainWindow*)mParent)->getActive()->setSelectedVertexColor(mSelectedVertexColor);
		setButtonColor(mSelectedVertexColor, mSelectedVertexColorButton);
	}
}

void TopModPreferences::setSelectedEdgeColor(){
	mSelectedEdgeColor = chooseColor(mSelectedEdgeColor, this);
	if (mSelectedEdgeColor.isValid()){
		((MainWindow*)mParent)->getActive()->setSelectedEdgeColor(mSelectedEdgeColor);
		setButtonColor(mSelectedEdgeColor, mSelectedEdgeColorButton);
	}
}

void TopModPreferences::setSelectedFaceColor(){
	mSelectedFaceColor = chooseColor(mSelectedFaceColor, this);
	if (mSelectedFaceColor.isValid()){
		((MainWindow*)mParent)->getActive()->setSelectedFaceColor(mSelectedFaceColor);
		setButtonColor(mSelectedFaceColor, mSelectedFaceColorButton);
	}
}

void TopModPreferences::setFaceIDBgColor(){
	mFaceIDBgColor = chooseColor(mFaceIDBgColor, this);
	if (mFaceIDBgColor.isValid()){
		((MainWindow*)mParent)->getActive()->setFaceIDBgColor(mFaceIDBgColor);
		setButtonColor(mFaceIDBgColor, mFaceIDBgColorButton);
	}
}

void TopModPreferences::setVertexIDBgColor(){
	mVertexIDBgColor = chooseColor(mVertexIDBgColor, this);
	if (mVertexIDBgColor.isValid()){
		((MainWindow*)mParent)->getActive()->setVertexIDBgColor(mVertexIDBgColor);
		setButtonColor(mVertexIDBgColor, mVertexIDBgColorButton);
	}
}

void TopModPreferences::setEdgeIDBgColor(){
	mEdgeIDBgColor = chooseColor(mEdgeIDBgColor, this);
	if (mEdgeIDBgColor.isValid()){
		((MainWindow*)mParent)->getActive()->setEdgeIDBgColor(mEdgeIDBgColor);
		setButtonColor(mEdgeIDBgColor, mEdgeIDBgColorButton);
	}
}

void TopModPreferences::setNormalColor(){
	mNormalColor = chooseColor(mNormalColor, this);
	if (mNormalColor.isValid()){
		((MainWindow*)mParent)->getActive()->setNormalColor(mNormalColor);
		setButtonColor(mNormalColor, mNormalColorButton);
	}
}

void TopModPreferences::setFaceCentroidColor(){
	mFaceCentroidColor = chooseColor(mFaceCentroidColor, this);
	if (mFaceCentroidColor.isValid()){
		((MainWindow*)mParent)->getActive()->setFaceCentroidColor(mFaceCentroidColor);
		setButtonColor(mFaceCentroidColor, mFaceCentroidColorButton);
	}
}

void TopModPreferences::setSaveDirectory(QString s){
	mSaveDirectory = s;
	mSaveDirectoryLineEdit->setText(s);
}
