/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _DLFL_PICTURE_HH_
#define _DLFL_PICTURE_HH_

/**
 * \file DLFLPicture.hh
 * Which place of a picture belongs to each corner of a face, as OBJ files count
 * it: from (0, 0) at the bottom left of the picture to (1, 1) at the top right
 */

#include "DLFLObject.hh"

namespace DLFL {

  //! False if the texture coordinates of all corners are the same, as in a model
  //! that never got any: then they say nothing about where the picture goes
  bool hasTextureCoordinates(const DLFLObject& object);

  //! The whole picture on a face with these corners, upright and not mirrored when
  //! the face is seen from its front.
  /*!
    Up is y. On a face that looks up it is -z, and on one that looks down z, as when
    the model is tilted towards the viewer. Four corners get the corners of the
    picture; with another number of corners, it is fitted to the outline.
  */
  void wholePicture(const Vector3dArray& corners, Vector2dArray& places);

  //! Gives each face wholePicture()
  void assignWholePictures(DLFLObject& object);

  //! Lays the picture on the model from six sides: front, back, right, left, top and
  //! bottom. Each face gets it from the side that it looks at most, and it is as large
  //! as the model from there.
  void assignPictureAround(DLFLObject& object);

}

#endif /* _DLFL_PICTURE_HH_ */
