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

#ifndef _TEXTURED_RENDERER_HH_
#define _TEXTURED_RENDERER_HH_

/*
  TexturedRenderer
  A renderer for DLFL objects, derived from DLFLRenderer
  Renders with face-vertex normals, without material colors or fave-vertex colors.
  Renders with a texture, which it shares with the TexturedLitRenderer
*/
#include "../DLFLRenderer.hh"
#include "../Texture.hh"

class TexturedRenderer;
typedef TexturedRenderer * TexturedRendererPtr;

class TexturedRenderer : public DLFLRenderer {

public :

  /* The texture of all textured renderers */
  static inline Texture texture;

  TexturedRenderer() : DLFLRenderer() { }

  TexturedRenderer(QColor wc, double wt, QColor sc, double st, QColor vc, double vt, QColor fc, double ft, QColor nc, double nt)
    : DLFLRenderer(wc, wt, sc, st, vc, vt, fc, ft, nc, nt) { }

  bool isValid(void) {
    return texture.isValid();
  }

  /* Implement render function. Doesn't render without a texture */
  virtual int render(DLFLObjectPtr object) {
    if ( isValid() == false ) return -1;

		if (DLFLRenderer::antialiasing){
	    glEnable( GL_LINE_SMOOTH );
			glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);									// Set Line Antialiasing
		}
		else {
	    glDisable( GL_LINE_SMOOTH );
		}

    glEnable(GL_CULL_FACE);
    setCulling();
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glColor3f(1.0,1.0,1.0);
    glEnable(GL_TEXTURE_2D);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    texture.bind();
    //object->plainRenderT();
    gr->render( object );
    glDisable(GL_TEXTURE_2D);
    drawOverlays(object);
    glDisable(GL_CULL_FACE);
    return 0;
  }

  virtual void setState( ) {
    gr->useLighting = false;
		gr->useColorable = false; 
    gr->useMaterial = false;
    gr->useTexture = true;
    gr->useOutline = false;
  }
};

#endif /* #ifndef _TEXTURED_RENDERER_HH_ */
