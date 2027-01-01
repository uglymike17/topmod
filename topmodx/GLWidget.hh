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
*/

#ifndef _GL_WIDGET_H
#define _GL_WIDGET_H

#include <vector>

#include <memory>

#include <QWidget>
#include <QPainter>
#include <QCursor>

#include <QBrush>
#include <QImage>
#include <QPen>

#include <QApplication>
#include <QKeyEvent>
#include <QFont>
#include <QPushButton>
#include <QSurfaceFormat>
#include <QTimer>

#include <DLFLObject.hh>
#include "DLFLRenderer.hh"
#include "TMPatchObject.hh"

#include "DLFLLighting.hh"
#include <Light.hh>
#include <SpotLight.hh>
#include <PointLight.hh>
#include <AmbientLight.hh>

#include "Camera3.hh"
#include "ShaderDrawing.hh"
#include "ViewSurface.hh"


using namespace DLFL;


class QCursor;
class QImage;

#include "DLFLLocator.hh"     // brianb

//extern DLFLVertexPtrArray DLFLObject::sel_vptr_array; // List of selected DLFLVertex pointers
//extern DLFLEdgePtrArray DLFLObject::sel_eptr_array; // List of selected DLFLEdge pointers
//extern DLFLFacePtrArray DLFLObject::sel_fptr_array; // List of selected DLFLFace pointers
//extern DLFLFaceVertexPtrArray DLFLObject::sel_fvptr_array; // List of selected DLFLFaceVertex pointers

class DrawingTests;
class RhiTests;
class QOpenGLContext;

// The 3D view: the camera, the mouse, the picking and what QPainter draws on top of the
// model. It draws on a ViewSurface, a widget that covers all of it and leaves the mouse
// to it: that is a QOpenGLWidget, or with QRhi a QRhiWidget.
class GLWidget : public QWidget {
	Q_OBJECT        // must include this if you use Qt signals/slots
	friend class ::DrawingTests; // which shows the same in two views
	friend class ::RhiTests;
	friend class GLSurface;
	friend class RhiSurface;

signals :
	void normalsRecomputed(); //!< As after each tool that has moved the points of the model

public :
	
	GLWidget(	int w, int h , DLFLRendererPtr rp, QColor color, QColor vcolor, DLFLObjectPtr op, QWidget * parent = 0 );

	~GLWidget( );

	// The light that the program starts with, which is the default in Preferences too:
	// warm (1, 1, 0.6) and cool (0.2, 0.2, 0.4)
	static QColor startWarmLight() { return QColor(255,255,153); }
	static QColor startCoolLight() { return QColor(51,51,102); }
	static constexpr double startLightIntensity = 2.0;

	public slots :

	// void toggleFullScreen( ); //not needed anymore... moved to main window
	void update() { repaint(); };
	// At once
	void repaint() { mSurface->widget()->repaint(); }
	// void switchTo(VPView view);

		//set lighting colors... warm and cool
	void setWarmLightColor(QColor c);
	void setCoolLightColor(QColor c);
	void setLightIntensity(double i);

	//setters for properties inside DLFLRenderer
	void setRenderColor(QColor c);
	
	void setViewportColor(QColor c){ mViewportColor = c; redraw(); };
	void setWireframeColor(QColor c){ if(renderer) renderer->setWireframeColor(c); redraw(); };
	void setSilhouetteColor(QColor c){ if( renderer ) renderer->setSilhouetteColor(c); redraw(); };
	void setWireframeThickness(double t){	if( renderer ) renderer->setWireframeThickness(t); redraw(); };
	void setVertexThickness(double t){ if( renderer ) renderer->setVertexThickness(t); redraw(); };
	void setSilhouetteThickness(double t){ if( renderer ) renderer->setSilhouetteThickness(t); redraw(); };
	void setNormalColor(QColor c){ if( renderer ) renderer->setNormalColor(c); redraw(); };
	void setFaceCentroidColor(QColor c){ if( renderer ) renderer->setFaceCentroidColor(c); redraw(); };
	void setFaceCentroidThickness(double t){ if( renderer ) renderer->setFaceCentroidThickness(t); redraw(); };
	void setNormalThickness(double t){ if( renderer ) renderer->setNormalThickness(t); redraw(); };
	void setNormalLength(double l){ if( renderer ) renderer->setNormalLength(l); redraw(); };

	//setters for properties in glwidget... always call redraw()
	void setSelectedVertexThickness(double t){ mSelectedVertexThickness = t; redraw(); };
	void setSelectedEdgeThickness(double t){ mSelectedEdgeThickness = t; redraw(); };
	void setSelectedEdgeColor(QColor c){ mSelectedEdgeColor = c; redraw(); };
	void setSelectedFaceColor(QColor c){ mSelectedFaceColor = c; redraw(); };
	void setSelectedVertexColor(QColor c){ mSelectedVertexColor = c; redraw(); };
	void setVertexIDBgColor(QColor c){ mVertexIDBgColor = c; redraw(); };
	void setFaceIDBgColor(QColor c){ mFaceIDBgColor = c; redraw(); };
	void setEdgeIDBgColor(QColor c){ mEdgeIDBgColor = c; redraw(); };	

	inline void setLightPosition(Vector3d p){ plight.position = p; };

	void setNearPlane(double n) { mCamera->setNearPlane(n); redraw(); };
	void setFarPlane(double f){ mCamera->setFarPlane(f); redraw(); };
	void setFOV(double fov){ mCamera->setFOV(fov); redraw(); };
	
	void zoomIn(){ mCamera->HandleMouseWheel(100, width(),height()); cameraMoved(); };
	void zoomOut(){ mCamera->HandleMouseWheel(-100, width(),height()); cameraMoved(); };
	
		//compute lighting and normals functions now moved here from MainWindow
	void recomputeNormals(); // emits normalsRecomputed()
	void recomputeLighting();
	void recomputePatches();	

	void toggleHUD() {
		mShowHUD = !mShowHUD;
		this->repaint();
	}


	void toggleAntialiasing(){
		// std::cout<< mAntialiasing << "\n";
		mAntialiasing = !mAntialiasing;
		// std::cout << mAntialiasing << "\n";
		renderer->toggleAntialiasing();
		repaint();
	}

			// Toggle wireframe
	void toggleWireframe(void) {
		if ( renderer ) renderer->toggleWireframe();
		this->repaint();
	}

			// Toggle silhouette
	void toggleSilhouette(void) {
		if ( renderer ) renderer->toggleSilhouette();
		this->repaint();

	}

			// Toggle vertices
	void toggleVertices(void) {
		if ( renderer ) renderer->toggleVertices();
		this->repaint();
	}

	void toggleFaceIDs( ) {
		mShowFaceIDs = !mShowFaceIDs;
		this->repaint();
	}

	void toggleEdgeIDs( ) {
		mShowEdgeIDs = !mShowEdgeIDs;
		this->repaint();
	}

	void toggleVertexIDs( ) {
		mShowVertexIDs = !mShowVertexIDs;
		this->repaint();
	}

	void toggleSelectedIDs( ) {
		mShowSelectedIDs = !mShowSelectedIDs;
		this->repaint();
	}

	void toggleBrush( ) {
		mShowBrush = !mShowBrush;
		this->repaint();
	}

	void toggleSelectionWindow( ) {
		mShowSelectionWindow = !mShowSelectionWindow;
		this->repaint();
	}

	void showSelectionWindow( ) {
		mShowSelectionWindow = true;
		this->repaint();
	}

	void hideSelectionWindow( ) {
		mShowSelectionWindow = false;
		this->repaint();
	}
	
	void setSelectionWindowStartX(double x){
		mSelectionWindowStartX = x;
	}

	void setSelectionWindowStartY(double y){
		mSelectionWindowStartY = y;
	}

	void showBrush( ) {
		mShowBrush = true;
		setCursor(Qt::BlankCursor);
		this->repaint();
	}

	void hideBrush( ) {
		mShowBrush = false;
		setCursor(Qt::ArrowCursor);
		this->repaint();
	}

	bool isBrushVisible(){ return mShowBrush; }

			// Toggle object orientation
	void toggleObjectOrientation(void) {
		if ( renderer ) renderer->toggleObjectOrientation();
		this->repaint();

	}

	void toggleNormals(void) {
		if ( renderer ) renderer->toggleFaceNormals();
		this->repaint();
	}

	void toggleFaceCentroids(void) {
		if ( renderer ) renderer->toggleFaceCentroids();
		this->repaint();
	}

	void selectAllFaces(){
		clearSelectedFaces();
		object->getFaces(object->sel_fptr_array);
		repaint();
	}

	void selectAllEdges(){
		clearSelectedEdges();
		object->getEdges(object->sel_eptr_array);
		repaint();
	}

	void selectAllVertices(){
		clearSelectedVertices();
		object->getVertices(object->sel_vptr_array);
		repaint();
	}

	void selectAllFaceVertices(){
		clearSelectedFaceVertices();
		// object->getVertices(object->sel_vptr_array);
		repaint();
	}
	
	void selectInverseFaces(){
		DLFLFacePtrArray fparray;
		std::vector<DLFLFacePtr>::iterator it;
		object->getFaces(fparray);
		for (it = fparray.begin(); it != fparray.end(); it++){
			if (!isSelected(*it)){
				addToSelection(*it);
			}
			else clearSelectedFace(*it);
		}
		repaint();
	}

	void selectInverseEdges(){
		DLFLEdgePtrArray eparray;
		std::vector<DLFLEdgePtr>::iterator it;
		object->getEdges(eparray);
		for (it = eparray.begin(); it != eparray.end(); it++){
			if (!isSelected(*it)){
				addToSelection(*it);
			}
			else clearSelectedEdge(*it);
		}
		repaint();
	}

	void selectInverseVertices(){
		DLFLVertexPtrArray vparray;
		std::vector<DLFLVertexPtr>::iterator it;
		object->getVertices(vparray);
		for (it = vparray.begin(); it != vparray.end(); it++){
			if (!isSelected(*it)){
				addToSelection(*it);
			}
			else clearSelectedVertex(*it);
		}
		repaint();
	}
		//maybe this isn't necessary? ??
	void selectInverseFaceVertices(){
		// DLFLFaceVertexPtrArray fvparray;
		// vector<DLFLFaceVertexPtr>::iterator it;
		// object->getFaceVertices(fvparray);
		// for (it = fvparray.begin(); it != fvparray.end(); it++){
		// 	if (!isSelected(*it)){
		// 		addToSelection(*it);
		// 	}
		// 	else clearSelectedFaceVertex(*it);
		// }
		// repaint();
	}
	
		// Toggle grid display on/off
	void toggleGrid(void) {
			// if ( showgrid == true ) showgrid = false;
	// 	    else showgrid = true;
	// 			this->repaint();
	}

		// Toggle axis display on/off
	void toggleAxes(void) {
		if ( showaxes == true ) showaxes = false;
		else showaxes = true;
		this->repaint();
	}

	protected :

	void initializeGL( );
	void releaseGL( );
	void paintGL( );

	void drawText( int width, int height );
	void drawIDs( QPainter *painter, const GLdouble *model, const GLdouble *proj, const GLint	*view);
	void drawSelectedIDs( QPainter *painter, const GLdouble *model, const GLdouble *proj, const GLint	*view);
	void drawHUD(QPainter *painter);
	void drawBrush(QPainter *painter);
	void drawSelectionWindow(QPainter *painter);
	// What QPainter draws on top of the model, and whether that is anything
	void drawOverlays(QPainter *painter);
	bool hasOverlays() const;
	void resizeEvent(QResizeEvent *event) override;

	void setupViewport(int width, int height);


	// void showEvent(QShowEvent *event);

	// void paintOverlayGL();
	// void initializeOverlayGL();
	// void resizeOverlayGL(int width, int height);

	bool mIsFullScreen;
	bool mShowFaceIDs;
	bool mShowVertexIDs;
	bool mShowEdgeIDs;
	bool mShowSelectedIDs;
	bool mShowFaceVertexIDs;
	bool mShowHUD;
	bool mShowBrush;
	bool mShowSelectionWindow;
	bool mAntialiasing;
	int mBrushStartX;
	
	//temporarily disable object rendering
	bool renderObject;

		// Selection lists - these are shared by all viewports
	static DLFLLocatorPtrArray sel_lptr_array; // List of selected DLFLLocator pointers  // brianb  
  //static DLFLVertexPtrArray sel_vptr_array; // List of selected DLFLVertex pointers
  //static DLFLEdgePtrArray sel_eptr_array; // List of selected DLFLEdge pointers
  //static DLFLFacePtrArray sel_fptr_array; // List of selected DLFLFace pointers
  //static DLFLFaceVertexPtrArray sel_fvptr_array; // List of selected DLFLFaceVertex pointers

	// Viewport viewport;                     // Viewport for the window
	PerspCamera *mCamera;											//new camera originally from Don House and Chris Root, modified by Stuart and then Dave

		// Each viewport will have its own object to display. But since only
		// the pointer is stored, different viewports can share the same object.
	DLFLObjectPtr object;	                 // Pointer to DLFLObjec
	TMPatchObjectPtr patchObject; // The Patch Object associated with object

		// Each viewport will have its own renderer. But since only the pointer
		// is stored different viewports can share the same renderer object.
	DLFLRendererPtr renderer;
	
		//light is now a member of Glwidget instead of MainWindow
	PointLight plight;

		// Each viewport will have its own grid
	// Grid grid;                                        // Display grid

	// Default Locator object // brianb
	DLFLLocatorPtr locatorPtr;

		// Boolean flags - these are viewport specific
	bool showgrid;                           // Should grid be shown?
	bool showaxes;                           // Should axes be shown?

	QImage image;

	public :

	inline TMPatchObjectPtr patchobject( ) { return patchObject; };

	QCursor *cursor;
	void redraw();
	
	double getBrushSize(){ return mBrushSize;}
	void setBrushSize(double s){ mBrushSize = max(2.0,min(200.0,s)); repaint();	}

	inline void resetCamera(){ mCamera->Reset(); };
	// The whole model fills most of the view, seen from the same direction
	void frame(const std::vector<Vector3d>& points){ mCamera->frame(points, width(), height(), 0.8); redraw(); }
	// Viewport* getViewport() // brianb
	// {
	// 	return &viewport;
	// }
	
	void setRenderingEnabled(bool b){ renderObject = b; };
	
	QString modeString() const { return mModeString; }
	void setModeString(QString s){
		mModeString = s;
	}

	QString extrusionModeString() const { return mExtrusionModeString; }
	void setExtrusionModeString(QString s){
		mExtrusionModeString = s;
	}
	
	QString remeshingSchemeString() const { return mRemeshingSchemeString; }
	void setRemeshingSchemeString(QString s){
		mRemeshingSchemeString = s;
	}

	void setSelectionMaskString(QString s){
		mSelectionMaskString = s;
	}
	QString getSelectionMaskString() { return mSelectionMaskString; }
	// The four lines about the modes in the corner of the view, in the language of the menus
	QString modeTexts() const;
	
	void resetLocator() // brianb
	{
		locatorPtr->setActiveVertex(NULL);
	}

		//--- Initialize the selection lists ---//
	void initializeSelectionLists(int num) {
				// Reserves memory for the arrays to avoid reallocation
				// It is not mandatory to call this function, but recommended
		object->sel_vptr_array.reserve(num);
		object->sel_eptr_array.reserve(num);
		object->sel_fptr_array.reserve(num);
		object->sel_fvptr_array.reserve(num);
		sel_lptr_array.reserve(num); // brianb
	}

		//--- Add items to the selection lists - check for NULL pointers ---//
	void addToSelection(DLFLLocatorPtr lp) // brianb
	{
		if ( lp ) sel_lptr_array.push_back(lp);
	}

	void addToSelection(DLFLVertexPtr vp) {
		if ( vp ) object->sel_vptr_array.push_back(vp);
	}

	void addToSelection(DLFLEdgePtr ep) {
		if ( ep ) object->sel_eptr_array.push_back(ep);
	}

	void addToSelection(DLFLFacePtr fp) {
		if ( fp ) object->sel_fptr_array.push_back(fp);
	}

	void addToSelection(DLFLFaceVertexPtr fvp) {
		if ( fvp ) object->sel_fvptr_array.push_back(fvp);
	}

		//--- Check if given item is there in the selection list ---//
			//--- Check if given item is there in the selection list ---//
	static bool isSelected(DLFLLocatorPtr vp)
	{
		bool found = false;
		if ( vp )
		{
			for (size_t i=0; i < sel_lptr_array.size(); ++i)
				if ( sel_lptr_array[i] == vp )
			{
				found = true; break;
			}
		}
		return found;
	}

	bool isSelected(DLFLVertexPtr vp) {
		bool found = false;
		if ( vp )
		{
			for (uint i=0; i < object->sel_vptr_array.size(); ++i)
				if ( object->sel_vptr_array[i] == vp )
			{
				found = true; break;
			}
		}
		return found;
	}

	bool isSelected(DLFLEdgePtr ep) {
		bool found = false;
		if ( ep )
		{
			for (uint i=0; i < object->sel_eptr_array.size(); ++i)
				if ( object->sel_eptr_array[i] == ep )
			{
				found = true; break;
			}
		}
		return found;
	}

	bool isSelected(DLFLFacePtr fp) {
		bool found = false;
		if ( fp )
		{
			for (uint i=0; i < object->sel_fptr_array.size(); ++i)
				if ( object->sel_fptr_array[i] == fp )
			{
				found = true; break;
			}
		}
		return found;
	}

	bool isSelected(DLFLFaceVertexPtr fvp) {
		bool found = false;
		if ( fvp )
		{
			for (uint i=0; i < object->sel_fvptr_array.size(); ++i)
				if ( object->sel_fvptr_array[i] == fvp )
			{
				found = true; break;
			}
		}
		return found;
	}

		//--- Set the selected item at given index ---//
		//--- If size of array is smaller than index item will be added to end of array ---//
	void setSelectedLocator(int index, DLFLLocatorPtr vp) // brianb
	{
		if ( vp && index >= 0 )
		{
			if ( (uint) index < sel_lptr_array.size() ) sel_lptr_array[index] = vp;
			else sel_lptr_array.push_back(vp);
		}
	}

	void setSelectedVertex(int index, DLFLVertexPtr vp) {
		if ( vp && index >= 0 )
		{
			if ( (uint) index < object->sel_vptr_array.size() ) object->sel_vptr_array[index] = vp;
			else object->sel_vptr_array.push_back(vp);
		}
	}

	void setSelectedEdge(int index, DLFLEdgePtr ep) {
		if ( ep && index >= 0 )
		{
			if ( (uint) index < object->sel_eptr_array.size() ) object->sel_eptr_array[index] = ep;
			else object->sel_eptr_array.push_back(ep);
		}
	}

	void setSelectedFace(int index, DLFLFacePtr fp) {
		if ( fp && index >= 0 )
		{
			if ( (uint) index < object->sel_fptr_array.size() ) object->sel_fptr_array[index] = fp;
			else object->sel_fptr_array.push_back(fp);
		}
	}

	void setSelectedFaceVertex(int index, DLFLFaceVertexPtr fvp) {
		if ( fvp && index >= 0 )
		{
			if ( (uint) index < object->sel_fvptr_array.size() ) object->sel_fvptr_array[index] = fvp;
			else object->sel_fvptr_array.push_back(fvp);
		}
	}

	void setSelectedVertex(DLFLVertexPtr vp) {
		if ( vp )
		{
			if (!isSelected(vp)){
				// if ( (uint) index < object->sel_vptr_array.size() ) object->sel_vptr_array[index] = vp;
				object->sel_vptr_array.push_back(vp);
			}
		}
	}

	void setSelectedEdge(DLFLEdgePtr ep) {
		if ( ep )
		{
			if (!isSelected(ep)){
				// if ( (uint) index < object->sel_eptr_array.size() ) object->sel_eptr_array[index] = ep;
				 object->sel_eptr_array.push_back(ep);
			}
		}
	}

	void setSelectedFace(DLFLFacePtr fp) {
		if ( fp )
		{
			if (!isSelected(fp)){
				// if ( (uint) index < object->sel_fptr_array.size() ) object->sel_fptr_array[index] = fp;
				object->sel_fptr_array.push_back(fp);
			}
		}
	}

	void setSelectedFaceVertex(DLFLFaceVertexPtr fvp) {
		if ( fvp )
		{
			if (!isSelected(fvp)){
				// if ( (uint) index < object->sel_fvptr_array.size() ) object->sel_fvptr_array[index] = fvp;
				object->sel_fvptr_array.push_back(fvp);
			}
		}
	}

		//--- Return the selected items at given index ---//
	DLFLLocatorPtr getLocatorPtr() const  // brianb
	{
		return locatorPtr;
	}

	static DLFLLocatorPtr getSelectedLocator(size_t index) // brianb
	{
		if ( index < sel_lptr_array.size() ) return sel_lptr_array[index];
		return NULL;
	}

	DLFLVertexPtr getSelectedVertex(size_t index) {
		if ( index < object->sel_vptr_array.size() ) return object->sel_vptr_array[index];
		return NULL;
	}

	DLFLEdgePtr getSelectedEdge(size_t index) {
		if ( index < object->sel_eptr_array.size() ) return object->sel_eptr_array[index];
		return NULL;
	}

	DLFLFacePtr getSelectedFace(size_t index) {
		if ( index < object->sel_fptr_array.size() ) return object->sel_fptr_array[index];
		return NULL;
	}

	DLFLFacePtrArray getSelectedFaces() {
		return object->sel_fptr_array;
	}

	DLFLVertexPtrArray getSelectedVertices() {
		return object->sel_vptr_array;
	}

	DLFLEdgePtrArray getSelectedEdges() {
		return object->sel_eptr_array;
	}

	DLFLFaceVertexPtrArray getSelectedCorners() {
		return object->sel_fvptr_array;
	}

	DLFLFaceVertexPtr getSelectedFaceVertex(size_t index) {
		if ( index < object->sel_fvptr_array.size() ) return object->sel_fvptr_array[index];
		return NULL;
	}

		//--- Find the number of items in the selection lists ---//
	static size_t numSelectedLocators(void) { // brianb
		return sel_lptr_array.size();
}

size_t numSelectedVertices(void) {
	return object->sel_vptr_array.size();
}

size_t numSelectedEdges(void) {
	return object->sel_eptr_array.size();
}

size_t numSelectedFaces(void) {
	return object->sel_fptr_array.size();
}

size_t numSelectedCorners(void) {
	return object->sel_fvptr_array.size();
}

		//--- Clear individual selection lists ---//
static void clearSelectedLocators(void) {
	sel_lptr_array.clear();
}

void clearSelectedVertices(void) {
	object->sel_vptr_array.clear();
}

void clearSelectedEdges(void) {
	object->sel_eptr_array.clear();
}

void clearSelectedFaces(void) {
	object->sel_fptr_array.clear();
}

void clearSelectedCorners(void) {
	object->sel_fvptr_array.clear();
}

void clearSelectedFace(DLFLFacePtr fp){
	std::vector<DLFLFacePtr>::iterator fiterator;
	for(fiterator = object->sel_fptr_array.begin(); fiterator != object->sel_fptr_array.end(); fiterator++) {
		if (fp == *fiterator){
			// delete fp;
			object->sel_fptr_array.erase(fiterator);
			return;
		}
	}
}

void clearSelectedEdge(DLFLEdgePtr ep){
	std::vector<DLFLEdgePtr>::iterator it;
	for(it = object->sel_eptr_array.begin(); it != object->sel_eptr_array.end(); it++) {
		if (ep == *it){
			object->sel_eptr_array.erase(it);
			return;
		}
	}
}

void clearSelectedVertex(DLFLVertexPtr vp){
	std::vector<DLFLVertexPtr>::iterator it;
	for(it = object->sel_vptr_array.begin(); it != object->sel_vptr_array.end(); it++) {
		if (vp == *it){
			object->sel_vptr_array.erase(it);
			return;
		}
	}
}

void clearSelectedFaceVertex(DLFLFaceVertexPtr fvp){
	std::vector<DLFLFaceVertexPtr>::iterator it;
	for(it = object->sel_fvptr_array.begin(); it != object->sel_fvptr_array.end(); it++) {
		if (fvp == *it){
			object->sel_fvptr_array.erase(it);
			return;
		}
	}
}

void clearSelectedFaceVertices(void) {
	object->sel_fvptr_array.clear();
}

		// Reset all selection lists
void clearSelected(void) {
	sel_lptr_array.clear(); // brianb
	// The vertex being edited may be gone with the old mesh
	resetLocator();
	object->sel_vptr_array.clear();
	object->sel_eptr_array.clear();
	object->sel_fptr_array.clear();
	object->sel_fvptr_array.clear();
}

		// Subroutine to translate FLTK events to Viewport events
// static VPMouseEvent translateEvent(QMouseEvent *event) {
// 			// QMessageBox::about(NULL, tr("About TopMod27"),tr("%1").arg(event->type()));
// 	return ( (event->type() == 2/*QEvent::mouseButtonPress*/) ? VPPush :
// 	( (event->type() == 3/*QEvent::mouseButtonRelease*/) ? VPRelease :
// 	( (event->type() == 5/*QEvent::mouseMove*/) ? VPDrag : VPUnknown ) ) );
// }

		// For a new model. Its patches are made when something needs them.
	void createPatchObject( ) {
		delete patchObject;
		patchObject = new TMPatchObject( object->getID() );
	};

	// Makes the curved patches and their light if the model has changed since the last
	// time. To call before something uses them. Returns whether it has made them.
	bool makePatches( );
	bool showsPatches( ) const { return renderer && renderer->surface() == DLFLRenderer::Patches; }

		// Set the renderer for this viewport
void setRenderer(DLFLRendererPtr rp) {
	renderer = rp;
	if ( patchObject && !showsPatches() ) patchObject->setOld();
	renderer->setState();
	this->repaint();
}

DLFLRendererPtr getRenderer(){
	return renderer;
}

		// Set the render flags
void setRenderFlags(int rflags) {
	if ( renderer ) renderer->setRenderFlags(rflags);
	this->repaint();
}

		// Get the render flags
int getRenderFlags(void) const {
	if ( renderer )
		return renderer->getRenderFlags();
	return -1;
}

	// Subroutines for selecting Vertices, Edges, Faces and FaceVertices (Corners)
// The camera of this view as matrices, for gluProject and gluUnProject. Window
// coordinates are those of the widget, with y upwards from the bottom.
void getView(GLdouble model[16], GLdouble proj[16], GLint view[4]);

// Draws and picks in another way from now on, or with NULL in the usual one. The
// caller keeps it, and it must outlive its use here.
void setDrawing(ViewDrawing *drawing);
ViewDrawing *getDrawing() const { return mDrawing; }

// What the view needs from OpenGL: with newDrawing the core profile of 3.3, for
// ShaderDrawing, otherwise 2.1, for FixedDrawing. It has to be set as the default
// before the application object is made. The view then draws with whatever suits
// the context that it got.
static QSurfaceFormat surfaceFormat(bool newDrawing);
// To call once, after the application object is made and before the first window:
// if the default is a core profile that this computer doesn't have, it becomes the
// format for FixedDrawing. What Qt gives instead of a core profile needn't have the
// functions that FixedDrawing uses: on Linux it can be a core profile of an older
// version, and on macOS only the legacy profile has them.
static void settleFormat();

// The usual drawing on macOS, and elsewhere that of --qrhi: the views that are made from
// now on draw with QRhi, that is with Metal, Direct3D 11 or OpenGL. A window can only use one of them, so this is chosen once, for
// all views, instead of settleFormat(). Returns false if this computer or this build of
// TopMod27 can't, and says why; the views then draw with OpenGL itself.
static bool useRhi(QString *why);
static bool usesRhi() { return sUsesRhi; }

// The surface that the view draws on. Without OpenGL the first four do nothing.
bool isValid() const { return mSurface->isValid(); }
void makeCurrent() { mSurface->makeCurrent(); }
void doneCurrent() { mSurface->doneCurrent(); }
QOpenGLContext *context() const { return mSurface->context(); }
// The view as it looks now, with everything on top of the model
QImage grabFramebuffer() { return mSurface->grab(); }

// What is shown now, for the drawing and the picking
ViewScene scene() const;

private :
static bool sUsesRhi;
std::unique_ptr<ViewSurface> mSurface;
CalculatedPicking mFixedDrawing;
ShaderDrawing mShaderDrawing;
ViewDrawing *mUsualDrawing = &mFixedDrawing; // the one of these two that suits the context
ViewDrawing *mDrawing = mUsualDrawing;
bool mOnlyCameraMoved = false;               // since the last picture
bool mLookNeeded = false;                    // something else was to be drawn since then
QTimer mLookAgain;
void cameraMoved();
void makePatchesToDraw();
PickArea pickArea(int mx, int my, int w, int h);

public :
DLFLLocatorPtr selectLocator(int mx, int my, int w=10, int h=10);  // brianb
DLFLVertexPtr selectVertex(int mx, int my, int w=30, int h=30);
DLFLVertexPtrArray selectVertices(int mx, int my, int w=30, int h=30);
DLFLEdgePtr selectEdge(int mx, int my, int w=10, int h=10);
DLFLEdgePtrArray selectEdges(int mx, int my, int w=10, int h=10);
DLFLFacePtr selectFace(int mx, int my, int w=2, int h=2);
DLFLFacePtrArray selectFaces(int mx, int my, int w=2, int h=2);
DLFLFacePtr deselectFaces(int mx, int my, int w=2, int h=2);
// DLFLFacePtrArray selectFaces(int mx, int my);
// DLFLFacePtrArray deselectFaces(int mx, int my);
DLFLFaceVertexPtr selectFaceVertex(DLFLFacePtr fp, int mx, int my, int w=40, int h=40);
DLFLFaceVertexPtrArray selectFaceVertices(DLFLFacePtr fp, int mx, int my, int w=40, int h=40);

	// Event handler for the viewport. handles only mouse events when glwidget has focus
	// which relate to navigational controls (the middle button, or ALT + push/drag/release)
void mouseMoveEvent(QMouseEvent *event) override;
void mousePressEvent(QMouseEvent *event) override;
void mouseReleaseEvent(QMouseEvent *event) override;
void wheelEvent(QWheelEvent *event) override;
bool eventFilter(QObject *watched, QEvent *event) override;

// void keyPressEvent(QKeyEvent *event);
// void keyReleaseEvent(QKeyEvent *event);

private :
QColor mGlobalAmbient;
QColor mRenderColor;
QColor mViewportColor;

QColor mWireframeColor;
QColor mSilhouetteColor;
double mWireframeThickness;
double mSilhouetteThickness;
double mVertexThickness;

QColor mVertexIDColor;
QColor mEdgeIDColor;
QColor mFaceIDColor;
QColor mVertexIDBgColor;
QColor mEdgeIDBgColor;
QColor mFaceIDBgColor;

QColor mSelectedVertexColor;
double mSelectedVertexThickness;
QColor mSelectedFaceColor;
QColor mSelectedEdgeColor;
double mSelectedEdgeThickness;

// The button that moves the camera, from its press to its release
Qt::MouseButton mCameraButton;

double mBrushSize;
double mStartDragX;
double mStartDragY;
double mSelectionWindowStartX;
double mSelectionWindowStartY;

QColor mXAxisColor;
QColor mYAxisColor;
QColor mZAxisColor;

QWidget *mParent;
QString mModeString, mRemeshingSchemeString, mSelectionMaskString, mExtrusionModeString;

};

#endif 
