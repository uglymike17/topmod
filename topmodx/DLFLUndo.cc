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

/* $Id: DLFLUndo.cc,v 4.1 2004/02/24 20:41:44 vinod Exp $ */

#include "MainWindow.hh"

//-- Subroutines dealing with undo and redo for DLFLWindow --//

void MainWindow::clearUndoList(void) {
  StringStreamPtrList::iterator first, firstmtl, last;
	firstmtl = undoMtlList.begin();
  first = undoList.begin(); last = undoList.end();
	while ( first != last ) {
		StringStreamPtr temp = (*first); ++first;
		StringStreamPtr tempmtl = (*firstmtl); ++firstmtl;
		delete temp;	delete tempmtl;
		temp = NULL; tempmtl = NULL;
	}
  undoList.clear();
  undoMtlList.clear();
  undoCrustList.clear();
  undoFileList.clear();
  undoStateList.clear();
}

void MainWindow::clearRedoList(void)
{
	StringStreamPtrList::iterator first, firstmtl, last;
	firstmtl = redoMtlList.begin();
	first = redoList.begin(); last = redoList.end();
	while ( first != last ) {
		StringStreamPtr temp = (*first); ++first;
		StringStreamPtr tempmtl = (*firstmtl); ++firstmtl;
		delete temp;	delete tempmtl;
		temp = NULL; tempmtl = NULL;
	}
	redoList.clear();
	redoMtlList.clear();
	redoCrustList.clear();
	redoFileList.clear();
	redoStateList.clear();
}

MainWindow::FileState MainWindow::fileState() const {
	return { curFile, mSaveDirectory, mWasPrimitive };
}

// The name in the title, the folder that Save writes to, and whether the model
// is a primitive that has no file of its own yet
void MainWindow::restoreFileState(const FileState& state) {
	mSaveDirectory = state.directory;
	setCurrentFile(QDir(state.directory).filePath(state.name));
	mWasPrimitive = state.wasPrimitive;
}

// After Save As: the steps of the model, which had the name before, have the
// new one, as the model has
void MainWindow::renameUndoSteps(const FileState& before) {
	const FileState now = fileState();
	for ( std::list<FileState>* steps : { &undoFileList, &redoFileList } )
		for ( FileState& step : *steps )
			if ( step.name == before.name && step.directory == before.directory && step.wasPrimitive == before.wasPrimitive )
				step = now;
}

// Called just before the model changes: it keeps the model as it is for undo,
// and marks it modified, also with undo switched off. Opening a file or
// loading a primitive clears the mark again afterwards.
void MainWindow::undoPush(void)
{
  const ModelState before = mModelState;
  setModified(true);
     // Don't do anything unless undo is required
  if ( useUndo == false ) return;

     // Put current object on top of undo list
     // Check if we have reached undo limit, in which case remove oldest state
     // and add current state to end of list.
  if ( undoList.size() > undolimit ) {
		StringStreamPtr temp = undoList.front();
		StringStreamPtr tempmtl = undoMtlList.front();
		delete temp; delete tempmtl;
		undoList.pop_front();
		undoMtlList.pop_front();
		undoCrustList.pop_front();
		undoFileList.pop_front();
		undoStateList.pop_front();
  }

	StringStreamPtr curobj = new StringStream;
	StringStreamPtr curobjmtl = new StringStream;
	
	object.writeDLFL(*curobj, *curobjmtl);
	// object.writeMTL(*curobjmtl);
	
	undoList.push_back(curobj);
	undoMtlList.push_back(curobjmtl);
	// An undo reads the mesh back with new IDs: the crust is kept by place
	undoCrustList.push_back(DLFL::crustPlaces(&object));
	undoFileList.push_back(fileState());
	undoStateList.push_back(before);
	// Evertime a new operation is done, previous state is put into UndoList
	// At the same time the redo list should be cleared, because we have
	// nothing to redo immediately after an operation.
	clearRedoList();
}

void MainWindow::undo(void) {
	
	if ( !undoList.empty() ) {		
 		// Restore previous object
		// Put current object to end of redo list
		// Take last element of undo list and re-create current object
		StringStreamPtr curobj = new StringStream;
		StringStreamPtr curobjmtl = new StringStream;

		object.writeDLFL(*curobj, *curobjmtl);
		// object.writeMTL(*curobjmtl);

		redoList.push_back(curobj);
		redoMtlList.push_back(curobjmtl);
		redoCrustList.push_back(DLFL::crustPlaces(&object));
		redoFileList.push_back(fileState());
		redoStateList.push_back(mModelState);

		StringStreamPtr oldobj = undoList.back();
		StringStreamPtr oldobjmtl = undoMtlList.back();
		
		object.readDLFL(*oldobj,*oldobjmtl,true);
		// object.readMTL(*oldobj,true);
		DLFL::restoreCrust(&object, undoCrustList.back());

		undoList.pop_back(); delete oldobj;
		undoMtlList.pop_back(); delete oldobjmtl;
		undoCrustList.pop_back();
		// Before the mark is set, as it clears it
		restoreFileState(undoFileList.back());
		undoFileList.pop_back();
		mModelState = undoStateList.back();
		undoStateList.pop_back();
		
		active->recomputePatches();
		active->recomputeNormals();
		// Clear selection lists to avoid dangling pointers
		MainWindow::clearSelected();
		redraw();
		// Modified unless it is the model last saved or opened: also after
		// a save, and when the undo limit has dropped the oldest steps
		showModified(mModelState != mSavedState);
		mIsPrimitive = false; 
	}
	if (undoList.empty()) {
		if (mWasPrimitive)
			mIsPrimitive = true;
	}
}

void MainWindow::redo(void) {
	
  if ( !redoList.empty() ) {
		// Redo previously undone operation
		// Put current object to end of undo list
		// Take last element of redo list and re-create current object
		StringStreamPtr curobj = new StringStream;
		StringStreamPtr curobjmtl = new StringStream;
		object.writeDLFL(*curobj, *curobjmtl);
		undoList.push_back(curobj);
		undoMtlList.push_back(curobjmtl);
		undoCrustList.push_back(DLFL::crustPlaces(&object));
		undoFileList.push_back(fileState());
		undoStateList.push_back(mModelState);

		StringStreamPtr newobj = redoList.back();
		StringStreamPtr newobjmtl = redoMtlList.back();
		object.readDLFL(*newobj, *newobjmtl);
		DLFL::restoreCrust(&object, redoCrustList.back());
		redoList.pop_back(); delete newobj;
		redoMtlList.pop_back(); delete newobjmtl;
		redoCrustList.pop_back();
		restoreFileState(redoFileList.back());
		redoFileList.pop_back();
		mModelState = redoStateList.back();
		redoStateList.pop_back();

		active->recomputePatches();
		active->recomputeNormals();
		// Clear selection lists to avoid dangling pointers
		MainWindow::clearSelected();
		redraw();
		showModified(mModelState != mSavedState);
		mIsPrimitive = false;
	}
}
