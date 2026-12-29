/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "RhiDrawing.hh"
#include "DrawingData.hh"

#include <QFile>
#include <QMatrix4x4>
#include <rhi/qrhi.h>

#include <cmath>
#include <cstddef>

using namespace drawing_data;

namespace {

// As the shaders have them (std140)
struct Values {
	float matrix[16];
	float color[4];
	float area[2];
	float width, nearPart;
	qint32 kind, colors;
	float unused[2];
};
static_assert(sizeof(Values) == 112, "the shaders have another size");

QShader shader(const char *name) {
	QFile file(QString(":/shaders/%1.qsb").arg(name));
	return file.open(QIODevice::ReadOnly) ? QShader::fromSerialized(file.readAll()) : QShader();
}

QMatrix4x4 product(const double projection[4][4], const double view[4][4], const double object[16]) {
	QMatrix4x4 all;
	for ( int row = 0; row < 4; row++ )
		for ( int c = 0; c < 4; c++ ) {
			double sum = 0;
			for ( int k = 0; k < 4; k++ ) for ( int m = 0; m < 4; m++ ) sum += projection[row][k]*view[k][m]*object[4*c + m];
			all(row, c) = float(sum);
		}
	return all;
}

}

struct RhiDrawing::Graphics {
	QRhi *rhi;
	QVector<quint32> targetFormat;
	int samples;
	bool works = false;

	// What one call that draws needs: its values, and how the shaders find them
	struct Part {
		std::unique_ptr<QRhiBuffer> values;
		std::unique_ptr<QRhiShaderResourceBindings> resources;
	};
	Part faces, wireframe, silhouette, overlay;
	std::unique_ptr<QRhiGraphicsPipeline> facePipelines[2], linePipeline, overlayPipeline; // faces: without the back or front ones

	std::unique_ptr<QRhiBuffer> corners, triangles, edges;
	quint32 triangleIndices = 0, edgeCount = 0;
	Print facePrint, edgePrint;
	bool facesSent = false, edgesSent = false;

	std::unique_ptr<QRhiTexture> picture;
	std::unique_ptr<QRhiSampler> sampler;

	Graphics(QRhi *r, QRhiRenderTarget *target) : rhi(r), targetFormat(target->renderPassDescriptor()->serializedFormat()), samples(target->sampleCount()) {
		works = makePart(faces) && makePart(wireframe) && makePart(silhouette);

		sampler.reset(rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None, QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge));
		picture.reset(rhi->newTexture(QRhiTexture::RGBA8, QSize(1, 1)));
		works = works && sampler->create() && picture->create() && bindPicture();

		QRhiVertexInputLayout ofFaces, ofLines;
		ofFaces.setBindings({ QRhiVertexInputBinding(sizeof(Corner)) });
		ofFaces.setAttributes({ { 0, 0, QRhiVertexInputAttribute::Float3, offsetof(Corner, place) }, { 0, 1, QRhiVertexInputAttribute::Float3, offsetof(Corner, light) },
			{ 0, 2, QRhiVertexInputAttribute::UNormByte4, offsetof(Corner, material) } });
		ofLines.setBindings({ QRhiVertexInputBinding(sizeof(Line), QRhiVertexInputBinding::PerInstance) });
		ofLines.setAttributes({ { 0, 0, QRhiVertexInputAttribute::Float3, offsetof(Line, from) }, { 0, 1, QRhiVertexInputAttribute::Float3, offsetof(Line, to) } });

		// The colors are blended as ShaderDrawing does it. The picture itself stays opaque,
		// or the window would show what is behind it.
		QRhiGraphicsPipeline::TargetBlend blend;
		blend.enable = true;
		blend.srcColor = QRhiGraphicsPipeline::SrcAlpha;
		blend.dstColor = QRhiGraphicsPipeline::OneMinusSrcAlpha;
		blend.srcAlpha = QRhiGraphicsPipeline::One;
		blend.dstAlpha = QRhiGraphicsPipeline::OneMinusSrcAlpha;
		for ( int i = 0; i < 2; i++ )
			works = works && make(facePipelines[i], target, "faces", ofFaces, QRhiGraphicsPipeline::Triangles, i ? QRhiGraphicsPipeline::Front : QRhiGraphicsPipeline::Back, true, blend, faces);
		works = works && make(linePipeline, target, "lines", ofLines, QRhiGraphicsPipeline::TriangleStrip, QRhiGraphicsPipeline::None, true, blend, wireframe);
		blend.srcColor = QRhiGraphicsPipeline::One;
		works = works && make(overlayPipeline, target, "overlay", QRhiVertexInputLayout(), QRhiGraphicsPipeline::TriangleStrip, QRhiGraphicsPipeline::None, false, blend, overlay);
		if ( !works ) qWarning("QRhi can't make what the drawing needs");
	}

	bool makePart(Part& part) {
		part.values.reset(rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, sizeof(Values)));
		part.resources.reset(rhi->newShaderResourceBindings());
		part.resources->setBindings({ QRhiShaderResourceBinding::uniformBuffer(0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, part.values.get()) });
		return part.values->create() && part.resources->create();
	}
	bool bindPicture() {
		overlay.resources.reset(rhi->newShaderResourceBindings());
		overlay.resources->setBindings({ QRhiShaderResourceBinding::sampledTexture(1, QRhiShaderResourceBinding::FragmentStage, picture.get(), sampler.get()) });
		return overlay.resources->create();
	}

	bool make(std::unique_ptr<QRhiGraphicsPipeline>& pipeline, QRhiRenderTarget *target, const char *name, const QRhiVertexInputLayout& input,
			QRhiGraphicsPipeline::Topology topology, QRhiGraphicsPipeline::CullMode cull, bool depth, const QRhiGraphicsPipeline::TargetBlend& blend, const Part& part) {
		const QShader vertex = shader(qPrintable(QString("%1.vert").arg(name))), fragment = shader(qPrintable(QString("%1.frag").arg(name)));
		if ( !vertex.isValid() || !fragment.isValid() ) { qWarning("The shaders %s are missing", name); return false; }
		pipeline.reset(rhi->newGraphicsPipeline());
		pipeline->setShaderStages({ { QRhiShaderStage::Vertex, vertex }, { QRhiShaderStage::Fragment, fragment } });
		pipeline->setVertexInputLayout(input);
		pipeline->setTopology(topology);
		pipeline->setCullMode(cull);
		pipeline->setFrontFace(QRhiGraphicsPipeline::CCW);
		pipeline->setDepthTest(depth);
		pipeline->setDepthWrite(depth);
		pipeline->setDepthOp(QRhiGraphicsPipeline::Less);
		pipeline->setTargetBlends({ blend });
		pipeline->setSampleCount(samples);
		pipeline->setShaderResourceBindings(part.resources.get());
		pipeline->setRenderPassDescriptor(target->renderPassDescriptor());
		return pipeline->create();
	}

	bool suits(QRhi *r, QRhiRenderTarget *target) const {
		return r == rhi && target->sampleCount() == samples && target->renderPassDescriptor()->serializedFormat() == targetFormat;
	}

	// ---- Sending. Without updates it only looks, and returns whether all is there.

	// A buffer of this size, if there is something to put in it
	bool resize(std::unique_ptr<QRhiBuffer>& buffer, QRhiBuffer::UsageFlag usage, size_t bytes) {
		if ( !bytes ) return true;
		if ( buffer && buffer->size() == bytes ) return true;
		buffer.reset(rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
		return buffer->create();
	}

	bool updateFaces(const ViewScene& scene, QRhiResourceUpdateBatch *updates) {
		const std::vector<DLFLFacePtr> faces = facesInOrder(scene.object);
		const Print now = printOf(faces, addFacePrints);
		if ( facesSent && !(now != facePrint) ) return true;
		if ( !updates ) return false;
		std::vector<FaceData> parts = readInParts<FaceData>(faces, [](DLFLFacePtr *some, int n, FaceData& data) { addFaces(some, n, data, false); });
		size_t cornerCount = 0, indices = 0;
		for ( const FaceData& part : parts ) { cornerCount += part.corners.size(); indices += part.triangles.size(); }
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

	bool updateEdges(const ViewScene& scene, QRhiResourceUpdateBatch *updates) {
		const DLFLObject& model = *scene.object;
		const std::vector<DLFLEdgePtr> items = itemsOf(model.getEdgeList());
		const Print now = printOf(items, addEdgePrints);
		if ( edgesSent && !(now != edgePrint) ) return true;
		if ( !updates ) return false;
		const std::vector<Line> lines = joined(readInParts<std::vector<Line>>(items, addEdges));
		if ( !resize(edges, QRhiBuffer::VertexBuffer, lines.size()*sizeof(Line)) ) return false;
		if ( !lines.empty() ) updates->uploadStaticBuffer(edges.get(), lines.data());
		edgeCount = quint32(lines.size());
		edgePrint = now;
		edgesSent = true;
		return true;
	}

	static bool showsFaces(const ViewScene& scene) { return scene.showObject && scene.renderer && scene.renderer->surface() != DLFLRenderer::Nothing; }
	static bool showsEdges(const ViewScene& scene) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		return scene.showObject && scene.renderer && (gr.drawWireframe || gr.drawSilhouette);
	}
	bool update(const ViewScene& scene, QRhiResourceUpdateBatch *updates) {
		const bool look = !(updates && scene.onlyCameraMoved);
		bool fine = true;
		if ( showsFaces(scene) && (look || !facesSent) ) fine &= updateFaces(scene, updates);
		if ( showsEdges(scene) && (look || !edgesSent) ) fine &= updateEdges(scene, updates);
		return fine;
	}
};

RhiDrawing::RhiDrawing() {}
RhiDrawing::~RhiDrawing() {}

void RhiDrawing::start(QRhi *rhi, QRhiRenderTarget *target) {
	if ( g && g->suits(rhi, target) ) return;
	g.reset(); // before it is made again: what it has belongs to the QRhi that it came from
	g.reset(new Graphics(rhi, target));
}

void RhiDrawing::release() { g.reset(); }

bool RhiDrawing::isCurrent(const ViewScene& scene) { return !g || !g->works || g->update(scene, NULL); }

bool RhiDrawing::frame(const ViewScene& scene, QRhiCommandBuffer *commands, QRhiRenderTarget *target, const QImage& overlay) {
	if ( !g || !g->works ) return false;
	QRhi *rhi = g->rhi;
	QRhiResourceUpdateBatch *updates = rhi->nextResourceUpdateBatch();
	if ( !g->update(scene, updates) ) { updates->release(); return false; }

	double view[4][4], projection[4][4], object[16];
	scene.camera->getMatrices(scene.width, scene.height, view, projection);
	scene.object->tr.fillArrayColumnMajor(object);
	// The matrices are those of OpenGL. This one turns its depth, from -1 to 1, into that of
	// Metal and Direct3D, from 0 to 1.
	const QMatrix4x4 matrix = rhi->clipSpaceCorrMatrix()*product(projection, view, object);

	const QSize size = target->pixelSize();
	const GeometryRenderer& gr = *GeometryRenderer::instance();
	const bool smooth = scene.renderer && scene.showObject ? DLFLRenderer::isAntialiasing() : scene.smoothLines;
	const auto send = [&](const Graphics::Part& part, const QColor& color, double width, int colors) {
		Values v = {};
		std::copy(matrix.constData(), matrix.constData() + 16, v.matrix);
		const float c[4] = { color.redF(), color.greenF(), color.blueF(), color.alphaF() };
		std::copy(c, c + 4, v.color);
		v.area[0] = float(size.width()); v.area[1] = float(size.height());
		// As ShaderDrawing::Graphics::lineWidth
		v.width = float(std::max(leastWidth, std::floor(width/widthStep + 0.5)*widthStep));
		v.nearPart = rhi->isClipDepthZeroToOne() ? 0.f : 1.f;
		v.kind = g->samples > 1 ? 0 : smooth ? 2 : 1;
		v.colors = colors;
		updates->updateDynamicBuffer(part.values.get(), 0, sizeof v, &v);
	};

	const bool faces = Graphics::showsFaces(scene) && g->triangleIndices, edges = Graphics::showsEdges(scene) && g->edgeCount;
	if ( faces ) {
		// As ShaderDrawing::Graphics::drawFaces
		QColor color(Qt::white);
		if ( gr.useMaterial || gr.useColorable ) color.setRgbF(gr.renderColor[0], gr.renderColor[1], gr.renderColor[2], gr.renderColor[3]);
		send(g->faces, color, 1, gr.useLighting ? (gr.useMaterial ? 1 : 2) : gr.useColorable ? 3 : 0);
	}
	if ( edges && gr.drawWireframe ) send(g->wireframe, DLFLRenderer::wireframeColor(), DLFLRenderer::wireframeThickness(), 0);
	if ( edges && gr.drawSilhouette )
		send(g->silhouette, DLFLRenderer::silhouetteColor(), DLFLRenderer::isReversed() ? DLFLRenderer::wireframeThickness() : DLFLRenderer::silhouetteThickness(), 0);
	if ( !overlay.isNull() ) {
		if ( g->picture->pixelSize() != overlay.size() ) {
			g->picture->setPixelSize(overlay.size());
			if ( !g->picture->create() || !g->bindPicture() ) { updates->release(); return false; }
		}
		updates->uploadTexture(g->picture.get(), overlay);
	}

	QColor background = scene.background;
	background.setAlpha(255);
	commands->beginPass(target, background, { 1.0f, 0 }, updates);
	const auto use = [&](QRhiGraphicsPipeline *pipeline, const Graphics::Part& part, float from, float to) {
		commands->setGraphicsPipeline(pipeline);
		commands->setViewport(QRhiViewport(0, 0, float(size.width()), float(size.height()), from, to));
		commands->setShaderResources(part.resources.get());
	};
	if ( faces ) {
		use(g->facePipelines[DLFLRenderer::isReversed() ? 1 : 0].get(), g->faces, 0, 1);
		const QRhiCommandBuffer::VertexInput input(g->corners.get(), 0);
		commands->setVertexInput(0, 1, &input, g->triangles.get(), 0, QRhiCommandBuffer::IndexUInt32);
		commands->drawIndexed(g->triangleIndices);
	}
	const auto drawEdges = [&](const Graphics::Part& part, double from, double to) {
		use(g->linePipeline.get(), part, float(from), float(to));
		const QRhiCommandBuffer::VertexInput input(g->edges.get(), 0);
		commands->setVertexInput(0, 1, &input);
		commands->draw(4, g->edgeCount);
	};
	// The ranges of the depth are those of ShaderDrawing::Graphics::drawOverlays
	if ( edges && gr.drawWireframe ) drawEdges(g->wireframe, 0, 1 - 0.0005);
	if ( edges && gr.drawSilhouette ) drawEdges(g->silhouette, 0.1, 1);
	if ( !overlay.isNull() ) {
		use(g->overlayPipeline.get(), g->overlay, 0, 1);
		commands->draw(4);
	}
	commands->endPass();
	return true;
}
