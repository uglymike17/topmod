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

#include <new>

//-- Subroutines dealing with undo and redo for DLFLWindow --//

void MainWindow::clearUndoList(void) {
	undoList.clear();
}

void MainWindow::clearRedoList(void) {
	redoList.clear();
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
	for ( std::list<UndoStep>* steps : { &undoList, &redoList } )
		for ( UndoStep& step : *steps )
			if ( step.file.name == before.name && step.file.directory == before.directory && step.file.wasPrimitive == before.wasPrimitive )
				step.file = now;
}

MainWindow::Transforms MainWindow::transforms() const {
	return { object.position, object.scale_factor, object.rotation, DLFLObject::tr };
}

void MainWindow::restoreTransforms(const Transforms& state) {
	object.position = state.position;
	object.scale_factor = state.scale;
	object.rotation = state.rotation;
	DLFLObject::tr = state.shown;
	showTransforms();
}

// The boxes under Transforms, after anything else than the boxes has changed the values
void MainWindow::showTransforms() {
	mBasicsMode->showTransforms(object.position, object.scale_factor);
}

const char* const MainWindow::noMemoryText = QT_TRANSLATE_NOOP("MainWindow", "There isn't enough memory for an undo step, so the model stays as it is. Edit > Clear Undo List frees some memory.");

// Called just before the model changes: it keeps the model as it is for undo,
// and marks it modified, also with undo switched off. Opening a file or
// loading a primitive clears the mark again afterwards. False if there isn't
// enough memory: then nothing has changed, and the model must stay as it is.
bool MainWindow::keepUndoStep(void)
{
	// Don't store anything unless undo is required
	if ( useUndo ) try {
		std::list<UndoStep> step; // even an empty list can take memory
		step.push_back({ DLFL::StoredModel(object), DLFL::crustPlaces(&object), fileState(), mModelState, transforms() });
		// At the limit, the oldest step goes
		if ( undoList.size() > undolimit ) undoList.pop_front();
		undoList.splice(undoList.end(), step);
		// There is nothing to redo immediately after an operation
		clearRedoList();
	} catch ( const std::bad_alloc& ) {
		return false;
	}
	setModified(true);
	return true;
}

// The same, and it says so when there isn't enough memory
bool MainWindow::undoPush(void)
{
	if ( keepUndoStep() ) return true;
	QMessageBox::warning(this, tr("TopMod27"), tr(noMemoryText));
	return false;
}

// Undo and redo: the model goes to the end of one list, and the last step of
// the other one takes its place. Whatever needs memory comes first, so that
// without enough of it nothing has changed.
bool MainWindow::exchangeStep(std::list<UndoStep>& from, std::list<UndoStep>& to) {
	const UndoStep& step = from.back();
	try {
		std::list<UndoStep> now;
		now.push_back({ DLFL::StoredModel(object), DLFL::crustPlaces(&object), fileState(), mModelState, transforms() });
		DLFLObject model;
		step.model.restore(model);
		DLFL::restoreCrust(&model, step.crust);
		object.swap(model);
		to.splice(to.end(), now);
	} catch ( const std::bad_alloc& ) {
		QMessageBox::warning(this, tr("TopMod27"), tr(noMemoryText));
		return false;
	}
	// Before the mark is set, as it clears it
	restoreFileState(step.file);
	mModelState = step.state;
	restoreTransforms(step.transforms);
	from.pop_back();

	active->recomputePatches();
	active->recomputeNormals();
	// Clear selection lists to avoid dangling pointers
	MainWindow::clearSelected();
	redraw();
	// Modified unless it is the model last saved or opened: also after
	// a save, and when the undo limit has dropped the oldest steps
	showModified(mModelState != mSavedState);
	mIsPrimitive = false;
	return true;
}

void MainWindow::undo(void) {
	if ( !undoList.empty() && !exchangeStep(undoList, redoList) ) return;
	if ( undoList.empty() && mWasPrimitive ) mIsPrimitive = true;
}

void MainWindow::redo(void) {
	if ( !redoList.empty() ) exchangeStep(redoList, undoList);
}
