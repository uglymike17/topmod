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

#ifndef _GEOMETRY_RENDERER_H_
#define _GEOMETRY_RENDERER_H_

#include <DLFLObject.hh>



using namespace DLFL;

/*!
	\file GeometryRenderer.hh
	\brief Definition of the GeometryRenderer class
	
	\see GeometryRenderer
*/

class GeometryRenderer {
public :
  /** Singleton Methods **/
  //static GeometryRenderer& instance( );
  static GeometryRenderer* instance( );
  ~GeometryRenderer( ) { delete renderColor; renderColor = 0; };

  //void setObject( DLFLObjectPtr obj ) { mObj = obj; };
  static void glBeginFace( int num, bool outline = false );

  void render( DLFLObjectPtr obj ) const;
  void renderFace( DLFLFacePtr dfp, bool useAttrs = true ) const;
  //! With picturePlace, the texture is there at this corner
  void renderFaceVertex( DLFLFaceVertexPtr dfvp, bool useAttrs = true, const Vector2d *picturePlace = NULL ) const;
  void renderEdge( DLFLEdgePtr dep ) const;
  void renderVertex( DLFLVertexPtr dvp ) const;

  void renderVertices( DLFLObjectPtr obj, double size = 5.0 ) const;
  void renderEdges( DLFLObjectPtr obj, double width = 1.0 ) const;
	void renderFaceNormals( DLFLObjectPtr obj, double width, double length ) const;
	void renderFaceCentroids( DLFLObjectPtr obj, double size ) const;


  bool useMaterial;
  bool useLighting;
	bool useColorable;
	bool useNormal;
  bool useTexture;
  bool useOutline;
	bool drawWireframe;
	bool drawSilhouette;
	bool drawVertices;
  bool drawFaceCentroids;
  bool drawFaceNormals;
  bool isReversed;
	bool antialiasing;

  bool drawPatchWireframe;
  bool drawPatchBoundaries;
  bool drawCVs;
  bool drawPatchNormals;

  GLdouble* renderColor;

private :
  //DLFLObjectPtr mObj;

  // For the texture of the model that render() draws
  mutable bool mWholePictures = false;  //!< it has no texture coordinates: each face gets the whole picture
  mutable int mWithin = -1;             //!< the PictureWithin that OpenGL has now, or -1
  mutable Vector3dArray mCorners;
  mutable std::vector<Vector2d> mPlaces;

  static GeometryRenderer *mInstance;
  GeometryRenderer( ) : useMaterial(false), useLighting(false), useColorable(false),
				       useNormal(false), useTexture(false),
							useOutline(false), drawWireframe(true), drawSilhouette(false),
							drawVertices(false), drawFaceCentroids(false),
				       drawFaceNormals(false), isReversed(false), antialiasing(false) {
    renderColor = new GLdouble[4];
  };
};

#endif // _GEOMETRY_RENDERER_H_
