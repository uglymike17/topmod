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

#include "FixedDrawing.hh"
#include "DLFLSelection.hh"
#include "GeometryRenderer.hh"

#include <QOpenGLContext>
#include <QOpenGLFunctions>

void FixedDrawing::initialize(const ViewScene& scene) {
  glClearColor(scene.background.redF(),scene.background.greenF(),scene.background.blueF(),scene.background.alphaF());
  scene.camera->SetProjection(scene.width,scene.height);
  if (scene.smoothLines){
    glEnable( GL_LINE_SMOOTH );
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);									// Set Line Antialiasing
  }
  else {
    glDisable( GL_LINE_SMOOTH );
  }

  glShadeModel(GL_SMOOTH);
  glEnable(GL_BLEND);																			// Enable Blending
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);			// Type Of Blending To Use
}

// Draws with fixed-function OpenGL, which only works while no shader is in use.
// QPainter uses shaders, so the two are kept apart: first the scene, then the
// painter on top of it.
void FixedDrawing::draw(const ViewScene& scene) {

  QOpenGLContext::currentContext()->functions()->glUseProgram(0);

  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();

  // QPainter can leave its own: for text with colored edges, Qt 6.12 does on Linux
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  if( scene.renderer ){
    scene.renderer->initialize();	
  }
	
  glClearColor(scene.background.redF(),scene.background.greenF(),scene.background.blueF(),scene.background.alphaF());
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
  glEnable(GL_DEPTH_TEST);
  scene.camera->SetProjection(scene.width,scene.height);

  // Draw the axes if required. Use thick lines
  if ( scene.showAxes ) {
    glLineWidth(3.0);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(2,0xAAAA);
    glBegin(GL_LINES);
    glColor3f(0.5,0.25,0.25);                     // X Axis - Red
    glVertex3f(0,0,0); glVertex3f(-10,0,0);
    glColor3f(0.25,0.5,0.25);                     // Z Axis - Green
    glVertex3f(0,0,0); glVertex3f(0,0,-10);
    glColor3f(0.25,0.25,0.5);                     // Y Axis - Blue
    glVertex3f(0,0,0); glVertex3f(0,-10,0);
    glEnd();
    glDisable(GL_LINE_STIPPLE);
    glBegin(GL_LINES);
    glColor3f(0.6f,0.25f,0.25f);                     // X Axis - Red
    glVertex3f(0,0,0); glVertex3f(10,0,0);
    glColor3f(0.25f,0.6f,0.25f);                     // Z Axis - Green
    glVertex3f(0,0,0); glVertex3f(0,0,10);
    glColor3f(0.25f,0.25f,0.6f);                     // Y Axis - Blue
    glVertex3f(0,0,0); glVertex3f(0,10,0);
    glEnd();
    glLineWidth(3.0);
  }	
  glDepthRange(0,1);
	
  if ( scene.renderer ) {
    if (scene.showObject){
      if(scene.patchObject) 
	scene.renderer->render(scene.patchObject);
      scene.renderer->render(scene.object);
    }
  }
  // Adjust the depthrange so selected items are shown clearly
  glDepthRange(0,1-0.0005-0.0005);
  drawSelected(scene);
  glDepthRange(0,1);
	
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(60.0f,(GLfloat)scene.width/(GLfloat)scene.height,0.1f,100.0f);
	
  glPopAttrib();
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
}

// The small coloured axes in the bottom left corner
void FixedDrawing::drawAxisIndicator(const ViewScene& scene) {
  glPushAttrib(GL_ALL_ATTRIB_BITS);

  // OpenGL counts in device pixels, which on a scaled display are smaller than
  // the units that Qt uses
  const double scale = scene.pixelRatio;
  glViewport(GLint(10*scale), GLint(10*scale), GLsizei(50*scale), GLsizei(50*scale));

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
	
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(10.0, 1.0, 1.0, 100);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity( );
  Vector3d t = normalized(scene.camera->getEye() - scene.camera->getCenter())*10.0;
  gluLookAt(t[0], t[1], t[2],
	    0.0,0.0,0.0,
	    scene.camera->getUp()[0],scene.camera->getUp()[1],scene.camera->getUp()[2]);
  glDisable(GL_BLEND);
  glLineWidth(1.5);
  glBegin(GL_LINES);
  glColor3f(1.0,0.25,0.25);                     // X Axis - Red
  glVertex3f(0,0,0); glVertex3f(1,0,0);
  glColor3f(0.25,1.0,0.25);                     // Z Axis - Green
  glVertex3f(0,0,0); glVertex3f(0,0,1);
  glColor3f(0.25,0.25,1.0);                     // Y Axis - Blue
  glVertex3f(0,0,0); glVertex3f(0,1,0);
  glEnd();
  glLineWidth(3.0);
  glEnable(GL_BLEND);																			// Enable Blending
	
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(60.0f,(GLfloat)scene.width/(GLfloat)scene.height,0.1f,100.0f);
	
  glPopAttrib();
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
}

// Draw the selected items
void FixedDrawing::drawSelected(const ViewScene& scene) {
  if ( scene.selectedLocator ) {
    scene.selectedLocator->render();
  }

  if ( !scene.object->sel_vptr_array.empty() ) {
    glPointSize(scene.selectedVertexThickness);
    glColor4f(scene.selectedVertexColor.redF(),scene.selectedVertexColor.greenF(),scene.selectedVertexColor.blueF(),scene.selectedVertexColor.alphaF());
    DLFLVertexPtrArray::iterator first, last;
    first = scene.object->sel_vptr_array.begin(); last = scene.object->sel_vptr_array.end();
    while ( first != last ){
      GeometryRenderer::instance()->renderVertex(*first);
      ++first;
    }
    glPointSize(1.0);
  }

  if ( !scene.object->sel_eptr_array.empty() ){
    glLineWidth(scene.selectedEdgeThickness);
    glColor4f(scene.selectedEdgeColor.redF(),scene.selectedEdgeColor.greenF(),scene.selectedEdgeColor.blueF(),scene.selectedEdgeColor.alphaF());
    DLFLEdgePtrArray::iterator first, last;
    first = scene.object->sel_eptr_array.begin(); last = scene.object->sel_eptr_array.end();
    while ( first != last ){
      glBegin(GL_LINES); {
	GeometryRenderer::instance()->renderEdge(*first);
      } glEnd();
      ++first;
    }
    glLineWidth(3.0);
  }

  if ( !scene.object->sel_fptr_array.empty() ){
    glLineWidth(scene.selectedEdgeThickness);
    glColor4f(scene.selectedFaceColor.redF(),scene.selectedFaceColor.greenF(),scene.selectedFaceColor.blueF(),scene.selectedFaceColor.alphaF());
    DLFLFacePtrArray::iterator first, last;
    first = scene.object->sel_fptr_array.begin(); last = scene.object->sel_fptr_array.end();
    while ( first != last )	{
      GeometryRenderer::instance()->renderFace(*first,false);
      ++first;
    }
    glLineWidth(3.0);
  }

  if ( !scene.object->sel_fvptr_array.empty() ) {
    glPointSize(scene.selectedVertexThickness);
    glColor4f(scene.selectedVertexColor.redF(),scene.selectedVertexColor.greenF(),scene.selectedVertexColor.blueF(),scene.selectedVertexColor.alphaF());
    glBegin(GL_POINTS);
    DLFLFaceVertexPtrArray::iterator first, last;
    first = scene.object->sel_fvptr_array.begin(); last = scene.object->sel_fvptr_array.end();
    while ( first != last ){
      GeometryRenderer::instance()->renderFaceVertex(*first,false);
      ++first;
    }
    glEnd();
    glPointSize(1.5);
  }
}

std::vector<PickHit<int>> FixedDrawing::pick(const ViewScene& scene, const PickArea& area, const std::function<void()>& drawNamed) {
  QOpenGLContext::currentContext()->functions()->glUseProgram(0);

  GLint view[4] = { 0, 0, scene.width, scene.height };
  std::vector<GLuint> buffer(8192);
  GLint hits;
  do {
    glSelectBuffer(GLsizei(buffer.size()), buffer.data());
    glRenderMode(GL_SELECT);
    glInitNames(); glPushName(0);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    scene.camera->enterSelectionMode(area.x,area.y,area.width,area.height,view);
    scene.camera->SetProjection(scene.width,scene.height);
    drawNamed();
    scene.camera->leaveSelectionMode();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    hits = glRenderMode(GL_RENDER);
    // A negative count means that not everything fitted
    if ( hits < 0 ) buffer.resize(buffer.size()*4);
  } while ( hits < 0 && buffer.size() <= (1u << 26) );

  // Each hit is: the number of names, the nearest and furthest depth, the names
  std::vector<PickHit<int>> found;
  size_t pos = 0;
  for ( GLint i = 0; i < hits; ++i ) {
    const GLuint names = buffer[pos];
    if ( names > 0 ) {
      PickHit<int> hit = { buffer[pos+1], int(buffer[pos+3]) };
      found.push_back(hit);
    }
    pos += 3 + names;
  }
  return found;
}

// The names are the places in the array that the functions of DLFLSelection fill
template <class T> static std::vector<PickHit<T>> named(const std::vector<PickHit<int>>& hits, const std::vector<T>& items) {
  std::vector<PickHit<T>> found;
  for ( const PickHit<int>& hit : hits ) found.push_back({ hit.depth, items[hit.item] });
  return found;
}

std::vector<PickHit<DLFLVertexPtr>> FixedDrawing::pickVertices(const ViewScene& scene, const PickArea& area) {
  return named(pick(scene, area, [&]() { renderVerticesForSelect(scene.object); }), DLFLObject::vparray);
}

std::vector<PickHit<DLFLEdgePtr>> FixedDrawing::pickEdges(const ViewScene& scene, const PickArea& area) {
  return named(pick(scene, area, [&]() { renderEdgesForSelect(scene.object); }), DLFLObject::eparray);
}

std::vector<PickHit<DLFLFacePtr>> FixedDrawing::pickFaces(const ViewScene& scene, const PickArea& area, bool frontOnly) {
  return named(pick(scene, area, [&]() {
    if ( frontOnly ) glEnable(GL_CULL_FACE);
    renderFacesForSelect(scene.object);
    if ( frontOnly ) glDisable(GL_CULL_FACE);
  }), DLFLObject::fparray);
}

std::vector<PickHit<DLFLFaceVertexPtr>> FixedDrawing::pickCorners(const ViewScene& scene, const PickArea& area, DLFLFacePtr face) {
  return named(pick(scene, area, [&]() { renderFaceVerticesForSelect(face); }), DLFLObject::fvparray);
}

std::vector<PickHit<int>> FixedDrawing::pickAxes(const ViewScene& scene, const PickArea& area) {
  return pick(scene, area, [&]() {
    scene.locator->setRenderSelection(true);
    scene.locator->render();
    scene.locator->setRenderSelection(false);
  });
}
