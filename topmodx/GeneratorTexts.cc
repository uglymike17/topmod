/*
 * The texts of the generators that come with TopMod27, for their translation:
 * lupdate doesn't look into the scripts. Each text is as in the list GENERATOR of
 * its script; python_tests says if one is missing here. A script of the user can use
 * them too, and what it has of its own is shown as it is.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file GeneratorTexts.cc
 */

#include "GeneratorOptions.hh"

#include <QCoreApplication>

const QList<const char*>& generatorTexts() {
	static const QList<const char*> texts = {
		// branching.py
		QT_TRANSLATE_NOOP("Generators", "Branching"),
		QT_TRANSLATE_NOOP("Generators", "Growth"),
		QT_TRANSLATE_NOOP("Generators", "Branches that grow from the bottom towards random points, thicker near their start."),
		QT_TRANSLATE_NOOP("Generators", "Seed"),
		QT_TRANSLATE_NOOP("Generators", "Another number gives other points"),
		QT_TRANSLATE_NOOP("Generators", "Points"),
		QT_TRANSLATE_NOOP("Generators", "How many points it grows towards: more give more branches"),
		QT_TRANSLATE_NOOP("Generators", "Branch length"),
		QT_TRANSLATE_NOOP("Generators", "Of the straight pieces that it grows by: shorter ones bend more smoothly"),
		QT_TRANSLATE_NOOP("Generators", "Thickness at the start"),
		QT_TRANSLATE_NOOP("Generators", "Of the stem at the bottom; the whole is about 2 high"),
		QT_TRANSLATE_NOOP("Generators", "Thickness at the tips"),
		QT_TRANSLATE_NOOP("Generators", "Of the last branches: thinner ones need a finer grid, and more time"),
		// fractals.py
		QT_TRANSLATE_NOOP("Generators", "Fractals"),
		QT_TRANSLATE_NOOP("Generators", "Mathematical"),
		QT_TRANSLATE_NOOP("Generators", "The Menger sponge up to level 3, with its outer faces only, and the Sierpinski tetrahedron up to level 6. The parts of the Sierpinski tetrahedron touch only in points, so they fall apart in a 3D print: \"Joined\" makes one solid piece."),
		QT_TRANSLATE_NOOP("Generators", "Fractal"),
		QT_TRANSLATE_NOOP("Generators", "Which one to make"),
		QT_TRANSLATE_NOOP("Generators", "Menger sponge"),
		QT_TRANSLATE_NOOP("Generators", "Sierpinski tetrahedron"),
		QT_TRANSLATE_NOOP("Generators", "Level"),
		QT_TRANSLATE_NOOP("Generators", "How often the parts are divided again: up to 3 for the sponge, up to 6 for the tetrahedron"),
		QT_TRANSLATE_NOOP("Generators", "Joined"),
		QT_TRANSLATE_NOOP("Generators", "Joins the parts of the Sierpinski tetrahedron with small bridges into one solid piece, for 3D printing. The sponge always is one piece."),
		// lattice.py
		QT_TRANSLATE_NOOP("Generators", "Lattice"),
		QT_TRANSLATE_NOOP("Generators", "Structural"),
		QT_TRANSLATE_NOOP("Generators", "Bars inside a box, in a pattern that repeats in each direction."),
		QT_TRANSLATE_NOOP("Generators", "Pattern"),
		QT_TRANSLATE_NOOP("Generators", "Where the bars of a cell run: along its edges; from its middle to its corners; across its sides; across its sides and between their middles; or as in a roof, two square grids with sloping bars between them"),
		QT_TRANSLATE_NOOP("Generators", "Cubic"),
		QT_TRANSLATE_NOOP("Generators", "Body-centred"),
		QT_TRANSLATE_NOOP("Generators", "Face-centred"),
		QT_TRANSLATE_NOOP("Generators", "Octet"),
		QT_TRANSLATE_NOOP("Generators", "Space frame"),
		QT_TRANSLATE_NOOP("Generators", "Cells in x"),
		QT_TRANSLATE_NOOP("Generators", "How many cells side by side"),
		QT_TRANSLATE_NOOP("Generators", "Cells in y"),
		QT_TRANSLATE_NOOP("Generators", "How many cells on top of each other"),
		QT_TRANSLATE_NOOP("Generators", "Cells in z"),
		QT_TRANSLATE_NOOP("Generators", "How many cells behind each other"),
		QT_TRANSLATE_NOOP("Generators", "Bar thickness"),
		QT_TRANSLATE_NOOP("Generators", "Of a bar, as a part of the width of a cell"),
		QT_TRANSLATE_NOOP("Generators", "Resolution"),
		QT_TRANSLATE_NOOP("Generators", "Grid cells across one cell of the lattice: more is finer, and slower"),
		// tpms.py
		QT_TRANSLATE_NOOP("Generators", "Minimal Surfaces"),
		QT_TRANSLATE_NOOP("Generators", "Surfaces that part space into two winding channels and repeat in all directions."),
		QT_TRANSLATE_NOOP("Generators", "Surface"),
		QT_TRANSLATE_NOOP("Generators", "Which of the surfaces"),
		QT_TRANSLATE_NOOP("Generators", "Gyroid"),
		QT_TRANSLATE_NOOP("Generators", "Schwarz P"),
		QT_TRANSLATE_NOOP("Generators", "Diamond"),
		QT_TRANSLATE_NOOP("Generators", "Neovius"),
		QT_TRANSLATE_NOOP("Generators", "Style"),
		QT_TRANSLATE_NOOP("Generators", "The surface with a thickness, or one of its two channels as a solid"),
		QT_TRANSLATE_NOOP("Generators", "Shell"),
		QT_TRANSLATE_NOOP("Generators", "One side filled"),
		QT_TRANSLATE_NOOP("Generators", "Inside"),
		QT_TRANSLATE_NOOP("Generators", "What the surface is cut to"),
		QT_TRANSLATE_NOOP("Generators", "Cube"),
		QT_TRANSLATE_NOOP("Generators", "Ball"),
		QT_TRANSLATE_NOOP("Generators", "Size"),
		QT_TRANSLATE_NOOP("Generators", "The width of the cube or ball"),
		QT_TRANSLATE_NOOP("Generators", "Periods"),
		QT_TRANSLATE_NOOP("Generators", "How often the pattern repeats across the width"),
		QT_TRANSLATE_NOOP("Generators", "Thickness"),
		QT_TRANSLATE_NOOP("Generators", "Of a shell, in the units of the size; not for a filled side"),
		QT_TRANSLATE_NOOP("Generators", "Grid cells across the width: more is finer, and slower"),
		// voronoi.py
		QT_TRANSLATE_NOOP("Generators", "Voronoi Frame"),
		QT_TRANSLATE_NOOP("Generators", "Round bars along the edges of the parts into which random points divide a cube."),
		QT_TRANSLATE_NOOP("Generators", "The width of the cube"),
		QT_TRANSLATE_NOOP("Generators", "Cells"),
		QT_TRANSLATE_NOOP("Generators", "How many points share the cube"),
		QT_TRANSLATE_NOOP("Generators", "Bar radius"),
		QT_TRANSLATE_NOOP("Generators", "Of the bars, in the units of the size"),
		QT_TRANSLATE_NOOP("Generators", "Another number gives another frame"),
	};
	return texts;
}

QString generatorText(const std::string& text) {
	return text.empty() ? QString() : QCoreApplication::translate("Generators", text.c_str());
}
