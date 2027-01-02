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

#include "DLFLObject.hh"
#include "DLFLOpenEdges.hh"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>

using namespace std;

namespace DLFL {

	typedef vector<Vector3d> Vector3dArray;
	typedef vector<Vector2d> Vector2dArray;

	// Temporary array to store the vertices and face vertices
	static DLFLVertexPtrArray vertex_array;
	static DLFLFaceVertexPtrArray face_vertex_array;
	static Vector3dArray normals;
	static Vector2dArray texcoords;

	// The names of the materials in a file. Two materials of a model can have the same
	// one; in the file the second gets another, or it would come back with the color of
	// the first.
	typedef map<const DLFLMaterial*, string> MaterialNames;

	static MaterialNames namesInFile(const DLFLMaterialPtrList& materials) {
		const auto lower = [](string name) {
			for ( char& c : name ) c = char(tolower((unsigned char)c));
			return name;
		};
		set<string> all, used;
		for ( const DLFLMaterialPtr m : materials ) all.insert(lower(m->name));
		MaterialNames names;
		names[NULL] = materials.front()->name; // for a face without one
		for ( const DLFLMaterialPtr m : materials ) {
			string name = m->name;
			int n = 2;
			while ( !used.insert(lower(name)).second )
				do name = string(m->name) + "_" + to_string(n++); while ( all.count(lower(name)) );
			names[m] = name;
		}
		return names;
	}

	// The material that a file names. Without its .mtl file it isn't known yet, and
	// gets the usual color: each face needs one.
	static DLFLMaterialPtr materialNamed(DLFLObject& o, DLFLMaterialPtrList& materials, const string& name) {
		DLFLMaterialPtr m = o.findMaterial(name.c_str());
		if ( !m ) {
			m = new DLFLMaterial(name.c_str(), 0.5, 0.5, 0.5);
			materials.push_back(m);
		}
		return m;
	}



	void DLFLObject::readObject(istream& i, istream &imtl) {
		// std::cout << "reading obj file \n";
		if ( !i ) {
			cerr  << "Incomplete OBJ file." << endl;
			return;
		}

		// Clear the object first
		reset();
		// These are shared between calls, so drop what the previous file left behind
		vertex_array.clear(); normals.clear(); texcoords.clear();

		DLFLVertexPtr newvptr;
		DLFLFaceVertexPtr newfvptr;
		DLFLFacePtr newfptr;
		DLFLMaterialPtr cur_mtl = matl_list.front();
		DLFLEdge * edges = NULL;
		EdgeIndex known_edges;
		RGBColor color;
		bool matl_added = false;
		char matl_name[32];
		Vector3d xyz;
		Vector2d uv;
		char c,c2;
		int num_edges=0;

		// char *tmp = new char[512];
		// strcpy( tmp, filename );
		// dname = dirname( tmp );
		// Get file size
		// fseek( fp, 0, SEEK_END );
		// long lSize = ftell( fp );
		// rewind( fp );
		// allocate memory
		// char *buffer = new char[lSize];
		// if( buffer == NULL ) return false;
		// load the file into the buffer
		// fread( buffer, 1, lSize, fp );

		// long i = 0;
		// int currentMaterial = -1;

		// Read each line and set the Vertex, Normal, Face, Color or Texture
		while ( i ) {
			removeWhiteSpace(i); i.get(c); i.get(c2);
			// At the end of the file c and c2 still hold the previous values
			if ( !i ) break;
			if ( c == 'm' && c2 == 't'){
				string mtlfilename;
				i.get(c); i.get(c2); i.get(c); i.get(c2); i.get(c2);
				i >> mtlfilename;
				// std::cout << mtlfilename << "\n";
				// sprintf( mtlfilepath, "%s/%s", mDirname, mtlfilename );
				// std::cout << mtlfilepath << "\n";
				// ifstream file;
				// file.open(mtlfilepath);
				readMTL(imtl);
			}
			else if (c == 'u' && c2 == 's'){
				i.get(c);i.get(c);i.get(c);i.get(c);i.get(c);
				string mtlname;
				i >> mtlname;
				cur_mtl = materialNamed(*this, matl_list, mtlname);
				// std::cout << mtlname << "\t" << cur_mtl->name << "\n";
			}
			else if ( c == 'c' && c2 == ' ' ) {
				// Read a color specification
				i >> color; cur_mtl = findMaterial(color);
				if ( cur_mtl == NULL ) {                     // No matching material found
					if (matl_added == false) {
						// No new materials have been added.
						// Set default material to be this color
						setColor(color); matl_added = true;
						cur_mtl = matl_list.front();
					} 
					else {
						// Atleast 1 new material was added, but none of the
						// existing materials match this color. So create a new
						// material with this color and add it to the list
						snprintf(matl_name,sizeof(matl_name),"material%d",(int)matl_list.size());
						matl_list.push_back(new DLFLMaterial(matl_name,color));
						cur_mtl = matl_list.back();
					}
				}
			} 
			else if ( c == 'v' ) {
				if ( c2 == ' ' ) {
					// Read a vertex specification
					i >> xyz;
					// Create a new DLFLVertex
					newvptr = new DLFLVertex( xyz );
					// Add the pointer to the VertexPtr list. The list will free the memory
					addVertexPtr(newvptr);
					// Add the pointer to the local vertex_array
					// for easy access when creating the faces
					vertex_array.push_back(newvptr);
				} 
				else if ( c2 == 'n' ) {
					// Read a normal specification
					i >> xyz; 
					normals.push_back(xyz);
				} 
				else if ( c2 == 't' ) {
					// Read a texture coordinate
					i >> uv;
					texcoords.push_back(uv);
				}
			} 
			else if ( c == 'f' && c2 == ' ' ) {
				// Read a face specification: v, v/vt, v//vn or v/vt/vn for each corner.
				// Take the whole line first, so that Windows line ends, trailing spaces
				// and a last line without a line end are all handled the same way.
				string line, corner;
				getline(i, line);
				istringstream corners(line);
				// Create a new DLFLFace
				newfptr = new DLFLFace;
				bool valid = true;
				while ( valid && corners >> corner ) {
					if ( corner[0] == '#' ) break;
					// Not with a stream for each corner, which took a large part of the time
					long v = 0, vt = 0, vn = 0;
					char *at;
					v = strtol(corner.c_str(), &at, 10);
					if ( *at == '/' ) {
						if ( *++at != '/' ) vt = strtol(at, &at, 10);
						if ( *at == '/' ) vn = strtol(at + 1, &at, 10);
					}
					if ( v < 1 || v > (long)vertex_array.size() ) {
						valid = false;
						break;
					}
					// Create a new DLFLFaceVertex
					newfvptr = new DLFLFaceVertex;
					// Set the Vertex ptr field for the new face vertex
					newfvptr->vertex = vertex_array[v-1];
					if ( vt > 0 && vt <= (long)texcoords.size() ) newfvptr->texcoord = texcoords[vt-1];
					if ( vn > 0 && vn <= (long)normals.size() ) newfvptr->normal = normals[vn-1];
					// Add this new DLFLFaceVertexPtr to the new DLFLFace
					newfptr->addVertexPtr(newfvptr);
				}
				if ( !valid || newfptr->size() == 0 ) {
					cerr << "Skipping invalid OBJ face: " << line << endl;
					delete newfptr;
					continue;
				}
				// Set material for new face to be current material and
				// add pointer to new face to current material
				// std::cout << "cur_mtl->color = " << cur_mtl->color << "\n";
				newfptr->setMaterial(cur_mtl);
				
				// Add new face to the face list
				addFacePtr(newfptr);
				// Get the edges from the new face
				num_edges = newfptr->getEdges(&edges);
				// Add the edges from the new face
				addEdges(edges,num_edges,known_edges);
				// Delete the Edge array allocated by getEdges, since addEdges makes a copy
				delete [] edges; edges = NULL;
				// The rest of the line has been read already
				continue;
			}
			if ( c2 != '\n' ) readTillEOL(i);
		}

		// Clear the temporary vertex array
		vertex_array.clear();
		// Make all Vertexes, Edges and Faces unique
		makeUnique();
		// update all the EdgePtr fields for the Faces through the Edges
		updateEdgeList();
		// update all the FacePtr fields for the FaceVertexes through the Faces
		updateFaceList();
		updateOpenEdges(*this);
		
		// std::cout << "done reading obj\n;";
	}

	void DLFLObject::writeObject(ostream& o, ostream &omtl, bool with_normals, bool with_tex_coords) const {
		//write mtl file
		if (!omtl.fail())
			writeMTL(omtl);
		
		// Write out the DLFL object as an OBJ file into the given output stream
		o << "mtllib " << (mFilename ? mFilename : "untitled") << ".mtl\n";
		if ( vertex_list.empty() ) return;

		// First make the Position ID's unique for the VertexList so Vertex IDs will
		// be contiguous and monotonically increasing
		// Don't Do this, that way the IDs stay the same
		for_each(vertex_list.begin(),vertex_list.end(),makeVertexUnique);

		// Get the Position ID for the first Vertex in the list
		// -1 is because OBJ file indices start at 1 and not 0
		uint min_id = vertex_list.front()->getID() - 1;

		// Output the Vertex list
		DLFLVertexPtrList::const_iterator vf = vertex_list.begin(), vl = vertex_list.end();
		while ( vf != vl ) {
			o << *(*vf);
			++vf;
		}

		o << "# " << NumberText(vertex_list.size()) << " vertices\n\n";

		DLFLFacePtrList::const_iterator ff, fl = face_list.end();

		if ( with_normals ) {
			ff = face_list.begin();
			// Output the normals for each FaceVertex in each Face
			while ( ff != fl ) {
				(*ff)->objWriteNormals(o);
				++ff;
			}
		}
		if ( with_tex_coords ) {
			ff = face_list.begin();
			// Output the texture coordinates for each FaceVertex in each Face
			while ( ff != fl ) {
				(*ff)->objWriteTexCoords(o);
				++ff;
			}
		}
		if ( face_list.empty() ) return;
		ff = face_list.begin();
		MaterialNames names = namesInFile(matl_list);
		DLFLMaterialPtr mptr = (*ff)->material();
		o << "usemtl " << names[mptr] << "\n";						
		
		if ( with_normals ) {
			uint normal_id_start = 1;
			if ( with_tex_coords ) {
				// Output the Face list with normals and texture coords
				uint tex_id_start = 1;
				while ( ff != fl ) {
					if (mptr != (*ff)->material()){
						mptr = (*ff)->material();
						o << "usemtl " << names[mptr] << "\n";						
					}
					(*ff)->objWriteWithNormalsAndTexCoords(o,min_id,normal_id_start,tex_id_start);
					++ff;
				}
			} 
			else {
				// Output the Face list with normals only
				while ( ff != fl ) {
					if (mptr != (*ff)->material()){
						mptr = (*ff)->material();
						o << "usemtl " << names[mptr] << "\n";						
					}
					
					(*ff)->objWriteWithNormals(o,min_id,normal_id_start);
					++ff;
				}
			}
		}
		else if ( with_tex_coords ) {
			// Output the face list with texture coords but without normals
			uint tex_id_start = 1;
			while ( ff != fl ) {
				if (mptr != (*ff)->material()){
					mptr = (*ff)->material();
					o << "usemtl " << names[mptr] << "\n";						
				}
				
				(*ff)->objWriteWithTexCoords(o,min_id,tex_id_start);
				++ff;
			}
		} 
		else {
			// Output the Face list without normals or texture coordinates
			while ( ff != fl ) {
				if (mptr != (*ff)->material()){
					mptr = (*ff)->material();
					o << "usemtl " << names[mptr] << "\n";						
				}				
				(*ff)->objWrite(o,min_id);
				++ff;
			}
		}

		o << "# " << NumberText(face_list.size()) << " faces\n\n";
	}//end write object function

	void DLFLObject::readDLFL(istream& i, istream &imtl,  bool clearold) {
		// Read the object from an input stream in DLFL format
		// std:: cout << "about to read dlfl" << i << endl;
		if ( !i ) {
			cerr  << "Incomplete DLFL file." << endl;
			return;
		}

		// Clear the object first if flag is set
		// Otherwise new vertices,faces and edges will be appended to the existing lists
		if ( clearold ) reset();
		// These are shared between calls, so drop what a read that failed left behind
		vertex_array.clear(); face_vertex_array.clear();

		DLFLVertexPtr newvptr;
		DLFLFaceVertexPtr newfvptr, fvptr;
		DLFLEdgePtr neweptr;
			DLFLFacePtr newfptr;
		DLFLMaterialPtr cur_mtl = matl_list.front();
		Vector3d xyz;
		char c,c2;
		uint vindex, fvindex, fvindex1, fvindex2;

		// First line of the file should be "DLFL"
		const char dlfl[] = "DLFL";
		char compare[4];
		i.read(compare,4);
		if( strncmp(dlfl,compare,4) != 0 ) {
			cerr << "File not in DLFL format" << endl;
			return;
		}
		readTillEOL(i); c = ' ';

		//read the material
		while ( i && c != '#' ) {
			i.get(c); i.get(c2);
			if ( c == 'm' && c2 == 't'){
				readTillEOL(i); 
				// char *mtlfilename = new char[256];//, mtlfilepath[512];
				// i.get(c); i.get(c2); i.get(c); i.get(c2); i.get(c2);
				// i >> mtlfilename;
				// std::cout << mtlfilename << "\n";
				// sprintf( mtlfilepath, "%s/%s", mDirname, mtlfilename );
				// std::cout << mtlfilepath << "\n";
				// ifstream file;
				// file.open(mtlfilepath);
				readMTL(imtl);
				// file.close()
			}
		}
		
		if ( !i ) {
			cerr << "Incomplete DLFL file. Failed after mtl read." << endl;
			reset();
			return;
		}
		
		if ( c2 != '\n' ) readTillEOL(i);
		c = ' ';
		
		// Read the vertices first. Stop when we get to a '#' sign at the beginning of a line
		while ( i && c != '#' ) {
			i.get(c); i.get(c2);
			if ( c == 'v' && c2 == ' ') {
				// Read a vertex specification
				// std::cout << "reading a vertex\n";
				
				i >> xyz; readTillEOL(i);

				// Create a new DLFLVertex
				newvptr = new DLFLVertex(xyz);

				// Add the pointer to the VertexPtr list. The list will free the memory
				addVertexPtr(newvptr);

				// Add the pointer to the local vertex_array
				// for easy access when creating the face vertices
				vertex_array.push_back(newvptr);
			}
		}

		if ( !i ) {
			cerr << "Incomplete DLFL file. Failed after vertices." << endl;
			reset();
			return;
		}

		// Read the face vertices next. Stop when we get to a '#' sign at the beginning of a line
		if ( c2 != '\n' ) readTillEOL(i);
		c = ' ';
		while ( i && c != '#') {
			i.get(c); i.get(c2);
			if ( c == 'f' && c2 == 'v' ) {
				// std::cout << "reading a face vertex\n";
				
				// Read a face vertex specification
				newfvptr = new DLFLFaceVertex;

				vindex = newfvptr->readDLFL(i); readTillEOL(i);
				newfvptr->vertex = vertex_array[vindex];

				// Add the pointer to the local face_vertex_array
				// for eash access when creating the faces and edges
				face_vertex_array.push_back(newfvptr);
			}
		}

		if ( !i ) {
			cerr << "Incomplete DLFL file. failed after Face-vertices" << endl;
			reset();
			return;
		}

		// Read the edges next. Stop when we get to a '#' sign at the beginning of a line
		if ( c2 != '\n' ) readTillEOL(i);

		c = ' ';
		while ( i && c != '#') {
			i.get(c); i.get(c2);
			if ( c == 'e' && c2 == ' ' ) {
				// Read a edge specification
				// std::cout << "reading an edge\n";
				neweptr = new DLFLEdge;
				i >> fvindex1 >> fvindex2; readTillEOL(i);
				// Set the ends of the edge using the face vertex array
				neweptr->setFaceVertexPointers(face_vertex_array[fvindex1],face_vertex_array[fvindex2],false);
				// Update the EdgePtr fields of the face vertices
				neweptr->updateFaceVertices();
				// Add the edge to the edge list
				addEdgePtr(neweptr);
			}
		}

		if ( !i ) {
			cerr << "Incomplete DLFL file. Failed after edges." << endl;
			reset();
			return;
		}

			// Read the faces next. Stop when we get to a '#' sign at the beginning of a line
		if ( c2 != '\n' ) readTillEOL(i);
		c = ' ';
		while ( i && c != '#') {
			i.get(c); i.get(c2);
			if (c == 'u' && c2 == 's'){
				i.get(c);i.get(c);i.get(c);i.get(c);i.get(c);
				string mtlname;
				i >> mtlname;
				cur_mtl = materialNamed(*this, matl_list, mtlname);
				// std::cout << mtlname << "\t" << cur_mtl->name << "\n";
				readTillEOL(i);
			}
			else if ( c == 'f' && c2 == ' ' )	{
				
				// std::cout << "reading a face\n";
					// Read a face specification
				newfptr = new DLFLFace;

					// Read a face specification. Get the face vertex index and find
					// the face vertex pointer from the array and add it to the face
				c = i.peek(); 
				while ( c != '\n' )
				{
					i >> fvindex;
					fvptr = face_vertex_array[fvindex];
					newfptr->addVertexPtr(fvptr);
					c = i.peek();
				}
				readTillEOL(i);

				// Set material for new face to be current material and
				// add pointer to new face to current material
				newfptr->setMaterial(cur_mtl);

				// Update the FacePtr fields of the face vertices
				// and add the face vertices to the face vertex list of vertices
				newfptr->updateFacePointers();
				newfptr->addFaceVerticesToVertices();

				// Add the face to the face list
				addFacePtr(newfptr);
			}
		}

		// Clear the temporary vertex array and face vertex array
		vertex_array.clear();
		face_vertex_array.clear();
		assignID();

		// Make all Vertexes, Edges and Faces unique
		makeUnique();
		updateOpenEdges(*this);
		
		// printVertexList();
		// printFaceList();
		// // printFaceVertexList();
		// printEdgeList();
	}

	void DLFLObject::writeDLFL(ostream& o, ostream &omtl, bool reverse_faces) const {
		//write the mtl file if it exists
		if (!omtl.fail()){
			// std::cout<<"mtl file did not fail.\n";
			writeMTL(omtl);	
		}
		// Write the object in DLFL format into give output stream
		// Write marker at beginning indicating DLFL format
		o << "DLFL" << endl;
		o << "mtllib " << (mFilename ? mFilename : "untitled") << ".mtl" << endl;
		o << "#\n";

		// std::cout << "writing dlfl\t" << mFilename << "\n";
		
		// Write the vertex list next. Update the vertex index also
		DLFLVertexPtrList::const_iterator vf = vertex_list.begin(), vl = vertex_list.end();
		uint vindex = 0;
		while ( vf != vl ) {
			(*vf)->writeDLFL(o,vindex++);
			++vf;
		}
		o << "#\n";

		// Write the face vertices and update the face vertex index also
		DLFLFacePtrList::const_iterator ff = face_list.begin(), fl = face_list.end();		
		DLFLFacePtr fptr;
		uint fvindex = 0;
		while ( ff != fl ) {
			fptr = (*ff);
			DLFLFaceVertexPtr head;
			head = fptr->front();
			if ( head ) {
				DLFLFaceVertexPtr current = head;
				current->writeDLFL(o,fvindex++);
				current = current->next();
				while ( current != head ) {
					current->writeDLFL(o,fvindex++);
					current = current->next();
				}
			}
			++ff;
		}
		o << "#\n";

		// Write the edge list
		DLFLEdgePtrList::const_iterator ef = edge_list.begin(), el = edge_list.end();
		if ( reverse_faces ) {
			while ( ef != el ) {
				(*ef)->writeDLFLReverse(o);
				++ef;
			}
		}
		else {
			while ( ef != el ) {
				(*ef)->writeDLFL(o);
				++ef;
			}
		}

		o << "#\n";
		// Write the face list
		ff = face_list.begin(); fl = face_list.end();
		// A material is only written when it differs from that of the face before it. The
		// reader starts with the first one.
		MaterialNames names = namesInFile(matl_list);
		DLFLMaterialPtr mptr = matl_list.front();
		if ( reverse_faces ) {
			while ( ff != fl ) {
				if (mptr != (*ff)->material()){
					mptr = (*ff)->material();
					o << "usemtl " << names[mptr] << "\n";						
				}				
				(*ff)->writeDLFLReverse(o);
				++ff;
			}
		}
		else {
			while ( ff != fl ) {
				if (mptr != (*ff)->material()){
					mptr = (*ff)->material();
					o << "usemtl " << names[mptr] << "\n";						
				}				
				(*ff)->writeDLFL(o);
				++ff;
			}
		}
		o << "#\n";
	}

	bool DLFLObject::readMTL( istream &i ) {
		char c,c2;
		double r,g,b;
		if ( !i ) {
			cerr  << "Incomplete MTL file." << endl;
			return false;
		}
		// RGBColor color;
		string mtlname;
		
		while ( i ) {
			removeWhiteSpace(i); i.get(c); i.get(c2);
			// At the end of the file c and c2 still hold the previous values
			if ( !i ) break;
			if ( c == 'n' && c2 == 'e'){
				i.get(c); i.get(c2); i.get(c); i.get(c2); i.get(c2);
				i >> mtlname; 
			}
			else if (c == 'K' && c2 == 'd'){
				i.get(c);
				i >> r >> g >> b;
				// Every model has the first material already, and each save writes it
				if ( matl_list.front()->equals(mtlname.c_str()) ) matl_list.front()->setColor(r,g,b);
				else matl_list.push_back(new DLFLMaterial(mtlname.c_str(),r,g,b));
			}
			if ( c2 != '\n' ) readTillEOL(i);
		}
		return true;
	}
	
	bool DLFLObject::writeMTL( ostream& o ) const {

		// newmtl blinn1SG
		// illum 4
		// Kd 0.06 0.50 0.03
		// Ka 0.00 0.00 0.00
		// Tf 1.00 1.00 1.00
		// Ni 1.00
		// Ks 0.50 0.50 0.50
		// newmtl initialShadingGroup
		// illum 4
		// Kd 0.50 0.50 0.50
		// Ka 0.00 0.00 0.00
		// Tf 1.00 1.00 1.00
		// Ni 1.00
		if (o){
			//test by dave...
			//store the material color in the diffuse channel
			MaterialNames names = namesInFile(matl_list);
			DLFLMaterialPtrList::const_iterator mf = matl_list.begin(), ml = matl_list.end();
			while ( mf != ml ) {
				o <<  "newmtl " << names[*mf] << "\n"
					<< "illum 4\n" 
					<< "Kd " << NumberText((*mf)->color.r) << " " << NumberText((*mf)->color.g) << " " << NumberText((*mf)->color.b) << "\n" 
					<< "Ka 0.00 0.00 0.00\n" 
					<< "Tf 1.00 1.00 1.00\n"
					<< "Ni 1.00\n"
					<< "Ks 0.00 0.00 0.00\n";
				++mf;
			}
		}
		else{
			// std::cout << "not valid mtl filestream\n";
			return false;
		}
		return true;
		
	}

	void DLFLObject::writeLG3d(ostream& o, bool selected) const {

		Vector3dArray coords; size_t i=0, j=0;		
		if (selected){
			vector<DLFLFacePtr>::const_iterator ff = this->sel_fptr_array.begin(), 
																		fl = this->sel_fptr_array.end();
			// Write the object in LG3d (*.m) format for use with the LiveGraphics3D live.jar java archive from Mathworld.com
			o << "Graphics3D[{";

			while ( ff != fl ) {
				//format: Polygon[{ {x,y,z}, {x,y,z}, {x,y,z}, {x,y,z} }],
				o << "Polygon[{";
				(*ff)->getVertexCoords(coords);
				for (i=0; i < coords.size(); i++){
					o << "{" << coords[i][0] << "," << coords[i][1] << "," << coords[i][2] << "}"; 
					if (i != coords.size()-1){
						o << ",";
					}
				}
				o << "}]";
				if ( j < num_faces()-1){
					o << ",";
				}
				++ff; j++;
			}
			//close out the file and make sure it doesn't have a "box" around it
			o << "}, { Boxed -> False }]";
			
		}
		else {
			DLFLFacePtrList::const_iterator ff, fl;
			ff = face_list.begin(); 
			fl = face_list.end();
			// Write the object in LG3d (*.m) format for use with the LiveGraphics3D live.jar java archive from Mathworld.com
			o << "Graphics3D[{";

			while ( ff != fl ) {
				//format: Polygon[{ {x,y,z}, {x,y,z}, {x,y,z}, {x,y,z} }],
				o << "Polygon[{";
				(*ff)->getVertexCoords(coords);
				for (i=0; i < coords.size(); i++){
					o << "{" << coords[i][0] << "," << coords[i][1] << "," << coords[i][2] << "}"; 
					if (i != coords.size()-1){
						o << ",";
					}
				}
				o << "}]";
				if ( j < num_faces()-1){
					o << ",";
				}
				++ff; j++;
			}
			//close out the file and make sure it doesn't have a "box" around it
			o << "}, { Boxed -> False }]";
		}
	}
	
	// Writes the triangle a, b, c for an STL file
	static void writeFacet(ostream& o, const Vector3d& a, const Vector3d& b, const Vector3d& c) {
		Vector3d normal = (b - a) % (c - a);
		const double length = norm(normal); // normalize() skips small triangles
		if ( length > 0 ) normal *= 1/length;
		const auto write = [&o](const Vector3d& v) { // + 0.0, so that there is no -0: the reader makes it 0
			o << NumberText(v[0] + 0.0) << " " << NumberText(v[1] + 0.0) << " " << NumberText(v[2] + 0.0) << "\n";
		};
		o << "  facet normal ";
		write(normal);
		o << "    outer loop\n";
		for ( const Vector3d* p : { &a, &b, &c } ) {
			o << "      vertex  ";
			write(*p);
		}
		o << "    endloop\n";
		o << "  endfacet\n";
	}

	// STL holds only triangles. A face with more sides is written as triangles
	// around the point in its middle, as triangulateAllFaces() makes them, but
	// without changing the model or needing a copy of it.
	void DLFLObject::writeSTL(ostream& o) const {
		Vector3dArray coords;
		o << "solid ascii\n";
		for ( const DLFLFacePtr face : face_list ) {
			face->getVertexCoords(coords);
			const size_t n = coords.size();
			if ( n == 3 ) writeFacet(o, coords[0], coords[1], coords[2]);
			if ( n < 4 ) continue;
			Vector3d middle;
			for ( const Vector3d& p : coords ) middle += p;
			middle /= double(n);
			for ( size_t i = 0; i < n; i++ ) writeFacet(o, middle, coords[i], coords[(i + 1) % n]);
		}
		o << "endsolid ascii";
	}
	
} // end namespace
