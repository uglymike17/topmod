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

#include "GLWidget.hh"
#include "include/TexturedRenderer.hh"
#ifdef TOPMOD_QRHI
#include "RhiSurface.hh"
#endif

#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLWidget>
#include <algorithm>

/*!
  \ingroup gui
  @{
	
  \class GLWidget
  \brief The OpenGL viewport.
	
  \note also handles selection 
	
  \see GLWidget
*/

DLFLLocatorPtrArray GLWidget::sel_lptr_array;
/*DLFLVertexPtrArray GLWidget::sel_vptr_array;
  DLFLEdgePtrArray GLWidget::sel_eptr_array;
  DLFLFacePtrArray GLWidget::sel_fptr_array;
  DLFLFaceVertexPtrArray GLWidget::sel_fvptr_array;
  extern DLFLVertexPtrArray DLFLObject::sel_vptr_array; // List of selected DLFLVertex pointers
  extern DLFLEdgePtrArray DLFLObject::sel_eptr_array; // List of selected DLFLEdge pointers
  extern DLFLFacePtrArray DLFLObject::sel_fptr_array; // List of selected DLFLFace pointers
  extern DLFLFaceVertexPtrArray DLFLObject::sel_fvptr_array; // List of selected DLFLFaceVertex pointers
*/
// QGLContext *cx;
// QGLFormat f;
// f.setStereo( TRUE );
// QGLFormat::setDefaultFormat( f );
// cx->setFormat( f );
// if ( !cx->create() )
// // printf("FALSE \n");
// QMessageBox::about(this, tr("false"),tr("false"));
// if ( !cx->format().stereo() )
// 
// // 			QMessageBox::about(this, tr("false"),tr("false"));
// QGLFormat f;
// f.setStereo(true);
// QGLContext *cx = new QGLContext(f);
// // cx->setFormat(f);
// if (!cx->create())
// exit(0); // no OpenGL support, or cannot render on the specified paintdevice
// if (!cx->format().stereo())
// exit(0); // could not create stereo context

// The usual surface
class GLSurface : public QOpenGLWidget, public ViewSurface {
  GLWidget& view;
protected:
  void initializeGL() override { view.initializeGL(); }
  void paintGL() override { view.paintGL(); }
public:
  explicit GLSurface(GLWidget& v) : QOpenGLWidget(&v), view(v) {}
  QWidget *widget() override { return this; }
  bool isValid() const override { return QOpenGLWidget::isValid(); }
  void makeCurrent() override { QOpenGLWidget::makeCurrent(); }
  void doneCurrent() override { QOpenGLWidget::doneCurrent(); }
  QOpenGLContext *context() const override { return QOpenGLWidget::context(); }
  QImage grab() override { return QOpenGLWidget::grabFramebuffer(); }
};

bool GLWidget::sUsesRhi = false;

bool GLWidget::useRhi(QString *why) {
#ifdef TOPMOD_QRHI
  const bool withOpenGL = RhiSurface::usualApi() == QRhiWidget::Api::OpenGL;
  if ( withOpenGL ) settleFormat();
  sUsesRhi = RhiSurface::isPossible(RhiSurface::usualApi(), why);
  if ( sUsesRhi || withOpenGL ) return sUsesRhi;
#else
  *why = "this TopMod27 was built without QRhi, which takes Qt 6.7 or newer with Qt Shader Tools";
#endif
  settleFormat();
  return false;
}

GLWidget::GLWidget(int w, int h, DLFLRendererPtr rp, QColor color, QColor vcolor, DLFLObjectPtr op, QWidget * parent ) 
  : 	QWidget(parent), /*viewport(w,h,v),*/ mAntialiasing(true), renderObject(true), object(op), patchObject(NULL), renderer(rp),
	/*grid(ZX,20.0,10),*/ showgrid(false), showaxes(false), mRenderColor(color), mViewportColor(vcolor) { 
  mParent = parent;

  mShowVertexIDs = false;
  mShowEdgeIDs   = false;
  mShowFaceIDs   = false;
  mShowFaceVertexIDs = false;
  mShowSelectedIDs = false;
  mShowHUD = false;
  mBrushSize = 2.5;
  mShowBrush = false;
  mCameraButton = Qt::NoButton;
  mShowSelectionWindow = false;
  mSelectionWindowStartX = mSelectionWindowStartY = 0;
  setMouseTracking(true);

  // The light: here and not in initializeGL(), which comes after Preferences has set
  // the light that the user chose
  const QColor warm = startWarmLight(), cool = startCoolLight();
  plight.position.set(50,25,0);
  plight.warmcolor.set(warm.redF(),warm.greenF(),warm.blueF());
  plight.coolcolor.set(cool.redF(),cool.greenF(),cool.blueF());
  plight.intensity = startLightIntensity;
  mGlobalAmbient = QColor(0,0,0);

#ifdef TOPMOD_QRHI
  if ( sUsesRhi ) {
    RhiSurface *surface = new RhiSurface(*this, RhiSurface::usualApi());
    mSurface.reset(surface);
    mDrawing = mUsualDrawing = &surface->drawing();
  }
#endif
  if ( !mSurface ) mSurface.reset(new GLSurface(*this));
  // The mouse is for the view itself
  mSurface->widget()->setAttribute(Qt::WA_TransparentForMouseEvents);

  // Whatever changed the model without drawing it shows up soon after the camera
  // has moved, as it did when each picture was made from the model
  mLookAgain.setSingleShot(true);
  mLookAgain.setInterval(200);
  connect(&mLookAgain, &QTimer::timeout, this, [this]() {
    if ( isValid() && !mDrawing->isCurrent(scene()) ) redraw();
  });

  locatorPtr = new DLFLLocator(); // brianb

  // Vector3d neweye = eye - center;
  // double eyedist = norm(neweye);
  // Matrix4x4 lmat = Transformation::lookat(neweye,Vector3d(0,0,0),up);
  // transform = lmat;
  // transform.translate(-center);
  // camera.setEye(Vector3d(0,0,eyedist));
	
	
  //take cross product of lookat and up vector - and you're given one that looks right...
  //then cross that with the lookat and you get the real up
  Vector3d Aim(0,0,0);
  Vector3d Pos(10,10,10);
  Vector3d Up(-0.40824829046,0.81649658093,-0.40824829046);
	
  // pos X up
  // 	A  X B
  // double ax = -10, ay = -10, az = -10;
  // double bx = 0, by = 1, bz = 0;
  // 
  // double cx = ay*bz - az*by;
  // double cy = az*bx - ax*bz;
  // double cz = ax*by - ay*bx;
  // 
  // double dx = cy*az - cz*ay;
  // double dy = cz*ax - cx*az;
  // double dz = cx*ay - cy*ax;
  // 
  // double sqr = sqrt(dx*dx + dy*dy + dz*dz); 
	
	
  // std::cout << dx/sqr << " " << dy/sqr << " " << dz/sqr << "\n\n\n";
  // Vector3d vv(dx,dy,dz);
  // normalize(vv);
  // std::cout << vv << "\n";
  // 
  // Vector3d right = (-(normalized(Pos))) % Up;
  // // Up = Vector3d(-0.408248,0.816497,-0.408248);//right % (-Pos);
  // Up = normalized(right) % (-(normalized(Pos)));
  // normalize(Up);
  // std::cout << Up << std::endl;
  // mCamera = new Camera2( eye, lookat, Vector3d(-0.408248,0.816497,-0.408248));

  // mCamera = new Camera2( Pos, Aim, Up);

  // mCamera = new PerspCamera( Pos, Aim, Up);
  mCamera = new PerspCamera( Vector3d(10,10,10), Vector3d(0,0,0), Vector3d(0,1,0));

  // ArbitraryRotate(Vector3d(1,0,0),Vector3d(0,1,0),Vector3d(0,0,1),45.0f,45.0f,mCamera->Pos,mCamera->Aim);

  // Vector3d WindowX,WindowY,WindowZ;
  // WindowX.set(1, 0, 0);
  // WindowY.set(0, 1, 0);
  // 
  // RotateX(&WindowX, 45);
  // RotateY(&WindowX, 45);
  // WindowX[2] = -WindowX[2];
  // 
  // RotateX(&WindowY, 45);
  // RotateY(&WindowY, 45);
  // WindowY[2] = -WindowY[2];
  // 
  // WindowZ = WindowX % WindowY;
  // normalize(WindowZ);
  // 
  // ArbitraryRotate(WindowX, WindowY, WindowZ, 0, 0, Pos, Aim);
  // ArbitraryRotate(Vector3d(1, 0, 0), Vector3d(0, 1, 0), Vector3d(0, 0, 1), 0, 0, Pos, Aim);

  // Up = WindowY;
  // normalize(Up);

}

GLWidget::~GLWidget(){ 
  if ( context() ) disconnect(context(), nullptr, this, nullptr);
  releaseGL();
  mSurface.reset(); // while there is a view that it can ask
}

void GLWidget::resizeEvent(QResizeEvent *) { mSurface->widget()->setGeometry(rect()); }

// Frees what OpenGL keeps for the view, before its context goes away
void GLWidget::releaseGL() {
  if ( !isValid() || !context() ) return;
  makeCurrent();
  mDrawing->release();
  if ( mUsualDrawing != mDrawing ) mUsualDrawing->release();
  TexturedRenderer::texture.release();
  doneCurrent();
}

// The scene as it is now, for the drawing and the picking
ViewScene GLWidget::scene() const {
  ViewScene s;
  s.object = object;
  s.patchObject = patchObject;
  s.renderer = renderer;
  s.showObject = renderObject;
  s.camera = mCamera;
  s.width = width();
  s.height = height();
  s.pixelRatio = devicePixelRatioF();
  s.background = mViewportColor;
  s.showAxes = showaxes;
  s.smoothLines = mAntialiasing;
  s.selectedLocator = sel_lptr_array.empty() ? NULL : sel_lptr_array[0];
  s.locator = locatorPtr;
  s.selectedVertexColor = mSelectedVertexColor;
  s.selectedEdgeColor = mSelectedEdgeColor;
  s.selectedFaceColor = mSelectedFaceColor;
  s.selectedVertexThickness = mSelectedVertexThickness;
  s.selectedEdgeThickness = mSelectedEdgeThickness;
  s.onlyCameraMoved = mOnlyCameraMoved;
  return s;
}

void GLWidget::setDrawing(ViewDrawing *drawing) {
  mDrawing = drawing ? drawing : mUsualDrawing;
  if ( isValid() ) {
    makeCurrent();
    mDrawing->initialize(scene());
  }
  redraw();
}

void GLWidget::redraw() {
  mLookNeeded = true;
  mOnlyCameraMoved = false;
  repaint();
}

// Draws the model from the new place, without looking whether it has changed: that
// takes longer than drawing a large one. Qt can put off the painting until the
// screen shows the last one, so this is remembered until then.
void GLWidget::cameraMoved() {
  mOnlyCameraMoved = !mLookNeeded;
  mLookAgain.start();
  repaint();
}

QSurfaceFormat GLWidget::surfaceFormat(bool newDrawing) {
  QSurfaceFormat format;
  if ( newDrawing ) {
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
  }
  else {
    format.setVersion(2, 1);
    format.setProfile(QSurfaceFormat::NoProfile);
  }
  format.setDepthBufferSize(24);
  format.setSamples(4);
  return format;
}

void GLWidget::settleFormat() {
  const QSurfaceFormat wanted = QSurfaceFormat::defaultFormat();
  if ( wanted.profile() != QSurfaceFormat::CoreProfile ) return;
  QOpenGLContext context;
  context.setFormat(wanted);
  bool possible = false;
  if ( context.create() ) {
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if ( context.makeCurrent(&surface) ) {
      possible = context.format().profile() == QSurfaceFormat::CoreProfile
        && context.format().version() >= wanted.version() && ShaderDrawing::isPossible();
      context.doneCurrent();
    }
  }
  if ( possible ) return;
  qWarning("There is no OpenGL 3.3 core profile here: the model is drawn with the old code");
  QSurfaceFormat old = surfaceFormat(false);
  old.setSamples(wanted.samples());
  QSurfaceFormat::setDefaultFormat(old);
}

void GLWidget::initializeGL( ) {
  connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &GLWidget::releaseGL);
  // A core profile doesn't have the functions that FixedDrawing uses. Without a core
  // profile, settleFormat() has asked for a context that has them.
  const bool wasUsual = mDrawing == mUsualDrawing;
  mUsualDrawing = &mFixedDrawing;
  if ( context()->format().profile() == QSurfaceFormat::CoreProfile && ShaderDrawing::isPossible() ) mUsualDrawing = &mShaderDrawing;
  else if ( context()->format().profile() == QSurfaceFormat::CoreProfile )
    qWarning("This OpenGL can't draw the model: it has neither what the new code needs nor what the old code needs");
  if ( wasUsual ) mDrawing = mUsualDrawing;
  mDrawing->initialize(scene());
}



// First the scene, then the painter on top of it
// Before each picture. New patches have to be looked at, also if only the camera has moved
void GLWidget::makePatchesToDraw() {
  if ( renderObject && showsPatches() && makePatches() ) mOnlyCameraMoved = false;
}

void GLWidget::paintGL(){
  makePatchesToDraw();
  mDrawing->draw(scene());
  mOnlyCameraMoved = mLookNeeded = false;

  QPainter painter(mSurface->widget());
  drawOverlays(&painter);

  painter.beginNativePainting();
  mDrawing->drawAxisIndicator(scene());
  painter.endNativePainting();
}

void GLWidget::drawOverlays(QPainter *painter) {
  GLdouble model[16], proj[16];
  GLint view[4];
  getView(model, proj, view);

  painter->setRenderHint(QPainter::Antialiasing);

  drawSelectionWindow(painter);
  //drawBrush(painter);
  drawHUD(painter);
  drawSelectedIDs(painter, model, proj, view);
  drawIDs(painter, model, proj, view); // draw vertex, edge and face ids
}

bool GLWidget::hasOverlays() const {
  return mShowSelectionWindow || mShowHUD || mShowSelectedIDs || mShowVertexIDs || mShowEdgeIDs || mShowFaceIDs;
}

// As OpenGL has them: column after column
void GLWidget::getView(GLdouble model[16], GLdouble proj[16], GLint view[4]) {
  double m[4][4], p[4][4];
  mCamera->getMatrices(width(), height(), m, p);
  for ( int row = 0; row < 4; row++ )
    for ( int c = 0; c < 4; c++ ) {
      model[4*c + row] = m[row][c];
      proj[4*c + row] = p[row][c];
    }
  view[0] = 0; view[1] = 0; view[2] = width(); view[3] = height();
}

void GLWidget::setupViewport(int width, int height){	
  // mScene->resize(width,height);
  // setup viewport, projection etc.:

  // glViewport(0, 0, width, height);
  // // glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
  // // glLoadIdentity();												// Reset The Projection Matrix
  // // // Calculate The Aspect Ratio Of The Window
  // // gluPerspective(60.0f,(GLfloat)width/(GLfloat)height,0.1f,100.0f);
  // glMatrixMode(GL_MODELVIEW);						// Select The Modelview Matrix
}

void GLWidget::drawText(int width, int height ){	
}

/**
 * \brief draw a selection window when in the proper mode
 *	by dave - experimental
 */
void GLWidget::drawSelectionWindow(QPainter *painter){
  if (mShowSelectionWindow){
    QBrush brush = QBrush(QColor(0,0,0,255));
    QPen pen = QPen(brush,1.0);
    painter->setPen(pen);
    painter->setBrush(QBrush(QColor(0,0,0,50)));//Qt::NoBrush);
    //get the mouse position from global coordinate system
    int x = mapFromGlobal(QCursor::pos()).x();
    int y = mapFromGlobal(QCursor::pos()).y();
    // std::cout << "y = " << y << "\t\tYY = " << mSelectionWindowStartY <<" \n";
    painter->drawRect(mSelectionWindowStartX,height()-mSelectionWindowStartY, x-mSelectionWindowStartX, y-(height()-mSelectionWindowStartY));
    // painter->drawRect(1,0, x, y);
  }
}

void GLWidget::drawBrush(QPainter *painter){
  if (mShowBrush){
    QBrush brush = QBrush(QColor(255,0,0,127));
    QPen pen = QPen(brush,4.0);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    //get the mouse position from global coordinate system
    int x = mapFromGlobal(QCursor::pos()).x();
    int y = mapFromGlobal(QCursor::pos()).y();
    painter->drawEllipse(x - mBrushSize/2, y - mBrushSize/2, mBrushSize, mBrushSize);
    painter->drawLine(x-10,y,x+10,y);
    painter->drawLine(x,y-10,x,y+10);
  }
}

QString GLWidget::modeTexts() const {
  return tr("Mode: %1").arg(mModeString) + "\n" +
    tr("Remeshing Mode: %1").arg(mRemeshingSchemeString) + "\n" +
    tr("Extrusion Mode: %1").arg(mExtrusionModeString) + "\n" +
    tr("Selection Mode: %1").arg(mSelectionMaskString);
}

//the Heads up display should show the current object's 
//number of vertices, faces, edges, the genus
//number of selected vertices, edges, faces, face vertices, and eventually objects
//other data that could be shown will be added later
void GLWidget::drawHUD(QPainter *painter){	
  if (mShowHUD){
		
    if (mSelectionMaskString == "Faces"){
      //show info about a selected face	
      if (numSelectedFaces() == 1) {
      }
    }
    if (mSelectionMaskString == "Edges"){
      //show info about a selected edge	
      if (numSelectedEdges() == 1) {
      }			
    }
    if (mSelectionMaskString == "Vertices"){
      //show info about a selected vertex	
      if (numSelectedVertices() == 1) {
      }
    }
    if (mSelectionMaskString == "Corners"){
      //show info about a selected corner	
      if (numSelectedCorners() == 1) {
	// std::cout << fvp << "\n";
      }
    }
		
    QString s1 = "Vertices: " + QString("%1").arg((uint)object->num_vertices()) +
      "\nEdges: " + QString("%1").arg((uint)object->num_edges()) +
      "\nFaces: " + QString("%1").arg((uint)object->num_faces()) +
      "\nMaterials: " + QString("%1").arg((uint)object->num_materials()) +
      "\nGenus: " + QString("%1").arg(object->genus());

    QString s2 = "Sel. Vertices:" + QString("%1").arg(numSelectedVertices()) +
      "\nSel. Edges: " + QString("%1").arg(numSelectedEdges()) +
      "\nSel. Faces: " + QString("%1").arg(numSelectedFaces()) +
      "\nSel. Corners: " + QString("%1").arg(numSelectedCorners());

    QString s3 = modeTexts();
									
		
		
    // QString s4 = ""
    QFont font("Arial", 11);
    QFontMetrics fm(font);
    // painter->setFont(font);

    QRect r1(fm.boundingRect(s1));
    // std::cout<<r1.width() << "\n";
    QRect r2(fm.boundingRect(s2));
    QRect r3(fm.boundingRect(s3));

    painter->setPen(Qt::NoPen);
    QBrush brush = QBrush(QColor(0,0,0,127));
    painter->setBrush(brush);
    QRectF rectangle(0.0, height()-r1.height()*7, width(), height());
    // painter->drawRoundRect(QRect(3.0,3.0,rectangle.width(),rectangle.height()),25,25);
    painter->drawRect(rectangle);
    painter->setPen(Qt::white);
    painter->drawText(rectangle.left()+65, 										rectangle.top()+5,	r3.width(),	rectangle.height(),Qt::AlignLeft, s3);
    // The numbers start at 280, or further to the right if the names of the modes are long
    int numbers = 280;
    for ( const QString& line : s3.split('\n') )
      numbers = std::max(numbers, 65 + painter->fontMetrics().horizontalAdvance(line) + 15);
    painter->drawText(numbers, 										rectangle.top()+5, 	r1.width(), rectangle.height(),Qt::AlignLeft, s1);
    painter->drawText(numbers+180, 			rectangle.top()+5, 	r2.width(),	rectangle.height(),Qt::AlignLeft, s2);
  }
}

void GLWidget::drawIDs( QPainter *painter, const GLdouble *model, const GLdouble *proj, const GLint	*view) {
  GLdouble win_x = 0, win_y = 0, win_z = 0;	
  double min_dist=100000000.0, max_dist=-100000000.0, x,y,z,d;
  int count, min_alpha = 25, max_alpha = 255;
  // Vector3d coord = viewport.camera.getPos(); //use this to find the dist from the camera
  Vector3d coord = mCamera->getEye(); //use this to find the dist from the camera
  QBrush brush;
	
  Vector3d offset = object->position;
	
  /* Draw Vertex IDs */
  if( mShowVertexIDs ) {
    DLFLVertexPtrArray vparray;
    object->getVertices(vparray);
    std::vector<double> vlsqr_array(vparray.size());
    count = 0;
    DLFLVertexPtrArray::iterator it;
    for( it = vparray.begin(); it != vparray.end(); it++) {
      Vector3d dist = (*it)->coords - coord;
      vlsqr_array[count] = dist.lengthsqr();
      max_dist = (vlsqr_array[count] > max_dist ) ? vlsqr_array[count] : max_dist;
      min_dist = (vlsqr_array[count] < min_dist ) ? vlsqr_array[count] : min_dist;
      count++;
    }
    count = 0;
    for( it = vparray.begin(); it != vparray.end(); it++) {
      Vector3d point = (*it)->coords;
      point = object->tr.applyTo(point);
      //point += object->position;
      point.get(x,y,z);		
      QString id = QString::number((*it)->getID() );
      if(max_dist == min_dist)
	d = min_alpha;
      else
	d = (vlsqr_array[count]-min_dist)*(max_alpha-min_alpha)/(max_dist - min_dist) + min_alpha;
      gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
      win_y = height() - win_y; // y is inverted
      painter->setPen(Qt::NoPen);
      brush = QBrush(QColor(mVertexIDBgColor.red(),mVertexIDBgColor.green(),mVertexIDBgColor.blue(),min_alpha+max_alpha-d));
      painter->setBrush(brush);
      QRectF rectangle(win_x, win_y, 35, 20);
      painter->drawRoundedRect(rectangle,6,6);
      painter->setPen(QColor(255,255,255,min_alpha+max_alpha-d));
      painter->drawText(rectangle, Qt::AlignCenter,id);
      count++;
    }
  }

  /* Draw Edge IDs */
  if( mShowEdgeIDs ) {
    DLFLEdgePtrArray eparray;
    object->getEdges(eparray);
    std::vector<double> elsqr_array(eparray.size());
    count = 0;
    DLFLEdgePtrArray::iterator it;
    for( it = eparray.begin(); it != eparray.end(); it++) {
      Vector3d dist = (*it)->getMidPoint() - coord;
      elsqr_array[count] = dist.lengthsqr();
      max_dist = (elsqr_array[count] > max_dist ) ? elsqr_array[count] : max_dist;
      min_dist = (elsqr_array[count] < min_dist ) ? elsqr_array[count] : min_dist;
      count++;
    }
    count=0;
    for( it = eparray.begin(); it != eparray.end(); it++) {
      QString id = QString::number( (*it)->getID() );
      Vector3d point = (*it)->getMidPoint();
      point = object->tr.applyTo(point);
      point.get(x,y,z);
      if(max_dist == min_dist)
	d = min_alpha;
      else
	d = (elsqr_array[count]-min_dist)*(max_alpha-min_alpha)/(max_dist - min_dist) + min_alpha;
      gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
      win_y = height() - win_y; // y is inverted
      painter->setPen(Qt::NoPen);
      // std::cout<< min_alpha << " " << max_alpha << " "<< d << std::endl;
      brush = QBrush(QColor(mEdgeIDBgColor.red(),mEdgeIDBgColor.green(),mEdgeIDBgColor.blue(),min_alpha+max_alpha-d));
      painter->setBrush(brush);
      QRectF rectangle(win_x, win_y, 35, 20);
      painter->drawRoundedRect(rectangle,6,6);
      painter->setPen(QColor(255,255,255,min_alpha+max_alpha-d));
      painter->drawText(rectangle, Qt::AlignCenter,id);
      count++;
    }
  }
	
  /* Draw Face IDs */
  if( mShowFaceIDs ) {
    DLFLFacePtrArray fparray;
    object->getFaces(fparray);
    std::vector<double> flsqr_array(fparray.size());
    count = 0;
    DLFLFacePtrArray::iterator it;
    for( it = fparray.begin(); it != fparray.end(); it++) {
      Vector3d dist = (*it)->geomCentroid() - coord;
      flsqr_array[count] = dist.lengthsqr();
      max_dist = (flsqr_array[count] > max_dist ) ? flsqr_array[count] : max_dist;
      min_dist = (flsqr_array[count] < min_dist ) ? flsqr_array[count] : min_dist;
      count++;
    }
    count=0;
    for( it = fparray.begin(); it != fparray.end(); it++) {
      QString id = QString::number( (*it)->getID() );
      Vector3d point = (*it)->geomCentroid();// + (*it)->getNormal();
      point = object->tr.applyTo(point);
      point.get(x,y,z);
      if(max_dist == min_dist)
	d = min_alpha;
      else
	d = (flsqr_array[count]-min_dist)*(max_alpha-min_alpha)/(max_dist - min_dist) + min_alpha;
      gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
      win_y = height() - win_y; // y is inverted
      painter->setPen(Qt::NoPen);
      brush = QBrush(QColor(mFaceIDBgColor.red(),mFaceIDBgColor.green(),mFaceIDBgColor.blue(),min_alpha+max_alpha-d));
      painter->setBrush(brush);
      QRectF rectangle(win_x, win_y, 35, 20);
      painter->drawRoundedRect(rectangle,6,6);
      painter->setPen(QColor(255,255,255,min_alpha+max_alpha-d));
      painter->drawText(rectangle, Qt::AlignCenter,id);
      count++;
    }
  }

}

void GLWidget::drawSelectedIDs( QPainter *painter, const GLdouble *model, const GLdouble *proj, const GLint	*view) {
  if (mShowSelectedIDs){
    double x,y,z;
    QBrush brush;
    QRectF rectangle;
    QString id;
    GLdouble win_x = 0, win_y = 0, win_z = 0;
	
    if( !mShowVertexIDs ) {
      if ( !object->sel_vptr_array.empty() ){
	DLFLVertexPtrArray::iterator first, last;
	first = object->sel_vptr_array.begin(); last = object->sel_vptr_array.end();
	while ( first != last ){
	  QString id = QString::number( (*first)->getID() );
	  double x,y,z;
	  Vector3d point = (*first)->coords;// + (*it)->getNormal();
	  point = object->tr.applyTo(point);
	  point.get(x,y,z);
	  win_x = 0, win_y = 0, win_z = 0;
	  gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
	  win_y = height() - win_y; // y is inverted
	  painter->setPen(Qt::NoPen);
	  brush = QBrush(QColor(mVertexIDBgColor));
	  painter->setBrush(brush);
	  rectangle = QRectF(win_x, win_y, 40, 20);
	  painter->drawRoundedRect(rectangle,6,6);
	  painter->setPen(Qt::white);
	  painter->drawText(rectangle, Qt::AlignCenter,id);
	  ++first;
	}
      }
    }
	
    if( !mShowEdgeIDs ) {
      if ( !object->sel_eptr_array.empty() ){
	DLFLEdgePtrArray::iterator first, last;
	first = object->sel_eptr_array.begin(); last = object->sel_eptr_array.end();
	while ( first != last ){
	  QString id = QString::number( (*first)->getID() );
	  Vector3d point = (*first)->getMidPoint(true);
	  point = object->tr.applyTo(point);
	  point.get(x,y,z);
	  win_x = 0, win_y = 0, win_z = 0;
	  gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
	  win_y = height() - win_y; // y is inverted
	  painter->setPen(Qt::NoPen);
	  QBrush brush = QBrush(QColor(mEdgeIDBgColor));
	  painter->setBrush(brush);
	  rectangle = QRectF(win_x, win_y, 40, 20);
	  painter->drawRoundedRect(rectangle,6,6);
	  painter->setPen(Qt::white);
	  painter->drawText(rectangle, Qt::AlignCenter,id);
	  ++first;
	}
      }
    }

    if( !mShowFaceIDs ) {
      if ( !object->sel_fptr_array.empty() ){
	DLFLFacePtrArray::iterator first, last;
	first = object->sel_fptr_array.begin(); last = object->sel_fptr_array.end();
	while ( first != last )	{
	  QString id = QString::number( (*first)->getID() );
	  double x,y,z; 
	  Vector3d point = (*first)->geomCentroid();// + (*it)->getNormal();
	  point = object->tr.applyTo(point);
	  point.get(x,y,z);
	  win_x = 0, win_y = 0, win_z = 0;
	  gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
	  win_y = height() - win_y; // y is inverted
	  painter->setPen(Qt::NoPen);
	  brush = QBrush(QColor(mFaceIDBgColor));
	  painter->setBrush(brush);
	  rectangle = QRectF(win_x, win_y, 40, 20);
	  painter->drawRoundedRect(rectangle,6,6);
	  painter->setPen(Qt::white);
	  painter->drawText(rectangle, Qt::AlignCenter,id);
	  ++first;
	}
      }
    }

    if( !mShowFaceVertexIDs ) {
      if ( !object->sel_fvptr_array.empty() ) {
	DLFLFaceVertexPtrArray::iterator first, last;
	first = object->sel_fvptr_array.begin(); last = object->sel_fvptr_array.end();
	while ( first != last ){
	  QString id = QString::number( (*first)->vertex->getID() );
	  double x,y,z; 
	  Vector3d point = (*first)->vertex->coords;
	  point = object->tr.applyTo(point);
	  point.get(x,y,z);
	  win_x = 0, win_y = 0, win_z = 0;
	  gluProject(x, y, z, model, proj, view, &win_x, &win_y, &win_z);
	  win_y = height() - win_y; // y is inverted
	  painter->setPen(Qt::NoPen);
	  brush = QBrush(QColor(mVertexIDBgColor));
	  painter->setBrush(brush);
	  rectangle = QRectF(win_x, win_y, 40, 20);
	  painter->drawRoundedRect(rectangle,6,6);
	  painter->setPen(Qt::white);
	  painter->drawText(rectangle, Qt::AlignCenter,id);
	  ++first;
	}
      }
    } 
  }
}

// void GLWidget::toggleFullScreen( ) {
// 	std::cout<<"toggle fullscreen mode\n";
// 	// if( !mIsFullScreen ) {   
// 		setWindowState(windowState() ^ Qt::WindowFullScreen);
// 		// setWindowState(Qt::WindowFullScreen);
// 		// move(0,20);
// 		// resize( QApplication::desktop()->size() );
// 		// resizeGL( QApplication::desktop()->size().width(), QApplication::desktop()->size().height() );
// 		// setFocusPolicy( Qt::StrongFocus );
// 		// setWindowFlags( Qt::FramelessWindowHint );
// 		// show();
// 	// } else {
// 	// 	// setWindowFlags( Qt::Widget );
// 	// 	resize( 700, 800 );
// 	// 	show();
// 	// }
// 	// mIsFullScreen != mIsFullScreen;
// }

// Where the mouse is, for the functions below. They run from mouse events, where
// no OpenGL context or that of another window is current.
PickArea GLWidget::pickArea(int mx, int my, int w, int h) {
  makeCurrent();
  return { mx, my, w, h };
}

// The nearest, or NULL if there are none
template <class T> static T closest(const std::vector<PickHit<T>>& hits) {
  if ( hits.empty() ) return NULL;
  return std::min_element(hits.begin(), hits.end(),
    [](const PickHit<T>& a, const PickHit<T>& b) { return a.depth < b.depth; })->item;
}

template <class T> static std::vector<T> all(const std::vector<PickHit<T>>& hits) {
  std::vector<T> found;
  for ( const PickHit<T>& hit : hits ) found.push_back(hit.item);
  return found;
}

DLFLVertexPtr GLWidget::selectVertex(int mx, int my, int w, int h) {
  return closest(mDrawing->pickVertices(scene(), pickArea(mx,my,w,h)));
}

DLFLVertexPtrArray GLWidget::selectVertices(int mx, int my, int w, int h) {
  return all(mDrawing->pickVertices(scene(), pickArea(mx,my,w,h)));
}

DLFLLocatorPtr GLWidget::selectLocator(int mx, int my, int w, int h) { // brianb
  const std::vector<PickHit<int>> hits = mDrawing->pickAxes(scene(), pickArea(mx,my,w,h));
  if ( hits.empty() ) return NULL;
  // There is only one locator for now
  locatorPtr->setSelectedAxis(std::min_element(hits.begin(), hits.end(),
    [](const PickHit<int>& a, const PickHit<int>& b) { return a.depth < b.depth; })->item);
  return locatorPtr;
}

DLFLEdgePtr GLWidget::selectEdge(int mx, int my, int w, int h) {
  return closest(mDrawing->pickEdges(scene(), pickArea(mx,my,w,h)));
}

DLFLEdgePtrArray GLWidget::selectEdges(int mx, int my, int w, int h) {
  return all(mDrawing->pickEdges(scene(), pickArea(mx,my,w,h)));
}

DLFLFacePtr GLWidget::selectFace(int mx, int my, int w, int h) {
  return closest(mDrawing->pickFaces(scene(), pickArea(mx,my,w,h), false));
}

DLFLFacePtrArray GLWidget::selectFaces(int mx, int my, int w, int h) {
  return all(mDrawing->pickFaces(scene(), pickArea(mx,my,w,h), false));
}

// The face under the brush, leaving out faces that are turned away
DLFLFacePtr GLWidget::deselectFaces(int mx, int my, int w, int h) {
  return closest(mDrawing->pickFaces(scene(), pickArea(mx,my,mBrushSize,mBrushSize), true));
}

// The corner of the given face nearest to the mouse on the screen. On a small
// face all its corners are inside the pick area, and the one nearest in depth
// is often not the one the user points at.
DLFLFaceVertexPtr GLWidget::selectFaceVertex(DLFLFacePtr fp, int mx, int my, int w, int h) {
  const std::vector<PickHit<DLFLFaceVertexPtr>> hits = mDrawing->pickCorners(scene(), pickArea(mx,my,w,h), fp);
  GLdouble model[16], proj[16]; GLint view[4];
  getView(model, proj, view);
  DLFLFaceVertexPtr found = NULL;
  double best = 0.0;
  for ( const PickHit<DLFLFaceVertexPtr>& hit : hits ) {
    DLFLFaceVertexPtr corner = hit.item;
    const Vector3d p = corner->getVertexCoords();
    GLdouble x, y, z;
    if ( gluProject(p[0], p[1], p[2], model, proj, view, &x, &y, &z) != GL_TRUE ) continue;
    const double d = (x - mx)*(x - mx) + (y - my)*(y - my);
    if ( !found || d < best ) { found = corner; best = d; }
  }
  return found;
}

void GLWidget::wheelEvent(QWheelEvent *event) {

  // int x = event->x(), y = event->y();
  // int numDegrees = event->delta() / 8;
  // int numSteps = numDegrees / 15;
  // double z;
  mCamera->HandleMouseWheel(event->angleDelta().y(), width(),height());
  cameraMoved();

  // if ( viewport.current() == VPRotate) {
  // 	viewport.handle_rotate(VPRelease,x,y); // Stop rotating
  // 	//viewport.handle_zoom(VPPush,x,y); // Start zooming
  // 	//QCursor::setShape(Qt::SizeAllCursor);
  // } 
  // else  if ( 	!(QApplication::keyboardModifiers() == Qt::AltModifier) && 
  // 						!(QApplication::keyboardModifiers() == Qt::ShiftModifier) &&
  // 						!(QApplication::keyboardModifiers() == (Qt::ShiftModifier | Qt::AltModifier) ) ){
  // 	// QMessageBox::about(this, tr("false"),tr("numDegrees = %1").arg(numDegrees));
  // 	viewport.handle_zoom(VPPush,x,y); // Start zooming
  // 	viewport.send_to_current(VPPush,x,y);
  // 	// updateGL();
  // 	repaint();
  // 
  // 	viewport.handle_zoom(VPPush,x+numDegrees*3,y); // Start zooming
  // 	//QMessageBox::about(this, tr("false"),tr("z = %1").arg(z));
  // 	viewport.send_to_current(VPPush,x,y);		
  // 	viewport.handle_zoom(VPRelease,x+numDegrees,y); // Start zooming
  // 	viewport.send_to_current(VPRelease,x,y);		
  // 	//updateGL();
  // 	repaint();
  // 
  // 	// 	//QCursor::setShape(Qt::SizeAllCursor);
  // }
  // else  if ( QApplication::keyboardModifiers() == Qt::ShiftModifier ){
  // 
  // 	viewport.handle_pan(VPPush,x,y); 
  // 	viewport.send_to_current(VPPush,x,y);
  // 
  // 	viewport.handle_pan(VPPush,x+numDegrees*2,y);
  // 	viewport.send_to_current(VPPush,x,y);		
  // 
  // 	viewport.handle_pan(VPRelease,x+numDegrees*2,y);
  // 	viewport.send_to_current(VPRelease,x,y);
  // 
  // 	//updateGL();
  // 	repaint();
  // }
  // else  if ( QApplication::keyboardModifiers() == Qt::AltModifier ){
  // 
  // 	viewport.handle_pan(VPPush,x,y); // Start panning up and down
  // 	viewport.send_to_current(VPPush,x,y);
  // 
  // 	viewport.handle_pan(VPPush,x,y+numDegrees*2); // Start panning up and down		
  // 	viewport.send_to_current(VPPush,x,y);		
  // 
  // 	viewport.handle_pan(VPRelease,x,y+numDegrees*2); // Start panning up and down
  // 	viewport.send_to_current(VPRelease,x,y);
  // 
  // 	//updateGL();
  // 	repaint();
  // }
  // else  if ( QApplication::keyboardModifiers() == (Qt::AltModifier | Qt::ShiftModifier) ){
  // 
  // 	viewport.handle_rotate(VPPush,x,y); 
  // 	viewport.send_to_current(VPPush,x,y);
  // 
  // 	viewport.handle_rotate(VPPush,x+numDegrees*2,y); 
  // 	viewport.send_to_current(VPPush,x,y);		
  // 
  // 	viewport.handle_rotate(VPRelease,x+numDegrees*2,y); 
  // 	viewport.send_to_current(VPRelease,x,y);
  // 
  // 	//updateGL();
  // 	repaint();
  // }
  // else  if ( QApplication::keyboardModifiers() == (Qt::ShiftModifier | Qt::MetaModifier) ){
  // 
  // 	viewport.handle_rotate(VPPush,x,y); 
  // 	viewport.send_to_current(VPPush,x,y);
  // 
  // 	viewport.handle_rotate(VPPush,x,y+numDegrees*2); 
  // 	viewport.send_to_current(VPPush,x,y);		
  // 
  // 	viewport.handle_rotate(VPRelease,x,y+numDegrees*2); 
  // 	viewport.send_to_current(VPRelease,x,y);
  // 
  // 	//updateGL();
  // 	repaint();
  // }
}
// The camera moves with the middle button, or with Alt and the left button,
// and Shift with either pans. A click with Shift and the left button goes on to
// the window, where it adds to the selection.
// The press decides whether a drag is the camera's or the window's, and it
// stays so until the button is released: Alt may be released before the button,
// and the window uses some tools at the release.
void GLWidget::mousePressEvent(QMouseEvent *event) {
	
  const bool alt = QApplication::keyboardModifiers() & Qt::AltModifier;
  // The first button that goes down
  if ( event->buttons() == event->button() )
    mCameraButton = ( event->button() == Qt::MiddleButton || alt ) ? event->button() : Qt::NoButton;
  else if ( mCameraButton != Qt::NoButton ) return; // another one during a drag

  if ( mCameraButton != Qt::NoButton ) {
    if ( alt ) qApp->installEventFilter(this);
    mCamera->HandleMouseEvent(event->button(), event->type(), event->position().x(), event->position().y());
    cameraMoved();
  }	
  else event->ignore();
	
  // if ( QApplication::keyboardModifiers() == Qt::AltModifier ) {
  // 	int x = event->x(), y = event->y();
  // 
  // 	if ( event->buttons() == Qt::LeftButton ) {
  // 		if ( viewport.current() == VPPan) {
  // 			viewport.handle_pan(VPRelease,x,y); // Stop panning
  // //viewport.handle_rotate(VPPush,x,y); // Start rotating
  // 			setCursor(Qt::ArrowCursor);
  // 		}
  // 		else {
  // 			viewport.handle_rotate(VPPush,x,y); // Start rotating
  // // 	set the qt cursor - make a custom cursor later
  // 			setCursor(Qt::CrossCursor);
  // 		}
  // 		// 	viewport.send_to_current(GLWidget::translateEvent(event),x,y);
  // 		// 	this->updateGL();
  // 
  // 	} 
  // 	else if ( event->buttons() == Qt::RightButton ) {
  // 		if ( viewport.current() == VPRotate) {
  // 			viewport.handle_rotate(VPRelease,x,y); // Stop rotating
  // //viewport.handle_zoom(VPPush,x,y); // Start zooming
  // 			setCursor(Qt::ArrowCursor);
  // 		} 
  // 		else {
  // 			viewport.handle_zoom(VPPush,x,y); // Start zooming
  // 			setCursor(Qt::SizeAllCursor);
  // 		}
  // 	}
  // 	else if ( event->buttons() == Qt::MidButton ) {
  // 		if ( viewport.current() == VPRotate ) {
  // 			viewport.handle_rotate(VPRelease,x,y); // Stop rotating
  // //viewport.handle_pan(VPPush,x,y);
  // 			setCursor(Qt::ArrowCursor);
  // 		} 
  // 		else {
  // 			viewport.handle_pan(VPPush,x,y); // Start panning
  // 			setCursor(Qt::CrossCursor);
  // 		}
  // 	}
  // }
  // else if ( (event->buttons() == Qt::LeftButton && QApplication::keyboardModifiers() == (Qt::ShiftModifier | Qt::AltModifier)) ){
  // 	int x = event->x(), y = event->y();
  // 
  // 	if ( viewport.current() == VPRotate ) {
  // 		viewport.handle_rotate(VPRelease,x,y); // Stop rotating
  // 		//viewport.handle_pan(VPPush,x,y);
  // 		setCursor(Qt::ArrowCursor);
  // 	} 
  // 	else {
  // 		viewport.handle_pan(VPPush,x,y); // Start panning
  // 		setCursor(Qt::CrossCursor);
  // 	}
  // }
  // else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
  // 	// event->ignore();
  // 	if (!isBrushVisible()) showBrush();
  // 	mBrushStartX = event->x();
  // 	// mBrushStartY = event->y();
  // }
  // else event->ignore();

}

// this has been modified for the QT interface, so it handles focus automatically
void GLWidget::mouseMoveEvent(QMouseEvent *event) {	
  if ( event->buttons() & mCameraButton ) {
    mCamera->HandleMouseMotion(event->position().x(), event->position().y(), width(), height() );
    cameraMoved();
  }	
  else event->ignore();
	
  // int x = event->x(), y = event->y();
  // if (isBrushVisible()) repaint();
  // 
  // 
  // if ( QApplication::keyboardModifiers() == Qt::AltModifier ) {
  // 	if ( viewport.send_to_current(GLWidget::translateEvent(event),x,y) ) {
  // 		repaint();
  // 	}
  // } 
  // else if ( QApplication::keyboardModifiers() == (Qt::AltModifier | Qt::ShiftModifier) ) {
  // 	if ( viewport.send_to_current(GLWidget::translateEvent(event),x,y) ) {
  // 		repaint();
  // 	}
  // }
  // else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
  // 	// event->ignore();
  // 	setBrushSize(mBrushSize+event->x()-mBrushStartX);
  // }
  // else event->ignore();
}

void GLWidget::mouseReleaseEvent(QMouseEvent *event) {
  if ( event->button() == Qt::MiddleButton || event->button() == mCameraButton ) {
    mCameraButton = Qt::NoButton;
    mCamera->HandleMouseEvent(event->button(), event->type(), event->position().x(), event->position().y());
    cameraMoved();	
  }	
  // Another button, during a drag that moves the camera
  else if ( mCameraButton != Qt::NoButton ) return;
  else event->ignore();

  // int x = event->x(), y = event->y();
  // if ( QApplication::keyboardModifiers() == Qt::AltModifier ) {
  // 	if ( viewport.send_to_current(GLWidget::translateEvent(event),x,y) ) {
  // 		//updateGL();
  // 	repaint();
  // 	}
  // } 
  // else if ( QApplication::keyboardModifiers() == (Qt::AltModifier | Qt::ShiftModifier) ) {
  // 	if ( viewport.send_to_current(GLWidget::translateEvent(event),x,y) ) {
  // 		//updateGL();
  // 	repaint();
  // 	}
  // }
  // else if ( event->buttons() == Qt::RightButton && QApplication::keyboardModifiers() == Qt::ShiftModifier){
  // 	mBrushStartX = 0;
  // 	// mBrushStartY = 0;
  // }
  // else event->ignore();
}

// After a drag with Alt, until Alt is released. While it is held down the
// keyboard repeats it, and the menu bar takes the last repeat and the release
// for a press of Alt alone: it would open for the keyboard.
bool GLWidget::eventFilter(QObject *watched, QEvent *event) {
  if ( event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyRelease ) {
    QKeyEvent *key = static_cast<QKeyEvent*>(event);
    if ( key->key() == Qt::Key_Alt ) {
      if ( key->isAutoRepeat() ) return true;
      qApp->removeEventFilter(this);
    }
  }
  return QWidget::eventFilter(watched, event);
}

// void GLWidget::switchTo(VPView view){
// viewport.switchTo(view);
// 
// if ( view == VPPersp ) // Change camera settings to zoom in closer in perspective view
// 	viewport.setPerspView(10,10,10,0,0,0,0,1,0);
// }
//for vertex locator moving...
void erase_dlp(DLFLLocatorPtr lp)  { delete lp; } // brianb

// Global operations (don't require selection)
void GLWidget::recomputeNormals(void)     // Recompute normals and lighting
{
  object->computeNormals();
  recomputeLighting();
  emit normalsRecomputed();
}

void GLWidget::recomputeLighting(void)                // Recompute lighting
{
  if ( patchObject && showsPatches() ) patchObject->makeIfOld(object); // they get their light here
  computeLighting( object, patchObject, &plight);
}

void GLWidget::recomputePatches(void) // The model has changed: the patches are made again when they are needed
{
  if(patchObject)
    patchObject->setOld();
}

bool GLWidget::makePatches()
{
  if ( !patchObject || !patchObject->makeIfOld(object) ) return false;
  computeLighting( patchObject, &plight);
  return true;
}

void GLWidget::setWarmLightColor(QColor c){
  plight.warmcolor.set(c.redF(),c.greenF(),c.blueF());
  recomputeLighting();
  redraw();
}

void GLWidget::setCoolLightColor(QColor c){
  plight.coolcolor.set(c.redF(),c.greenF(),c.blueF());
  recomputeLighting();
  redraw();
}

void GLWidget::setLightIntensity(double i){
  plight.intensity = i;
  recomputeLighting();
  redraw();
}

void GLWidget::setRenderColor(QColor c){
  mRenderColor = c;
  GeometryRenderer *gr = GeometryRenderer::instance();
  gr->renderColor[0] = c.redF();
  gr->renderColor[1] = c.greenF();
  gr->renderColor[2] = c.blueF();
  gr->renderColor[3] = c.alphaF();
  redraw();
}
