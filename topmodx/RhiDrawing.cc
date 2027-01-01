/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "RhiDrawing.hh"
#include "DrawingShapes.hh"

#include <QFile>
#include <QFloat16>
#include <rhi/qrhi.h>

#include <cmath>
#include <cstddef>
#include <map>

using namespace drawing_data;

namespace {

// As the shaders have them (std140)
struct Values {
	float matrix[16];
	float color[4];
	float area[2];
	float width, nearPart;
	qint32 kind, colors, sides, textured, within, lines, unused[2];
};
static_assert(sizeof(Values) == 128, "the shaders have another size");

// The shaders, and what they get. Pipelines that share something here must find the same
// textures at the same numbers: the Direct3D of Qt 6.11 doesn't bind them again for another
// pipeline.
enum Pipe { Faces, TexturedFaces, FlatFaces, Lines, ColoredLines, Dots, ColoredDots, Patches, LinesOfPatches, DotsOfPatches, Overlay };
enum Resources { Plain, WithTexture, PatchColors, PatchNormals, PatchPoints, WithOverlay };
struct PipeKind { const char *vertex, *fragment; QRhiGraphicsPipeline::Topology topology; Resources resources; };
const PipeKind pipeKinds[] = {
	{ "faces.vert", "faces.frag", QRhiGraphicsPipeline::Triangles, Plain },
	{ "faces_textured.vert", "faces_textured.frag", QRhiGraphicsPipeline::Triangles, WithTexture },
	{ "faces.vert", "faces.frag", QRhiGraphicsPipeline::Triangles, Plain },
	{ "lines.vert", "lines.frag", QRhiGraphicsPipeline::TriangleStrip, Plain },
	{ "lines_textured.vert", "lines_textured.frag", QRhiGraphicsPipeline::TriangleStrip, WithTexture },
	{ "dots.vert", "faces.frag", QRhiGraphicsPipeline::TriangleStrip, Plain },
	{ "dots_textured.vert", "faces_textured.frag", QRhiGraphicsPipeline::TriangleStrip, WithTexture },
	{ "patches.vert", "faces.frag", QRhiGraphicsPipeline::Triangles, PatchColors },
	{ "lines_patches.vert", "lines.frag", QRhiGraphicsPipeline::Triangles, PatchNormals },
	{ "dots_patches.vert", "faces.frag", QRhiGraphicsPipeline::TriangleStrip, PatchPoints },
	{ "overlay.vert", "overlay.frag", QRhiGraphicsPipeline::TriangleStrip, WithOverlay } };

QShader shader(const char *name) {
	QFile file(QString(":/shaders/%1.qsb").arg(name));
	return file.open(QIODevice::ReadOnly) ? QShader::fromSerialized(file.readAll()) : QShader();
}

QRhiVertexInputLayout inputOf(Pipe pipe) {
	using A = QRhiVertexInputAttribute;
	QRhiVertexInputLayout layout;
	const auto set = [&layout](size_t size, bool each, std::initializer_list<A> attributes) {
		layout.setBindings({ QRhiVertexInputBinding(quint32(size), each ? QRhiVertexInputBinding::PerInstance : QRhiVertexInputBinding::PerVertex) });
		layout.setAttributes(attributes);
	};
	switch ( pipe ) {
	case Faces: set(sizeof(Corner), false, { { 0, 0, A::Float3, offsetof(Corner, place) }, { 0, 1, A::Float3, offsetof(Corner, light) }, { 0, 2, A::UNormByte4, offsetof(Corner, material) } }); break;
	case TexturedFaces: set(sizeof(Corner), false, { { 0, 0, A::Float3, offsetof(Corner, place) }, { 0, 1, A::Float3, offsetof(Corner, light) }, { 0, 2, A::UNormByte4, offsetof(Corner, material) },
		{ 0, 3, A::Float2, offsetof(Corner, picture) } }); break;
	// Only places. The shader is the same, and doesn't look at the others with this color.
	case FlatFaces: set(sizeof(Dot), false, { { 0, 0, A::Float3, 0 }, { 0, 1, A::Float3, 0 }, { 0, 2, A::UNormByte4, 0 } }); break;
	case Lines: set(sizeof(Line), true, { { 0, 0, A::Float3, offsetof(Line, from) }, { 0, 1, A::Float3, offsetof(Line, to) } }); break;
	case ColoredLines: set(sizeof(ColoredLine), true, { { 0, 0, A::Float3, offsetof(ColoredLine, from) }, { 0, 1, A::Float3, offsetof(ColoredLine, to) },
		{ 0, 2, A::Float4, offsetof(ColoredLine, fromColor) }, { 0, 3, A::Float4, offsetof(ColoredLine, toColor) },
		{ 0, 4, A::Float2, offsetof(ColoredLine, fromPicture) }, { 0, 5, A::Float2, offsetof(ColoredLine, toPicture) } }); break;
	case Dots: set(sizeof(Dot), true, { { 0, 0, A::Float3, 0 } }); break;
	case ColoredDots: set(sizeof(ColoredDot), true, { { 0, 0, A::Float3, offsetof(ColoredDot, place) }, { 0, 1, A::Float4, offsetof(ColoredDot, color) },
		{ 0, 2, A::Float2, offsetof(ColoredDot, picture) } }); break;
	// These know their places themselves
	case Patches: case LinesOfPatches: case DotsOfPatches: case Overlay: break;
	}
	return layout;
}

// Lines or points on the graphics device
struct Shapes {
	std::unique_ptr<QRhiBuffer> buffer;
	quint32 count = 0;
	Print print;
	bool sent = false;
};

// Some of the patches: as many as fit into one texture
struct PatchPart {
	std::unique_ptr<QRhiTexture> points, colors, normals;
	std::unique_ptr<QRhiShaderResourceBindings> colored, lined, dotted; // PatchColors, PatchNormals, PatchPoints
	quint32 count;
	QRhiShaderResourceBindings *resourcesOf(Pipe pipe) const { return (pipe == Patches ? colored : pipe == LinesOfPatches ? lined : dotted).get(); }
};

// Something to draw, and how. The values go to the graphics device first, those of the
// whole picture together.
struct Call {
	QRhiGraphicsPipeline *pipeline;
	QRhiShaderResourceBindings *resources;
	QRhiBuffer *vertices;      // or NULL
	quint32 from;              // where they begin, in bytes
	QRhiBuffer *indices;       // or NULL
	quint32 count, instances;
	QRect area;                // of the view, in pixels from the bottom left
	float depths[2];           // the part of the depth that it is drawn into
	Values values;
};

}

struct RhiDrawing::Graphics {
	QRhi *rhi;
	QVector<quint32> targetFormat;
	int samples;
	bool works = false;
	double leastWidth = 0.5, widthStep = 0.125; // of lines
	int largestTexture;        // its width and height

	std::map<int, std::unique_ptr<QRhiGraphicsPipeline>> pipelines; // made when they are needed first
	std::unique_ptr<QRhiBuffer> values;
	quint32 valuesStep;        // the values of the next call begin so many bytes later
	std::unique_ptr<QRhiShaderResourceBindings> plain, textured, overlay;

	std::unique_ptr<QRhiBuffer> corners, triangles;
	quint32 triangleIndices = 0;
	std::vector<SmallFace> smallFaces;
	Print facePrint;
	bool facesSent = false;
	Shapes edges, vertices, middles, normals;
	Shapes chosenVertices, chosenEdges, chosenFaces, chosenLines, chosenDots, chosenCorners;
	Print chosenFacePrint;
	bool chosenFacesSent = false;

	std::vector<PatchPart> patchParts;
	std::unique_ptr<QRhiBuffer> patchTriangles;
	quint32 patchIndices = 0;
	Print patchPrint;
	bool patchesSent = false, patchNormalsSent = false;

	std::unique_ptr<QRhiTexture> overlayPicture, nothing;
	// The texture for each PictureWithin. Qt keeps the settings of a sampler with the texture
	// in OpenGL, so there each needs its own copy; the others have only the first.
	std::unique_ptr<QRhiTexture> pictures[4];
	std::unique_ptr<QRhiSampler> sampler, pictureSamplers[4]; // these for each PictureWithin
	bool samplersFullSize = false;
	int pictureNumbers[4] = { -1, -1, -1, -1 };
	bool usedWithin[4] = { false, false, false, false }; // by the faces

	// The picture that is being drawn. Its lines and points that have their own colors are
	// other ones each time.
	QRhiRenderTarget *target = nullptr;
	std::vector<Call> calls;
	std::vector<ColoredLine> coloredLines;
	std::vector<ColoredDot> coloredDots;
	std::unique_ptr<QRhiBuffer> coloredLineBuffer, coloredDotBuffer;
	double depthFrom = 0, depthTo = 1;
	QRect area;
	bool failed = false;

	Graphics(QRhi *r, QRhiRenderTarget *t) : rhi(r), targetFormat(t->renderPassDescriptor()->serializedFormat()), samples(t->sampleCount()) {
		largestTexture = rhi->resourceLimit(QRhi::TextureSizeMax);
		valuesStep = quint32(rhi->ubufAligned(sizeof(Values)));
		values.reset(rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 16*valuesStep));
		plain.reset(rhi->newShaderResourceBindings());
		plain->setBindings({ valuesBinding() });
		coloredLineBuffer.reset(rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::VertexBuffer, 16*sizeof(ColoredLine)));
		coloredDotBuffer.reset(rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::VertexBuffer, 16*sizeof(ColoredDot)));

		sampler.reset(rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None, QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge));
		overlayPicture.reset(rhi->newTexture(QRhiTexture::RGBA8, QSize(1, 1)));
		nothing.reset(rhi->newTexture(QRhiTexture::RGBA8, QSize(1, 1)));
		works = nothing->create() && makePictureSamplers(false) && bindTexture() && values->create() && plain->create() && coloredLineBuffer->create() && coloredDotBuffer->create() && sampler->create() && overlayPicture->create() && bindOverlay();
		if ( !works ) qWarning("QRhi can't make what the drawing needs");
	}

	QRhiShaderResourceBinding valuesBinding() const {
		return QRhiShaderResourceBinding::uniformBufferWithDynamicOffset(0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, values.get(), sizeof(Values));
	}
	// Smooth where the texture is shown smaller, and sharp pixels where larger. Or, for a
	// comparison, only its full size, and smooth: that needs no choice at all.
	bool makePictureSamplers(bool onlyFullSize) {
		samplersFullSize = onlyFullSize;
		for ( int within = 0; within < 4; within++ ) {
			pictureSamplers[within].reset(rhi->newSampler(onlyFullSize ? QRhiSampler::Linear : QRhiSampler::Nearest, QRhiSampler::Linear, onlyFullSize ? QRhiSampler::None : QRhiSampler::Linear,
				within & WithinAcross ? QRhiSampler::ClampToEdge : QRhiSampler::Repeat, within & WithinDown ? QRhiSampler::ClampToEdge : QRhiSampler::Repeat));
			if ( !pictureSamplers[within]->create() ) return false;
		}
		return true;
	}
	bool ownCopies() const { return rhi->backend() == QRhi::OpenGLES2; }
	bool bindTexture() {
		textured.reset(rhi->newShaderResourceBindings());
		std::vector<QRhiShaderResourceBinding> all = { valuesBinding() };
		for ( int within = 0; within < 4; within++ ) {
			QRhiTexture *picture = pictures[ownCopies() ? within : 0].get();
			all.push_back(QRhiShaderResourceBinding::sampledTexture(1 + within, QRhiShaderResourceBinding::FragmentStage, picture ? picture : nothing.get(), pictureSamplers[within].get()));
		}
		textured->setBindings(all.begin(), all.end());
		return textured->create();
	}
	QRhiShaderResourceBindings *resourcesOf(Pipe pipe) const {
		const Resources r = pipeKinds[pipe].resources;
		if ( r == PatchColors || r == PatchNormals || r == PatchPoints ) return patchParts.front().resourcesOf(pipe);
		return (r == Plain ? plain : r == WithTexture ? textured : overlay).get();
	}
	bool bindOverlay() {
		overlay.reset(rhi->newShaderResourceBindings());
		overlay->setBindings({ QRhiShaderResourceBinding::sampledTexture(1, QRhiShaderResourceBinding::FragmentStage, overlayPicture.get(), sampler.get()) });
		return overlay->create();
	}

	QRhiGraphicsPipeline *pipeline(Pipe pipe, QRhiGraphicsPipeline::CullMode cull, bool depth) {
		std::unique_ptr<QRhiGraphicsPipeline>& made = pipelines[(int(pipe)*3 + int(cull))*2 + int(depth)];
		if ( made ) return made.get();
		const PipeKind& kind = pipeKinds[pipe];
		const QShader vertex = shader(kind.vertex), fragment = shader(kind.fragment);
		if ( !vertex.isValid() || !fragment.isValid() ) { qWarning("The shaders %s and %s are missing", kind.vertex, kind.fragment); return nullptr; }
		std::unique_ptr<QRhiGraphicsPipeline> pipeline(rhi->newGraphicsPipeline());
		pipeline->setShaderStages({ { QRhiShaderStage::Vertex, vertex }, { QRhiShaderStage::Fragment, fragment } });
		pipeline->setVertexInputLayout(inputOf(pipe));
		pipeline->setTopology(kind.topology);
		pipeline->setCullMode(cull);
		pipeline->setFrontFace(QRhiGraphicsPipeline::CCW);
		pipeline->setDepthTest(depth);
		pipeline->setDepthWrite(depth);
		pipeline->setDepthOp(QRhiGraphicsPipeline::Less);
		// The colors are blended as ShaderDrawing does it. The picture itself stays opaque,
		// or the window would show what is behind it.
		QRhiGraphicsPipeline::TargetBlend blend;
		blend.enable = true;
		blend.srcColor = pipe == Overlay ? QRhiGraphicsPipeline::One : QRhiGraphicsPipeline::SrcAlpha;
		blend.dstColor = QRhiGraphicsPipeline::OneMinusSrcAlpha;
		blend.srcAlpha = QRhiGraphicsPipeline::One;
		blend.dstAlpha = QRhiGraphicsPipeline::OneMinusSrcAlpha;
		pipeline->setTargetBlends({ blend });
		pipeline->setSampleCount(samples);
		pipeline->setShaderResourceBindings(resourcesOf(pipe));
		pipeline->setRenderPassDescriptor(target->renderPassDescriptor());
		if ( !pipeline->create() ) { qWarning("QRhi can't draw with the shaders %s and %s", kind.vertex, kind.fragment); return nullptr; }
		made = std::move(pipeline);
		return made.get();
	}

	bool suits(QRhi *r, QRhiRenderTarget *t) const {
		return r == rhi && t->sampleCount() == samples && t->renderPassDescriptor()->serializedFormat() == targetFormat;
	}

	// ---- Sending. Without updates it only looks, and returns whether all is there.

	// A buffer of this size, if there is something to put in it
	bool resize(std::unique_ptr<QRhiBuffer>& buffer, QRhiBuffer::UsageFlag usage, size_t bytes) {
		if ( !bytes || (buffer && buffer->size() == bytes) ) return true;
		buffer.reset(rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
		if ( buffer->create() ) return true;
		buffer.reset();
		return false;
	}
	template <class T> bool send(Shapes& shapes, const std::vector<T>& data, QRhiResourceUpdateBatch *updates) {
		shapes.count = 0;
		if ( !resize(shapes.buffer, QRhiBuffer::VertexBuffer, data.size()*sizeof(T)) ) return false;
		if ( !data.empty() ) updates->uploadStaticBuffer(shapes.buffer.get(), data.data());
		shapes.count = quint32(data.size());
		return true;
	}

	bool updateFaces(const ViewScene& scene, QRhiResourceUpdateBatch *updates) {
		const std::vector<DLFLFacePtr> faces = facesInOrder(scene.object);
		const Print now = printOf(faces, addFacePrints);
		if ( facesSent && !(now != facePrint) ) return true;
		if ( !updates ) return false;
		const bool wholePictures = !hasTextureCoordinates(*scene.object);
		std::vector<FaceData> parts = readInParts<FaceData>(faces, [wholePictures](DLFLFacePtr *some, int n, FaceData& data) { addFaces(some, n, data, wholePictures); });
		size_t cornerCount = 0, indices = 0;
		smallFaces.clear();
		std::fill(usedWithin, usedWithin + 4, false);
		for ( const FaceData& part : parts ) {
			cornerCount += part.corners.size();
			indices += part.triangles.size();
			smallFaces.insert(smallFaces.end(), part.few.begin(), part.few.end());
			for ( const Corner& c : part.corners ) usedWithin[c.within] = true;
			for ( const SmallFace& face : part.few ) usedWithin[face.corners[0].within] = true;
		}
		if ( !resize(corners, QRhiBuffer::VertexBuffer, cornerCount*sizeof(Corner)) || !resize(triangles, QRhiBuffer::IndexBuffer, indices*sizeof(quint32)) ) return false;
		size_t corner = 0, index = 0;
		for ( FaceData& part : parts ) {
			for ( quint32& i : part.triangles ) i += quint32(corner);
			if ( !part.corners.empty() ) updates->uploadStaticBuffer(corners.get(), quint32(corner*sizeof(Corner)), quint32(part.corners.size()*sizeof(Corner)), part.corners.data());
			if ( !part.triangles.empty() ) updates->uploadStaticBuffer(triangles.get(), quint32(index*sizeof(quint32)), quint32(part.triangles.size()*sizeof(quint32)), part.triangles.data());
			corner += part.corners.size();
			index += part.triangles.size();
		}
		triangleIndices = quint32(indices);
		facePrint = now;
		facesSent = true;
		return true;
	}

	std::unique_ptr<QRhiTexture> patchTexture(QRhiTexture::Format format, const PatchTexels& some, const std::vector<float>& numbers, QRhiResourceUpdateBatch *updates) {
		std::unique_ptr<QRhiTexture> texture(rhi->newTexture(format, QSize(some.width, some.height)));
		if ( !texture->create() ) return nullptr;
		QByteArray bytes;
		if ( format == QRhiTexture::RGBA16F ) {
			bytes.resize(qsizetype(numbers.size()*sizeof(qfloat16)));
			qFloatToFloat16(reinterpret_cast<qfloat16*>(bytes.data()), numbers.data(), qsizetype(numbers.size()));
		}
		else bytes = QByteArray(reinterpret_cast<const char*>(numbers.data()), qsizetype(numbers.size()*sizeof(float)));
		updates->uploadTexture(texture.get(), QRhiTextureUploadEntry(0, 0, QRhiTextureSubresourceUploadDescription(bytes)));
		return texture;
	}
	bool updatePatches(const ViewScene& scene, bool withNormals, QRhiResourceUpdateBatch *updates) {
		const std::vector<const TMPatch*> patches = patchesOf(scene);
		const Print now = printOfPatches(patches, withNormals);
		if ( patchesSent && withNormals == patchNormalsSent && !(now != patchPrint) ) return true;
		if ( !updates ) return false;
		if ( !patchTriangles ) {
			std::vector<quint32> grid;
			for ( quint16 corner : patchGrid() ) grid.push_back(corner);
			if ( !resize(patchTriangles, QRhiBuffer::IndexBuffer, grid.size()*sizeof(quint32)) ) return false;
			updates->uploadStaticBuffer(patchTriangles.get(), grid.data());
			patchIndices = quint32(grid.size());
		}
		patchParts.clear();
		patchesSent = false;
		for ( const PatchTexels& some : patchTexels(patches, withNormals, largestTexture) ) {
			PatchPart part;
			part.count = quint32(some.count);
			part.points = patchTexture(QRhiTexture::RGBA32F, some, some.points, updates);
			part.colors = patchTexture(QRhiTexture::RGBA16F, some, some.colors, updates);
			if ( withNormals ) part.normals = patchTexture(QRhiTexture::RGBA16F, some, some.normals, updates);
			if ( !part.points || !part.colors || (withNormals && !part.normals) ) return false;
			const auto texture = [this](int binding, const std::unique_ptr<QRhiTexture>& t) {
				return QRhiShaderResourceBinding::sampledTexture(binding, QRhiShaderResourceBinding::VertexStage, t ? t.get() : nothing.get(), sampler.get());
			};
			for ( auto *resources : { &part.colored, &part.lined, &part.dotted } ) resources->reset(rhi->newShaderResourceBindings());
			part.colored->setBindings({ valuesBinding(), texture(5, part.points), texture(6, part.colors) });
			part.lined->setBindings({ valuesBinding(), texture(5, part.points), texture(7, part.normals) });
			part.dotted->setBindings({ valuesBinding(), texture(5, part.points) });
			if ( !part.colored->create() || !part.lined->create() || !part.dotted->create() ) return false;
			patchParts.push_back(std::move(part));
		}
		patchPrint = now;
		patchesSent = true;
		patchNormalsSent = withNormals;
		return true;
	}

	// Lines or points of the model or of the selection: how to calculate the number of the items, and how to
	// add them
	template <class Data, class T, class AddPrint, class Add>
	bool update(Shapes& shapes, const std::vector<T>& items, QRhiResourceUpdateBatch *updates, const AddPrint& addPrint, const Add& add) {
		const Print now = printOf(items, addPrint);
		if ( shapes.sent && !(now != shapes.print) ) return true;
		if ( !updates || !send(shapes, joined(readInParts<std::vector<Data>>(items, add)), updates) ) return false;
		shapes.print = now;
		shapes.sent = true;
		return true;
	}

	bool updateChosenFaces(const std::vector<DLFLFacePtr>& faces, QRhiResourceUpdateBatch *updates) {
		const Print now = printOf(faces, addOutlinePrints);
		if ( chosenFacesSent && !(now != chosenFacePrint) ) return true;
		if ( !updates ) return false;
		const drawing_data::ChosenFaces chosen = drawing_data::chosenFaces(faces);
		if ( !send(chosenFaces, chosen.triangles, updates) || !send(chosenLines, chosen.lines, updates) || !send(chosenDots, chosen.dots, updates) ) return false;
		chosenFacePrint = now;
		chosenFacesSent = true;
		return true;
	}

	// Each texture once, with its smaller sizes. After updateFaces().
	bool updatePicture(QRhiResourceUpdateBatch *updates) {
		const Texture& texture = TexturedRenderer::texture;
		bool needed[4] = { true, false, false, false }, missing = false;
		if ( ownCopies() ) std::copy(usedWithin, usedWithin + 4, needed);
		for ( int i = 0; i < 4; i++ ) missing |= needed[i] && pictureNumbers[i] != texture.number();
		if ( !missing ) return true;
		if ( !updates ) return false;
		const QImage image = texture.picture(largestTexture);
		std::vector<QRhiTextureUploadEntry> sizes = { QRhiTextureUploadEntry(0, 0, QRhiTextureSubresourceUploadDescription(image)) };
		for ( const QImage& smaller : Texture::smallerSizes(image) ) sizes.emplace_back(0, int(sizes.size()), QRhiTextureSubresourceUploadDescription(smaller));
		QRhiTextureUploadDescription upload;
		upload.setEntries(sizes.begin(), sizes.end());
		for ( int i = 0; i < 4; i++ ) {
			pictures[i].reset();
			pictureNumbers[i] = -1;
			if ( !needed[i] ) continue;
			pictures[i].reset(rhi->newTexture(QRhiTexture::RGBA8, image.size(), 1, QRhiTexture::MipMapped));
			if ( !pictures[i]->create() ) return false;
			updates->uploadTexture(pictures[i].get(), upload);
			pictureNumbers[i] = texture.number();
		}
		return bindTexture();
	}

	static bool showsPatches(const ViewScene& scene) { return drawsModel(scene) && scene.renderer->surface() == DLFLRenderer::Patches && scene.patchObject; }
	static bool showsFaces(const ViewScene& scene) { return drawsModel(scene) && scene.renderer->surface() == DLFLRenderer::Faces; }

	// When only the camera has moved, only what wasn't needed before can be missing
	bool update(const ViewScene& scene, QRhiResourceUpdateBatch *updates) {
		const bool look = !(updates && scene.onlyCameraMoved);
		return (!drawsModel(scene) || updateModel(scene, look, updates)) && ((!look && chosenFacesSent) || updateSelection(*scene.object, updates));
	}
	bool updateSelection(const DLFLObject& object, QRhiResourceUpdateBatch *updates) {
		return update<Dot>(chosenVertices, object.sel_vptr_array, updates, addVertexPrints, addVertices)
			&& update<Line>(chosenEdges, object.sel_eptr_array, updates, addEdgePrints, addEdges)
			&& updateChosenFaces(object.sel_fptr_array, updates)
			&& update<Dot>(chosenCorners, verticesOfChosenCorners(object), updates, addVertexPrints, addVertices);
	}
	bool updateModel(const ViewScene& scene, bool look, QRhiResourceUpdateBatch *updates) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		const DLFLObject& model = *scene.object;
		bool fine = true;
		if ( showsFaces(scene) && (look || !facesSent) ) fine &= updateFaces(scene, updates);
		if ( showsFaces(scene) && gr.useTexture ) fine &= updatePicture(updates);
		if ( showsPatches(scene) && (look || !patchesSent || patchNormalsSent != gr.drawFaceNormals) ) fine &= updatePatches(scene, gr.drawFaceNormals, updates);
		// They take a lot of memory, and another view doesn't show them
		if ( !showsPatches(scene) && updates && patchesSent ) { patchParts.clear(); patchesSent = false; }
		if ( (gr.drawWireframe || gr.drawSilhouette) && (look || !edges.sent) ) fine &= update<Line>(edges, itemsOf(model.getEdgeList()), updates, addEdgePrints, addEdges);
		if ( gr.drawVertices && (look || !vertices.sent) ) fine &= update<Dot>(vertices, itemsOf(model.getVertexList()), updates, addVertexPrints, addVertices);
		if ( gr.drawFaceNormals && (look || !normals.sent) ) {
			const double length = DLFLRenderer::normalLength();
			fine &= update<Line>(normals, itemsOf(model.getFaceList()), updates, NormalPrints{ length }, NormalLines{ length });
		}
		if ( gr.drawFaceCentroids && (look || !middles.sent) ) fine &= update<Dot>(middles, itemsOf(model.getFaceList()), updates, addMiddlePrints, addMiddles);
		return fine;
	}

	// ---- Drawing: what the picture needs is collected, sent and then drawn at once

	void begin(QRhiRenderTarget *t) {
		target = t;
		calls.clear(); coloredLines.clear(); coloredDots.clear();
		depthFrom = 0; depthTo = 1;
		area = QRect(QPoint(), t->pixelSize());
		failed = false;
	}
	void depthRange(double from, double to) { depthFrom = from; depthTo = to; }
	int kindOf(bool smooth) const { return shapeKind(samples > 1, smooth); }
	double lineWidth(double width) const { return drawing_data::lineWidth(width, leastWidth, widthStep); }

	// The matrix is that of OpenGL. Another one turns its depth, from -1 to 1, into that of
	// Metal and Direct3D, from 0 to 1.
	Call *add(Pipe pipe, const QMatrix4x4& matrix, const QColor& color, quint32 count, quint32 instances,
			QRhiGraphicsPipeline::CullMode cull = QRhiGraphicsPipeline::None, bool depth = true) {
		Call call = {};
		call.pipeline = pipeline(pipe, cull, depth);
		if ( !call.pipeline ) { failed = true; return nullptr; }
		call.resources = resourcesOf(pipe);
		call.count = count;
		call.instances = instances;
		call.depths[0] = float(depthFrom); call.depths[1] = float(depthTo);
		Values& v = call.values;
		const QMatrix4x4 here = rhi->clipSpaceCorrMatrix()*matrix;
		std::copy(here.constData(), here.constData() + 16, v.matrix);
		const float c[4] = { float(color.redF()), float(color.greenF()), float(color.blueF()), float(color.alphaF()) };
		std::copy(c, c + 4, v.color);
		v.area[0] = float(area.width()); v.area[1] = float(area.height());
		call.area = area;
		v.nearPart = rhi->isClipDepthZeroToOne() ? 0.f : 1.f;
		calls.push_back(call);
		return &calls.back();
	}

	static QRhiGraphicsPipeline::CullMode frontOnly() { return DLFLRenderer::isReversed() ? QRhiGraphicsPipeline::Front : QRhiGraphicsPipeline::Back; }

	void drawFaces(const ViewScene& scene, const QMatrix4x4& matrix, bool smooth) {
		const FaceColors colors = faceColors();
		const bool texture = GeometryRenderer::instance()->useTexture;
		if ( triangleIndices )
			if ( Call *call = add(texture ? TexturedFaces : Faces, matrix, colors.color, triangleIndices, 1, frontOnly()) ) {
				call->vertices = corners.get();
				call->indices = triangles.get();
				call->values.colors = colors.kind;
				call->values.textured = texture;
			}
		const SmallShapes few = smallShapes(smallFaces, colors);
		for ( int within = 0; within < 4; within++ )
			if ( Call *call = drawLines(few.lines[within], matrix, smallFaceWidth(scene), smooth) ) { call->values.textured = texture; call->values.within = within; }
		for ( int within = 0; within < 4; within++ )
			if ( Call *call = drawDots(few.dots[within], matrix, 1) ) { call->values.textured = texture; call->values.within = within; }
	}
	void asLines(Call *call, double width, bool smooth) const {
		call->values.width = float(lineWidth(width));
		call->values.kind = kindOf(smooth);
	}
	void drawLines(const Shapes& lines, const QMatrix4x4& matrix, const QColor& color, double width, bool smooth) {
		if ( !lines.count ) return;
		if ( Call *call = add(Lines, matrix, color, 4, lines.count) ) {
			call->vertices = lines.buffer.get();
			asLines(call, width, smooth);
		}
	}
	Call *drawLines(const std::vector<ColoredLine>& lines, const QMatrix4x4& matrix, double width, bool smooth, bool depth = true) {
		if ( lines.empty() ) return nullptr;
		Call *call = add(ColoredLines, matrix, QColor(), 4, quint32(lines.size()), QRhiGraphicsPipeline::None, depth);
		if ( call ) {
			call->vertices = coloredLineBuffer.get();
			call->from = quint32(coloredLines.size()*sizeof(ColoredLine));
			coloredLines.insert(coloredLines.end(), lines.begin(), lines.end());
			asLines(call, width, smooth);
		}
		return call;
	}
	Call *addDots(Pipe pipe, const QMatrix4x4& matrix, const QColor& color, quint32 number, double width) {
		const int kind = kindOf(false), sides = dotSides(width, kind);
		Call *call = add(pipe, matrix, color, quint32(sides), number);
		if ( !call ) return nullptr;
		call->values.width = float(width);
		call->values.kind = kind;
		call->values.sides = sides;
		return call;
	}
	void drawDots(const Shapes& dots, const QMatrix4x4& matrix, const QColor& color, double width) {
		if ( !dots.count ) return;
		if ( Call *call = addDots(Dots, matrix, color, dots.count, width) ) call->vertices = dots.buffer.get();
	}
	Call *drawDots(const std::vector<ColoredDot>& dots, const QMatrix4x4& matrix, double width) {
		if ( dots.empty() ) return nullptr;
		Call *call = addDots(ColoredDots, matrix, QColor(), quint32(dots.size()), width);
		if ( call ) {
			call->vertices = coloredDotBuffer.get();
			call->from = quint32(coloredDots.size()*sizeof(ColoredDot));
			coloredDots.insert(coloredDots.end(), dots.begin(), dots.end());
		}
		return call;
	}

	// As ShaderDrawing::Graphics::drawPatches
	void drawPatches(const QMatrix4x4& matrix, bool smooth) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		for ( const PatchPart& part : patchParts )
			if ( Call *call = add(Patches, matrix, QColor(), patchIndices, part.count, frontOnly()) ) {
				call->resources = part.resourcesOf(Patches);
				call->indices = patchTriangles.get();
			}
		const auto draw = [&](const PatchLines& l) {
			for ( const PatchPart& part : patchParts )
				if ( Call *call = add(LinesOfPatches, matrix, l.color, quint32(6*l.number), part.count) ) {
					call->resources = part.resourcesOf(LinesOfPatches);
					call->values.lines = l.which;
					asLines(call, l.width, smooth);
				}
		};
		for ( const PatchLines& l : patchLines() ) {
			depthRange(0, l.depthTo);
			draw(l);
		}
		if ( gr.drawVertices ) {
			depthRange(0, patchPointDepth);
			for ( const PatchPart& part : patchParts )
				if ( Call *call = addDots(DotsOfPatches, matrix, patchPointColor(), 16*part.count, patchPointWidth) ) call->resources = part.resourcesOf(DotsOfPatches);
		}
		if ( gr.drawFaceNormals ) draw(patchNormals());
	}

	// As ShaderDrawing::Graphics::drawOverlays
	void drawOverlays(const QMatrix4x4& matrix, bool smooth) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		if ( gr.drawWireframe ) {
			depthRange(0, 1 - 0.0005);
			drawLines(edges, matrix, DLFLRenderer::wireframeColor(), DLFLRenderer::wireframeThickness(), smooth);
		}
		if ( gr.drawSilhouette ) {
			depthRange(0.1, 1);
			drawLines(edges, matrix, DLFLRenderer::silhouetteColor(), DLFLRenderer::isReversed() ? DLFLRenderer::wireframeThickness() : DLFLRenderer::silhouetteThickness(), smooth);
		}
		depthRange(0, 1 - 0.00075);
		if ( gr.drawVertices ) drawDots(vertices, matrix, DLFLRenderer::vertexColor(), DLFLRenderer::vertexThickness());
		if ( gr.drawFaceNormals ) drawLines(normals, matrix, DLFLRenderer::normalColor(), DLFLRenderer::normalThickness(), smooth);
		if ( gr.drawFaceCentroids ) drawDots(middles, matrix, DLFLRenderer::faceCentroidColor(), DLFLRenderer::faceCentroidThickness());
	}

	// As ShaderDrawing::Graphics::drawSelected
	void drawSelected(const ViewScene& scene, const QMatrix4x4& matrix, bool smooth) {
		// In front of the faces, edges and vertices at the same place
		depthRange(0, 1 - 0.0005 - 0.0005);
		drawLines(locatorAxes(scene.selectedLocator), matrix, 2, smooth, false);
		drawDots(chosenVertices, matrix, scene.selectedVertexColor, scene.selectedVertexThickness);
		drawLines(chosenEdges, matrix, scene.selectedEdgeColor, scene.selectedEdgeThickness, smooth);
		if ( chosenFaces.count )
			if ( Call *call = add(FlatFaces, matrix, scene.selectedFaceColor, chosenFaces.count, 1) ) call->vertices = chosenFaces.buffer.get();
		drawLines(chosenLines, matrix, scene.selectedFaceColor, scene.selectedEdgeThickness, smooth);
		drawDots(chosenDots, matrix, scene.selectedFaceColor, 1);
		drawDots(chosenCorners, matrix, scene.selectedVertexColor, scene.selectedVertexThickness);
	}

	void drawLongAxes(const QMatrix4x4& matrix, bool smooth) {
		const LongAxes axes = longAxes();
		drawLines(dashes(axes.negative, matrix, area.width(), area.height(), kindOf(smooth) == 1), matrix, longAxisWidth, smooth);
		drawLines(axes.positive, matrix, longAxisWidth, smooth);
	}
	void drawIndicator(const ViewScene& scene) {
		const int corner = int(indicatorCorner*scene.pixelRatio), size = int(indicatorSize*scene.pixelRatio);
		area = QRect(corner, corner, size, size);
		depthRange(0, 1);
		const size_t first = calls.size();
		drawLines(indicatorAxes(), indicatorMatrix(*scene.camera), indicatorWidth, scene.smoothLines, false);
		// ShaderDrawing doesn't blend these: where they are smooth, the pixels at their
		// borders have the whole color
		for ( size_t i = first; i < calls.size(); i++ ) if ( calls[i].values.kind == 2 ) calls[i].values.kind = 3;
	}

	// What QPainter has painted
	bool drawPicture(const QImage& image, QRhiResourceUpdateBatch *updates) {
		if ( overlayPicture->pixelSize() != image.size() ) {
			overlayPicture->setPixelSize(image.size());
			if ( !overlayPicture->create() || !bindOverlay() ) return false;
		}
		updates->uploadTexture(overlayPicture.get(), image);
		depthRange(0, 1);
		return add(Overlay, QMatrix4x4(), QColor(), 4, 1, QRhiGraphicsPipeline::None, false);
	}

	// A buffer that gets this each time. The calls keep the buffer, which can become larger.
	bool sendOnce(QRhiBuffer *buffer, const void *data, size_t bytes, QRhiResourceUpdateBatch *updates) {
		if ( !bytes ) return true;
		if ( buffer->size() < bytes ) {
			buffer->setSize(quint32(bytes + bytes/2));
			if ( !buffer->create() ) return false;
		}
		updates->updateDynamicBuffer(buffer, 0, quint32(bytes), data);
		return true;
	}
	bool send(QRhiResourceUpdateBatch *updates) {
		std::vector<char> all(calls.size()*valuesStep);
		for ( size_t i = 0; i < calls.size(); i++ ) std::memcpy(&all[i*valuesStep], &calls[i].values, sizeof(Values));
		return !failed && sendOnce(values.get(), all.data(), all.size(), updates)
			&& sendOnce(coloredLineBuffer.get(), coloredLines.data(), coloredLines.size()*sizeof(ColoredLine), updates)
			&& sendOnce(coloredDotBuffer.get(), coloredDots.data(), coloredDots.size()*sizeof(ColoredDot), updates);
	}
	void draw(QRhiCommandBuffer *commands) const {
		for ( size_t i = 0; i < calls.size(); i++ ) {
			const Call& call = calls[i];
			commands->setGraphicsPipeline(call.pipeline);
			commands->setViewport(QRhiViewport(float(call.area.x()), float(call.area.y()), float(call.area.width()), float(call.area.height()), call.depths[0], call.depths[1]));
			const QRhiCommandBuffer::DynamicOffset offset(0, quint32(i*valuesStep));
			if ( call.resources == overlay.get() ) commands->setShaderResources(call.resources);
			else commands->setShaderResources(call.resources, 1, &offset);
			const QRhiCommandBuffer::VertexInput input(call.vertices, call.from);
			if ( call.vertices ) commands->setVertexInput(0, 1, &input, call.indices, 0, QRhiCommandBuffer::IndexUInt32);
			else if ( call.indices ) commands->setVertexInput(0, 0, nullptr, call.indices, 0, QRhiCommandBuffer::IndexUInt32);
			if ( call.indices ) commands->drawIndexed(call.count, call.instances);
			else commands->draw(call.count, call.instances);
		}
	}
};

RhiDrawing::RhiDrawing() {}
RhiDrawing::~RhiDrawing() {}

void RhiDrawing::start(QRhi *rhi, QRhiRenderTarget *target) {
	if ( g && g->suits(rhi, target) ) return;
	g.reset(); // before it is made again: what it has belongs to the QRhi that it came from
	g.reset(new Graphics(rhi, target));
}

int RhiDrawing::texturesOfPatches() const { return g ? int(g->patchParts.size()) : 0; }

void RhiDrawing::release() { g.reset(); }

bool RhiDrawing::isCurrent(const ViewScene& scene) { return !g || !g->works || g->update(scene, NULL); }

bool RhiDrawing::frame(const ViewScene& scene, QRhiCommandBuffer *commands, QRhiRenderTarget *target, const QImage& overlay) {
	if ( !g || !g->works ) return false;
	g->largestTexture = largestTexture > 0 ? largestTexture : g->rhi->resourceLimit(QRhi::TextureSizeMax);
	if ( onlyFullSize != g->samplersFullSize && !(g->makePictureSamplers(onlyFullSize) && g->bindTexture()) ) return false;
	QRhiResourceUpdateBatch *updates = g->rhi->nextResourceUpdateBatch();
	if ( !g->update(scene, updates) ) { updates->release(); return false; }

	// In the order of ShaderDrawing::draw
	g->leastWidth = leastWidth;
	g->widthStep = widthStep;
	g->begin(target);
	const Matrices matrices = matricesOf(scene);
	bool smooth = scene.smoothLines;
	if ( scene.showAxes ) g->drawLongAxes(matrices.all, smooth);
	if ( drawsModel(scene) ) {
		smooth = DLFLRenderer::isAntialiasing();
		if ( Graphics::showsPatches(scene) ) g->drawPatches(matrices.model, smooth);
		else if ( Graphics::showsFaces(scene) ) g->drawFaces(scene, matrices.model, smooth);
		g->drawOverlays(matrices.model, smooth);
	}
	g->drawSelected(scene, matrices.all, smooth);
	const bool overlayDrawn = overlay.isNull() || g->drawPicture(overlay, updates);
	g->drawIndicator(scene);
	if ( !overlayDrawn || !g->send(updates) ) { updates->release(); return false; }

	QColor background = scene.background;
	background.setAlpha(255);
	commands->beginPass(target, background, { 1.0f, 0 }, updates);
	g->draw(commands);
	commands->endPass();
	return true;
}
