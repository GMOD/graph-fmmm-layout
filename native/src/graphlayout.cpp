// Copyright 2017 Ryan Wick
// Copyright 2022 Anton Korobeynikov
// Copyright 2024 Bandage Layout JS Port

// This file is part of Bandage

// Bandage is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#include "../include/graphlayout.h"
#include "../include/settings.h"

#include "ogdf/basic/GraphCopy.h"
#include "ogdf/basic/simple_graph_alg.h"
#include "ogdf/energybased/FMMMLayout.h"
#include "ogdf/energybased/fmmm/MAARPacking.h"
#include "ogdf/energybased/fmmm/FMMMOptions.h"

#include <cmath>
#include <algorithm>
#include <optional>
#include <set>
#include <tuple>
#include <unordered_map>
#include <vector>

using namespace ogdf;
using namespace ogdf::energybased;

// OGDF node storage for layout
using OGDFGraphLayout = std::unordered_map<DeBruijnNode*, std::vector<ogdf::node>>;

struct Iterations {
    int fixed;
    int fineTuning;
    int nmPrecision;
};

static std::optional<Iterations> bandageIterations(int quality) {
    switch (quality) {
        case 0: return Iterations{3, 1, 2};
        case 1: return Iterations{15, 10, 2};
        case 2: return Iterations{30, 20, 4};
        case 3: return Iterations{60, 40, 6};
        case 4: return Iterations{120, 60, 8};
        default: return std::nullopt;
    }
}

// native/README.md, "Scaled iterations"
static Iterations iterationsFor(const Iterations& preset, int quality,
                                int layoutPoints) {
    double budget = 1.0e6 * std::pow(2.0, quality - 2);
    double extra = budget / std::max(1, layoutPoints) - preset.fixed - preset.fineTuning;
    bool underBudget = extra > 0;
    auto raise = [&extra](int from, int to) {
        int step = int(std::clamp(extra, 0.0, double(std::max(0, to - from))));
        extra -= step;
        return from + step;
    };
    int fineTuning = raise(preset.fineTuning, 60);
    int fixed = raise(preset.fixed, 240);
    fineTuning = raise(fineTuning, 120);
    return underBudget ? Iterations{fixed, fineTuning, std::min(preset.nmPrecision, 4)}
                       : preset;
}

// Seeded rather than clock()-seeded so the same graph always lays out the same
// way. RandomRandIterNr is the placement mode that draws from randSeed();
// RandomTime reseeds from time(nullptr) and ignores it, which is what made every
// force-directed figure jitter 2% between regens (OGDF
// FMMMLayout::create_initial_placement).
static void configure(FMMMLayout& fmmm, const LayoutSettings& settings,
                      bool keepPositions, int layoutPoints) {
    fmmm.randSeed(settings.randomSeed);
    fmmm.useHighLevelOptions(false);
    fmmm.unitEdgeLength(1.0);
    fmmm.allowedPositions(ogdf::FMMMOptions::AllowedPositions::All);
    fmmm.pageRatio(settings.aspectRatio);
    fmmm.minDistCC(settings.componentSeparation);
    // FMMM packs even a single component, and the packing may tip it 90
    // degrees; with seeds that would undo the orientation they stated.
    fmmm.stepsForRotatingComponents(settings.rotateComponents ? 50 : 0);
    if (!settings.rotateComponents) {
        fmmm.tipOverCCs(ogdf::FMMMOptions::TipOver::None);
    }
    fmmm.initialPlacementForces(keepPositions ?
                                ogdf::FMMMOptions::InitialPlacementForces::KeepPositions :
                                ogdf::FMMMOptions::InitialPlacementForces::RandomRandIterNr);

    if (auto preset = bandageIterations(settings.graphLayoutQuality)) {
        bool scaled = settings.scaledIterations && settings.graphLayoutQuality >= 1 &&
                      !settings.useLinearLayout;
        Iterations it = scaled
            ? iterationsFor(*preset, settings.graphLayoutQuality, layoutPoints)
            : *preset;
        fmmm.fixedIterations(it.fixed);
        fmmm.fineTuningIterations(it.fineTuning);
        fmmm.nmPrecision(it.nmPrecision);
    }
}

static void addToOgdfGraph(DeBruijnNode* node,
                          Graph& ogdfGraph, GraphAttributes& GA,
                          EdgeArray<double>& edgeLengths,
                          OGDFGraphLayout& layout,
                          const LayoutSettings& settings,
                          double xPos, double yPos, bool linearLayout) {
    double drawnNodeLength = getDrawnNodeLength(settings, node->getLength());
    int numberOfGraphEdges = getNumberOfOgdfGraphEdges(settings, drawnNodeLength);
    int numberOfGraphNodes = numberOfGraphEdges + 1;
    double drawnLengthPerEdge = drawnNodeLength / numberOfGraphEdges;

    // A seeded chain starts where the caller put it and spans exactly its
    // drawn length, so seeds laid end to end meet. The linear layout keeps its
    // own nodeSegmentLength step: that path is what every linear figure was
    // drawn with.
    bool seeded = !linearLayout && node->hasSeed();
    if (seeded) {
        xPos = node->seedX;
        yPos = node->seedY;
    }

    ogdf::node newNode;
    ogdf::node previousNode = nullptr;
    for (int i = 0; i < numberOfGraphNodes; ++i) {
        newNode = ogdfGraph.newNode();
        layout[node].push_back(newNode);

        if (linearLayout) {
            GA.x(newNode) = xPos;
            GA.y(newNode) = yPos;
            xPos += settings.nodeSegmentLength;
        } else if (seeded) {
            GA.x(newNode) = xPos;
            GA.y(newNode) = yPos;
            xPos += drawnLengthPerEdge;
        }

        GA.width(newNode) = settings.edgeLength;
        GA.height(newNode) = settings.edgeLength;

        if (i > 0) {
            ogdf::edge newEdge = ogdfGraph.newEdge(previousNode, newNode);
            edgeLengths[newEdge] = drawnLengthPerEdge;
        }

        previousNode = newNode;
    }
}

static void addToOgdfGraph(const DeBruijnEdge* edge,
                          Graph& ogdfGraph, EdgeArray<double>& edgeArray,
                          const OGDFGraphLayout& layout,
                          const LayoutSettings& settings) {
    ogdf::node firstEdgeOgdfNode;
    ogdf::node secondEdgeOgdfNode;

    const auto* startingNode = edge->getStartingNode();
    auto startIt = layout.find(const_cast<DeBruijnNode*>(startingNode));
    if (startIt == layout.end())
        return;
    firstEdgeOgdfNode = edge->leavesStart ? startIt->second.front()
                                          : startIt->second.back();

    const auto* endingNode = edge->getEndingNode();
    auto endIt = layout.find(const_cast<DeBruijnNode*>(endingNode));
    if (endIt == layout.end())
        return;
    secondEdgeOgdfNode = edge->entersEnd ? endIt->second.back()
                                         : endIt->second.front();

    if (startingNode == endingNode &&
        getNumberOfOgdfGraphEdges(settings,
                                 getDrawnNodeLength(settings, startingNode->getLength())) == 1)
        return;

    ogdf::edge newEdge = ogdfGraph.newEdge(firstEdgeOgdfNode, secondEdgeOgdfNode);
    edgeArray[newEdge] = settings.edgeLength;
}

// A name read as alternating runs of digits and other bytes, compared run by
// run: a run of digits by its value, then by its length, before any other run;
// other runs by bytes; and a name that is a prefix of another first.
using NaturalSortRun = std::tuple<bool, size_t, std::string, size_t>;
using NaturalSortKey = std::vector<NaturalSortRun>;

static bool isDigit(char c) { return c >= '0' && c <= '9'; }

static NaturalSortKey naturalSortKey(const std::string& name) {
    NaturalSortKey runs;
    size_t start = 0;
    while (start < name.size()) {
        bool digits = isDigit(name[start]);
        size_t end = start;
        while (end < name.size() && isDigit(name[end]) == digits)
            ++end;
        if (digits) {
            size_t zeros = start;
            while (zeros + 1 < end && name[zeros] == '0')
                ++zeros;
            runs.emplace_back(false, end - zeros, name.substr(zeros, end - zeros),
                              end - start);
        } else {
            runs.emplace_back(true, 0, name.substr(start, end - start), 0);
        }
        start = end;
    }
    return runs;
}

static void determineLinearNodePositions(Graph& ogdfGraph,
                                        GraphAttributes& ogdfGraphAttributes,
                                        EdgeArray<double>& ogdfEdgeLengths,
                                        OGDFGraphLayout& layoutMap,
                                        const AssemblyGraph& graph,
                                        const LayoutSettings& settings) {
    std::vector<std::pair<NaturalSortKey, DeBruijnNode*>> keyed;
    for (auto* node : graph.nodes)
        keyed.push_back({naturalSortKey(node->getNameWithoutSign()), node});
    std::stable_sort(keyed.begin(), keyed.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });

    // Positions are compared in hundredths, so a smaller step would test the same
    // one again: forever at an edgeLength of 0
    double yStep = std::max(settings.edgeLength, 0.01);
    std::set<std::pair<long long, long long>> usedStartPositions;
    double lastXPos = 0.0;

    for (const auto& [key, node] : keyed) {
        std::optional<double> upstreamEndPos;
        for (DeBruijnNode* upstreamNode : node->getUpstreamNodes()) {
            auto it = layoutMap.find(upstreamNode);
            if (it != layoutMap.end())
                upstreamEndPos = std::max(upstreamEndPos.value_or(-INFINITY),
                                          ogdfGraphAttributes.x(it->second.back()));
        }

        double xPos = upstreamEndPos.value_or(lastXPos) + settings.edgeLength;
        double yPos = 0.0;
        long long intXPos = (long long)(xPos * 100.0);
        long long intYPos = (long long)(yPos * 100.0);

        while (usedStartPositions.find({intXPos, intYPos}) != usedStartPositions.end()) {
            yPos += yStep;
            intYPos = (long long)(yPos * 100.0);
        }

        addToOgdfGraph(node, ogdfGraph, ogdfGraphAttributes, ogdfEdgeLengths,
                      layoutMap, settings, xPos, yPos, true);
        usedStartPositions.insert({intXPos, intYPos});
        lastXPos = ogdfGraphAttributes.x(layoutMap[node].back());
    }
}

static void buildGraph(Graph& ogdfGraph,
                      GraphAttributes& ogdfGraphAttributes,
                      EdgeArray<double>& ogdfEdgeLengths,
                      OGDFGraphLayout& layoutMap,
                      const AssemblyGraph& graph,
                      const LayoutSettings& settings) {
    if (settings.useLinearLayout) {
        determineLinearNodePositions(ogdfGraph, ogdfGraphAttributes, ogdfEdgeLengths,
                                    layoutMap, graph, settings);
    } else {
        for (auto* node : graph.nodes)
            addToOgdfGraph(node, ogdfGraph, ogdfGraphAttributes, ogdfEdgeLengths,
                          layoutMap, settings, 0.0, 0.0, false);
    }

    for (const DeBruijnEdge* edge : graph.edges)
        addToOgdfGraph(edge, ogdfGraph, ogdfEdgeLengths, layoutMap, settings);
}

// Rectangle calculation and packing helpers
static fmmm::Rectangle calculateBoundingRectangle(const GraphAttributes& GA,
                                                  const List<ogdf::node>& nodesInCC,
                                                  double componentSeparation,
                                                  int componentIndex) {
    ogdf::node first = nodesInCC.front();
    fmmm::Rectangle r;

    double max_boundary = std::max(GA.width(first) / 2, GA.height(first) / 2);
    double x_min = GA.x(first) - max_boundary;
    double x_max = GA.x(first) + max_boundary;
    double y_min = GA.y(first) - max_boundary;
    double y_max = GA.y(first) + max_boundary;

    for (ogdf::node v : nodesInCC) {
        max_boundary = std::max(GA.width(v) / 2, GA.height(v) / 2);
        double act_x_min = GA.x(v) - max_boundary;
        double act_x_max = GA.x(v) + max_boundary;
        double act_y_min = GA.y(v) - max_boundary;
        double act_y_max = GA.y(v) + max_boundary;

        if (act_x_min < x_min) x_min = act_x_min;
        if (act_x_max > x_max) x_max = act_x_max;
        if (act_y_min < y_min) y_min = act_y_min;
        if (act_y_max > y_max) y_max = act_y_max;
    }

    x_min -= componentSeparation / 2;
    x_max += componentSeparation / 2;
    y_min -= componentSeparation / 2;
    y_max += componentSeparation / 2;

    r.set_rectangle(x_max - x_min, y_max - y_min, x_min, y_min, componentIndex);
    return r;
}

static double calculateArea(double width, double height, int comp_nr, double aspectRatio) {
    double scaling = 1.0;
    if (comp_nr == 1) {
        double ratio = width / height;
        if (ratio < aspectRatio) {
            scaling = aspectRatio / ratio;
        } else {
            scaling = ratio / aspectRatio;
        }
    }
    return width * height * scaling;
}

static List<fmmm::Rectangle> rotateComponentsAndCalculateBoundingRectangles(
        GraphAttributes& GA,
        const Array<List<ogdf::node>>& nodesInCC,
        double componentSeparation,
        double aspectRatio) {
    const int stepsForRotatingComponents = 50;
    int numCCs = nodesInCC.size();
    const Graph& G = GA.constGraph();
    List<fmmm::Rectangle> R;

    for (int i = 0; i < numCCs; i++) {
        fmmm::Rectangle r_best;
        NodeArray<DPoint> best_coords(G), old_coords(G);

        r_best = calculateBoundingRectangle(GA, nodesInCC[i], componentSeparation, i);
        double best_area = calculateArea(r_best.get_width(), r_best.get_height(),
                                        numCCs, aspectRatio);

        for (ogdf::node v : nodesInCC[i])
            old_coords[v] = best_coords[v] = GA.point(v);

        // Rotate the components
        for (int j = 1; j <= stepsForRotatingComponents; j++) {
            double angle = Math::pi_2 * (double(j) / double(stepsForRotatingComponents + 1));
            double sin_j = sin(angle);
            double cos_j = cos(angle);

            for (ogdf::node v : nodesInCC[i]) {
                DPoint new_pos;
                new_pos.m_x = cos_j * old_coords[v].m_x - sin_j * old_coords[v].m_y;
                new_pos.m_y = sin_j * old_coords[v].m_x + cos_j * old_coords[v].m_y;
                GA.x(v) = new_pos.m_x;
                GA.y(v) = new_pos.m_y;
            }

            fmmm::Rectangle r_act = calculateBoundingRectangle(GA, nodesInCC[i],
                                                               componentSeparation, i);
            double act_area = calculateArea(r_act.get_width(), r_act.get_height(),
                                           numCCs, aspectRatio);

            double act_area_PI_half_rotated;
            if (numCCs == 1)
                act_area_PI_half_rotated = calculateArea(r_act.get_height(),
                                                        r_act.get_width(),
                                                        numCCs, aspectRatio);

            if (act_area < best_area) {
                r_best = r_act;
                best_area = act_area;
                for (ogdf::node v : nodesInCC[i])
                    best_coords[v] = GA.point(v);
            } else if ((numCCs == 1) && (act_area_PI_half_rotated < best_area)) {
                r_best = r_act;
                best_area = act_area_PI_half_rotated;
                for (ogdf::node v : nodesInCC[i])
                    best_coords[v] = GA.point(v);
            }
        }

        // Tip rectangle if needed
        double ratio = r_best.get_width() / r_best.get_height();
        if ((aspectRatio < 1 && ratio > 1) || (aspectRatio >= 1 && ratio < 1)) {
            for (ogdf::node v : nodesInCC[i]) {
                DPoint new_pos;
                new_pos.m_x = best_coords[v].m_y * (-1);
                new_pos.m_y = best_coords[v].m_x;
                best_coords[v] = new_pos;
            }

            DPoint new_dlc;
            new_dlc.m_x = r_best.get_old_dlc_position().m_y * (-1) - r_best.get_height();
            new_dlc.m_y = r_best.get_old_dlc_position().m_x;

            double new_width = r_best.get_height();
            double new_height = r_best.get_width();
            r_best.set_width(new_width);
            r_best.set_height(new_height);
            r_best.set_old_dlc_position(new_dlc);
        }

        for (ogdf::node v : nodesInCC[i]) {
            GA.x(v) = best_coords[v].m_x;
            GA.y(v) = best_coords[v].m_y;
        }

        R.pushBack(r_best);
    }

    return R;
}

static void reassembleDrawings(GraphAttributes& GA,
                              double componentSeparation,
                              double aspectRatio,
                              const Array<List<ogdf::node>>& nodesInCC,
                              bool rotateComponents) {
    // Without rotation the components are still packed: a cut can arrive in
    // several (KIR does), and stacking them is what keeps them apart.
    List<fmmm::Rectangle> R;
    if (rotateComponents) {
        R = rotateComponentsAndCalculateBoundingRectangles(GA, nodesInCC,
                                                           componentSeparation, aspectRatio);
    } else {
        for (int i = 0; i < nodesInCC.size(); i++) {
            R.pushBack(calculateBoundingRectangle(GA, nodesInCC[i], componentSeparation, i));
        }
    }

    double aspect_ratio_area, bounding_rectangles_area;
    fmmm::MAARPacking().pack_rectangles_using_Best_Fit_strategy(
        R, aspectRatio,
        ogdf::FMMMOptions::PreSort::DecreasingHeight,
        rotateComponents ? ogdf::FMMMOptions::TipOver::NoGrowingRow
                         : ogdf::FMMMOptions::TipOver::None,
        aspect_ratio_area, bounding_rectangles_area);

    for (const auto& r : R) {
        int i = r.get_component_index();
        if (r.is_tipped_over()) {
            for (auto v : nodesInCC[i]) {
                DPoint tipped_pos(-GA.y(v), GA.x(v));
                GA.x(v) = tipped_pos.m_x;
                GA.y(v) = tipped_pos.m_y;
            }
        }

        for (auto v : nodesInCC[i]) {
            DPoint newpos = GA.point(v);
            newpos += r.get_new_dlc_position();
            newpos -= r.get_old_dlc_position();
            GA.x(v) = newpos.m_x;
            GA.y(v) = newpos.m_y;
        }
    }
}

namespace layout {

GraphLayout layoutGraph(const AssemblyGraph& graph, const LayoutSettings& settings) {
    Graph G;
    EdgeArray<double> edgeLengths(G);
    GraphAttributes GA(G,
                      GraphAttributes::nodeGraphics | GraphAttributes::edgeGraphics);
    OGDFGraphLayout ogdfLayout;

    buildGraph(G, GA, edgeLengths, ogdfLayout, graph, settings);

    NodeArray<int> componentNumber(G);
    int numberOfComponents = connectedComponents(G, componentNumber);

    if (numberOfComponents == 0)
        return {};

    Array<List<ogdf::node>> nodesInCC(numberOfComponents);
    for (auto v : G.nodes)
        nodesInCC[componentNumber[v]].pushBack(v);

    bool anySeed = std::any_of(graph.nodes.begin(), graph.nodes.end(),
                               [](const DeBruijnNode* node) { return node->hasSeed(); });
    bool keepPositions = settings.useLinearLayout || anySeed;

    for (int i = 0; i < numberOfComponents; i++) {
        FMMMLayout fmmm;
        configure(fmmm, settings, keepPositions, G.numberOfNodes());

        GraphCopy GC;
        EdgeArray<double> cedgeLengths(GC);
        EdgeArray<ogdf::edge> auxCopy(G);

        GC.createEmpty(G);
        GC.initByNodes(nodesInCC[i], auxCopy);
        GraphAttributes cGA(GC, GA.attributes());

        for (ogdf::node v : GC.nodes) {
            cGA.x(v) = GA.x(GC.original(v));
            cGA.y(v) = GA.y(GC.original(v));
            cGA.width(v) = GA.width(GC.original(v));
            cGA.height(v) = GA.height(GC.original(v));
        }

        for (ogdf::edge e : GC.edges)
            cedgeLengths(e) = edgeLengths(GC.original(e));

        fmmm.call(cGA, cedgeLengths);

        for (ogdf::node v : GC.nodes) {
            ogdf::node w = GC.original(v);
            if (w != nullptr) {
                GA.x(w) = cGA.x(v);
                GA.y(w) = cGA.y(v);
            }
        }
    }

    reassembleDrawings(GA, settings.componentSeparation, settings.aspectRatio,
                       nodesInCC, settings.rotateComponents);

    GraphLayout result;
    for (auto* node : graph.nodes) {
        auto it = ogdfLayout.find(node);
        if (it == ogdfLayout.end())
            continue;
        std::vector<Point> points;
        for (ogdf::node v : it->second)
            points.push_back(Point(GA.x(v), GA.y(v)));
        result.emplace_back(node, std::move(points));
    }
    return result;
}

} // namespace layout
