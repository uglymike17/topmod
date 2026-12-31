/*
* $Id: SourceFileTemplates.txt,v 1.2 2005/07/28 15:37:03 JiriHnidek Exp www-data $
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
*/

#ifndef _TOPMODPREFERENCES_H
#define _TOPMODPREFERENCES_H
 
#include <QtWidgets>
#include <QTabWidget>
#include <QPushButton>
#include <QSettings>
#include <QWidget>
#include <QDialog>
#include <QBoxLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QColorDialog>
#include <QColor>
#include <QPalette>
#include <QDoubleSpinBox>
#include <QLabel>

#include "MainWindow.hh"
#include "qshortcutdialog.hh"
#include "qshortcutmanager.hh"

class QShortcutDialog;
class QShortcutManager;
class MainWindow;
class ColorButton;

class TopModPreferences : public QDialog {
	Q_OBJECT

private:
	QSettings *mSettings;
	QList<std::pair<QWidget*, const char*>> mTexts;	// what has a text, and that in English
	QTabWidget *mPrefTabs;
	QSize mRoom;	// how large the window can be, if not as the screen
	QWidget *mParent;
	
	QPushButton *mOkButton;
	QPushButton *mCancelButton;
	
	//tab pages
	QWidget *mMainTab;
	QWidget *mColorsTab;
#ifdef WITH_PYTHON
	QWidget *mScriptEditTab;
#endif
	QShortcutDialog *mShortcutsTab;
	QShortcutManager *mShortcutsManager;
	QWidget *mModeTab;
	QButtonGroup *mModeButtons;
	int mModeBefore; // when the window was opened
	
		//COLORS
	
	//viewport color
	QColor mViewportColor, mViewportColorDefault;
	ColorButton *mViewportColorButton;
	
	//Render color
	QColor mRenderColor,mRenderColorDefault;
	ColorButton *mRenderColorButton;
	
	//Cool Light Color
	QColor mCoolLightColor,mCoolLightColorDefault;
	ColorButton *mCoolLightColorButton;
	
	//Warm Light Color
	QColor mWarmLightColor,mWarmLightColorDefault;
	ColorButton *mWarmLightColorButton;
	
	//Wireframe Color
	QColor mWireframeColor,mWireframeColorDefault;
	ColorButton *mWireframeColorButton;
	
	//Silhouette Color
	QColor mSilhouetteColor,mSilhouetteColorDefault;
	ColorButton *mSilhouetteColorButton;

	//FaceCentroid Color
	QColor mFaceCentroidColor, mFaceCentroidColorDefault;
	ColorButton *mFaceCentroidColorButton;

	//Normal Color
	QColor mNormalColor,mNormalColorDefault;
	ColorButton *mNormalColorButton;
	
	//patch boundary color
	QColor mPatchBoundaryColor,mPatchBoundaryColorDefault;
	ColorButton *mPatchBoundaryColorButton;
	
	//light intensity
	double mLightIntensity,mLightIntensityDefault;
	QDoubleSpinBox *mLightIntensitySpinBox;
	
	//wireframe thickness
	double mWireframeThickness,mWireframeThicknessDefault;
	QDoubleSpinBox *mWireframeThicknessSpinBox;
	
	//silhouette thickness
	double mSilhouetteThickness,mSilhouetteThicknessDefault;
	QDoubleSpinBox *mSilhouetteThicknessSpinBox;
	
	//vertex thickness
	double mVertexThickness,mVertexThicknessDefault;
	QDoubleSpinBox *mVertexThicknessSpinBox;

	//Normal thickness
	double mNormalThickness,mNormalThicknessDefault;
	QDoubleSpinBox *mNormalThicknessSpinBox;

	//Normal Length
	double mNormalLength,mNormalLengthDefault;
	QDoubleSpinBox *mNormalLengthSpinBox;

	//face centroid thickness
	double mFaceCentroidThickness,mFaceCentroidThicknessDefault;
	QDoubleSpinBox *mFaceCentroidThicknessSpinBox;

	//selected vertex thickness
	double mSelectedVertexThickness,mSelectedVertexThicknessDefault;
	QDoubleSpinBox *mSelectedVertexThicknessSpinBox;

	//selected edge thickness
	double mSelectedEdgeThickness,mSelectedEdgeThicknessDefault;
	QDoubleSpinBox *mSelectedEdgeThicknessSpinBox;
	
	//selected edge color
	QColor mSelectedEdgeColor,mSelectedEdgeColorDefault;
	ColorButton *mSelectedEdgeColorButton;
	
	//selected vertex color
	QColor mSelectedVertexColor,mSelectedVertexColorDefault;
	ColorButton *mSelectedVertexColorButton;
	
	//selected face color
	QColor mSelectedFaceColor,mSelectedFaceColorDefault;
	ColorButton *mSelectedFaceColorButton;
	
	//vertex id bg color
	QColor mVertexIDBgColor,mVertexIDBgColorDefault;
	ColorButton *mVertexIDBgColorButton;
	
	//face id bg color
	QColor mFaceIDBgColor,mFaceIDBgColorDefault;
	ColorButton *mFaceIDBgColorButton;
	
	//edge id bg color
	QColor mEdgeIDBgColor,mEdgeIDBgColorDefault;
	ColorButton *mEdgeIDBgColorButton;
	
	//reset button
	QPushButton *mResetColorsButton;
	
	//reset camera button
	QPushButton *mResetCameraButton;
	
	//camera nearplane/farplane/fov
	QDoubleSpinBox *mCameraFovSpinBox,*mCameraNearPlaneSpinBox,*mCameraFarPlaneSpinBox;
	float mCameraFov,mCameraFovDefault;
	float mCameraNearPlane,mCameraNearPlaneDefault;
	float mCameraFarPlane,mCameraFarPlaneDefault;	
	
	QCheckBox *mAutoSaveCheckBox;
	QCheckBox *mIncrementalSaveCheckBox;
	bool mIncrementalSave, mIncrementalSaveDefault;
	QDoubleSpinBox *mAutoSaveDelaySpinBox;
	int mAutoSaveDelay, mAutoSaveDelayDefault;
	bool mAutoSave, mAutoSaveDefault;
	QLineEdit *mSaveDirectoryLineEdit;
	QLabel *mSaveDirectoryLabel;
	QString mSaveDirectory,mSaveDirectoryDefault;
	QDoubleSpinBox *mIncrementalSaveMaxSpinBox;
	int mIncrementalSaveMax, mIncrementalSaveMaxDefault;
	
	QCheckBox *mCommandCompleterIndexToggle;
	bool mCommandCompleterIndex,mCommandCompleterIndexDefault;

	QCheckBox *mSingleClickExtrudeCheckBox;
	bool mSingleClickExtrude, mSingleClickExtrudeDefault;
	
public:
	TopModPreferences(QSettings *settings, QShortcutManager *sm, QWidget *parent = 0 );
	~TopModPreferences();
	
	int display();
	void setRoom(const QSize& room) { mRoom = room; } // instead of the screen's, for the tests
	void readSettings();
	void setSaveDirectory(QString s);

protected:
	void changeEvent(QEvent *event) override;
	void retranslateUi();
	void fitTexts();
	QWidget *pageOf(const QWidget *contents) const;
	template <class T> T *inLanguage(T *widget, const char *text);
	void createTabs();
	void setupColors();
	void setupMain();
	void setupMode();
	ColorButton* addColorPreference(const char *text, QColor color, QGridLayout *layout, int row, int col);
	void setButtonColor(QColor color, ColorButton *button);
	QDoubleSpinBox* addSpinBoxPreference(const char *text, double low, double high, double step, double value, int decimals, QGridLayout *layout, int row, int col);
	
	
public slots:

	void saveSettings();
	void discardSettings();
	void reject() override;

	void setViewportColor();
	void setRenderColor();
	void setCoolLightColor();
	void setWarmLightColor();
	void setWireframeColor();
	void setSilhouetteColor();
	void setPatchBoundaryColor();
	void setSelectedVertexColor();
	void setSelectedEdgeColor();
	void setSelectedFaceColor();
	void setVertexIDBgColor();
	void setFaceIDBgColor();
	void setEdgeIDBgColor();
	void setNormalColor();
	void setFaceCentroidColor();

	void loadDefaults();

};

#endif
