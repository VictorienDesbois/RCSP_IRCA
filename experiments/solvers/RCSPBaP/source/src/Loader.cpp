/**
 *
 * This file Loader.cpp is a part of BaPCod - a generic Branch-And-Price Code.
 * https://bapcod.math.u-bordeaux.fr
 *
 * Inria Bordeaux, All Rights Reserved. 
 * See License.pdf file for license terms.
 * 
 * This file is available only for academic use. 
 * For other uses, please contact stip-bso@inria.fr.
 *
 **/

#include "Loader.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <locale>
#include <cmath>
#include <cstring>
#include <set>
#include <limits>
#include <sstream>

#include "Data.h"
#include "Parameters.h"

rcsp::Loader::Loader() : data(Data::getInstance()), parameters(Parameters::getInstance()) {}

bool rcsp::Loader::loadParameters(const std::string & file_name, int argc, char* argv[])
{
    return parameters.loadParameters(file_name, argc, argv);
}


bool rcsp::Loader::loadData(const std::string & file_name, bool is_classical_rcsp, int source, int target, std::vector<int> resourceLimits)
{

    _is_classical_rcsp = is_classical_rcsp;
    _source = source;
    _target = target;
    _resourceLimits = resourceLimits;

    std::ifstream ifs(file_name.c_str(), std::ios::in);
    if (!ifs)
    {
        std::cerr << "Instance reader error : cannot open file " << file_name << std::endl;
        return false;
    }

    if (ifs.eof())
    {
        std::cerr << "Instance reader error : empty input file " << file_name << std::endl;
        ifs.close();
        return false;
    }

    data.name = file_name;

    bool success = false;
    success = loadRCSPFile(ifs);

    ifs.close();
    return success;
}

bool rcsp::Loader::loadRCSPFile(std::ifstream & ifs)
{
    std::string line;
    int sourceId = -1, sinkId = -1;

    data.nodes.clear();
    data.arcs.clear();
    data.resources_prop.clear();
    data.nbNodes = 0;
    data.nbResources = 0;
    data.sourceNode = -1;
    data.sinkNode = -1;

    const bool classical = _is_classical_rcsp;

    // Read next non-empty, non-comment line.
    // Comments start with '#'. Inline comments are also removed.
    auto nextMeaningfulLine = [&](std::string &out) -> bool
    {
        while (std::getline(ifs, out))
        {
            std::size_t hashPos = out.find('#');
            if (hashPos != std::string::npos)
                out.erase(hashPos);

            std::size_t first = out.find_first_not_of(" \t\r\n");
            if (first == std::string::npos)
                continue;

            out.erase(0, first);
            return true;
        }
        return false;
    };

    // -------------------------
    // Parse nb_vertices (ignored)
    // -------------------------
    if (!nextMeaningfulLine(line))
    {
        std::cerr << "Parse error: empty file" << std::endl;
        return false;
    }

    // -------------------------
    // Parse source
    // -------------------------
    if (!nextMeaningfulLine(line))
    {
        std::cerr << "Parse error: expected 'source <id>'" << std::endl;
        return false;
    }

    if (sscanf(line.c_str(), "source %d", &sourceId) != 1)
    {
        std::cerr << "Parse error: expected 'source <id>'" << std::endl;
        return false;
    }

    // -------------------------
    // Parse target (sink)
    // -------------------------
    if (!nextMeaningfulLine(line))
    {
        std::cerr << "Parse error: expected 'target <id>'" << std::endl;
        return false;
    }

    if (sscanf(line.c_str(), "target %d", &sinkId) != 1)
    {
        std::cerr << "Parse error: expected 'target <id>'" << std::endl;
        return false;
    }

    // -------------------------
    // Parse resources
    // -------------------------
    if (!nextMeaningfulLine(line))
    {
        std::cerr << "Parse error: expected 'Resources ...' line" << std::endl;
        return false;
    }

    if (line.rfind("Resources", 0) != 0)
    {
        std::cerr << "Parse error: expected 'Resources' line" << std::endl;
        return false;
    }

    {
        std::stringstream ss(line);
        std::string tmp;
        ss >> tmp; // "Resources"

        while (ss >> tmp)
        {
            if (tmp == "d")
                data.resources_prop.push_back(true);
            else if (tmp == "nd")
                data.resources_prop.push_back(false);
            else
            {
                std::cerr << "Parse error: unknown resource '" << tmp << "'" << std::endl;
                return false;
            }
        }
    }

    data.nbResources = static_cast<int>(data.resources_prop.size());

    // -------------------------
    // Parse vertices
    // -------------------------
    std::set<int> nodeIds;

    if (!nextMeaningfulLine(line))
    {
        std::cerr << "Parse error: expected vertices/edges" << std::endl;
        return false;
    }

    while (!line.empty() && line[0] == 'v')
    {
        int nodeId;
        if (sscanf(line.c_str(), "v %d", &nodeId) != 1)
        {
            std::cerr << "Parse error: invalid vertex '" << line << "'" << std::endl;
            return false;
        }

        data.nodes.push_back(Node(nodeId));
        nodeIds.insert(nodeId);

        if (!nextMeaningfulLine(line))
            break;
    }

    data.nbNodes = static_cast<int>(data.nodes.size());

    if (data.nbNodes < 2)
    {
        std::cerr << "Parse error: not enough vertices" << std::endl;
        return false;
    }

    const int fakeSourceId = data.nbNodes - 2;
    const int fakeTargetId = data.nbNodes - 1;

    if (classical)
    {
        if (_source >= 0 && nodeIds.find(_source) == nodeIds.end())
        {
            std::cerr << "Warning: custom source " << _source
                      << " not found in vertex set; using file source " << sourceId
                      << std::endl;
        }
        if (_target >= 0 && nodeIds.find(_target) == nodeIds.end())
        {
            std::cerr << "Warning: custom target " << _target
                      << " not found in vertex set; using file target " << sinkId
                      << std::endl;
        }
    }

    data.sourceNode = sourceId;
    data.sinkNode = sinkId;

    if (nodeIds.find(data.sourceNode) == nodeIds.end() ||
        nodeIds.find(data.sinkNode) == nodeIds.end())
    {
        std::cerr << "Parse error: source or target not in nodes" << std::endl;
        return false;
    }

    // -------------------------
    // Parse edges
    // -------------------------
    do
    {
        if (line.empty())
            continue;

        if (line[0] != 'e')
        {
            std::cerr << "Parse error: expected edge line" << std::endl;
            return false;
        }

        int from, to;
        if (sscanf(line.c_str(), "e %d %d", &from, &to) != 2)
        {
            std::cerr << "Parse error: invalid edge '" << line << "'" << std::endl;
            return false;
        }

        int u = from;
        int v = to;

        if (classical)
        {
            if (from == fakeSourceId && _source >= 0)
            {
                v = _source;
            }
            else if (to == fakeTargetId && _target >= 0)
            {
                u = _target;
            }
        }

        Arc arc(u, v);

        std::stringstream ss(line);
        std::string segment;

        std::getline(ss, segment, ';'); // skip "e u v"

        int resourceCount = 0;

        while (std::getline(ss, segment, ';'))
        {
            std::stringstream rs(segment);
            double c, lb, ub;

            if (!(rs >> c >> lb >> ub))
                continue;

            if (resourceCount == 0)
                c = std::max(0.0, c);

            if (resourceCount >= data.nbResources)
            {
                std::cerr << "Too many resources in edge" << std::endl;
                return false;
            }

            bool disposable = data.resources_prop[resourceCount];

            if (classical && disposable)
            {
                if (resourceCount < static_cast<int>(_resourceLimits.size()))
                {
                    c = std::max(0.0, c);
                    lb = -1.0;
                    ub = static_cast<double>(_resourceLimits[resourceCount]);
                }
                else
                {
                    std::cerr << "Warning: missing custom upper bound for resource "
                              << resourceCount
                              << ", keeping bound from file" << std::endl;
                }
            }

            arc.resources.push_back(ResourceSpec(disposable, c, lb, ub));
            ++resourceCount;
        }

        if (resourceCount != data.nbResources)
        {
            std::cerr << "Parse error: edge has "
                      << resourceCount << " resources, expected "
                      << data.nbResources << std::endl;
            return false;
        }

        arc.cost = static_cast<int>(arc.resources[0].consumption);
        data.arcs.push_back(arc);

    } while (nextMeaningfulLine(line));

    if (data.arcs.empty())
    {
        std::cerr << "Parse error: no arcs" << std::endl;
        return false;
    }

    std::cout << "RCSP file loaded: "
              << data.nbNodes << " nodes, "
              << data.arcs.size() << " arcs, "
              << data.nbResources << " resources"
              << std::endl;

    return true;
}