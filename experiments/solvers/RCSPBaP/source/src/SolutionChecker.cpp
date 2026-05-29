/**
 *
 * This file SolutionChecker.cpp is a part of BaPCod - a generic Branch-And-Price Code.
 * https://bapcod.math.u-bordeaux.fr
 *
 * Inria Bordeaux, All Rights Reserved. 
 * See License.pdf file for license terms.
 * 
 * This file is available only for academic use. 
 * For other uses, please contact stip-bso@inria.fr.
 *
 **/

#include "SolutionChecker.h"
#include "Data.h"


rcsp::Path::Path(const BcSolution & solution, int id)
    : id(id), cost(solution.cost()), arcIds(), vertIds()
{
    arcIds.assign(solution.orderedIds().begin(),
                  solution.orderedIds().end());

    if (arcIds.empty())
    {
        std::cout << "Error! A path in the solution is empty!" << std::endl;
        return;
    }

    const BcNetwork network(solution.formulation().network());

    auto arcIt = arcIds.begin();
    vertIds.push_back(network.getArc(*arcIt).tail().ref());

    while (arcIt != arcIds.end())
    {
        vertIds.push_back(network.getArc(*arcIt).head().ref());
        ++arcIt;
    }
}


rcsp::Solution::Solution(const BcSolution & solution) :
        paths(), cost(solution.cost()), feasible(false)
{
    BcSolution sol = solution.next(); // skip master solution

    if (sol.defined())
    {
        paths.emplace_back(sol, 0);
    }
    else
    {
        std::cout << "Warning: no path found in solution." << std::endl;
    }
}


bool rcsp::SolutionChecker::isFeasible(const BcSolution & bcSolution,
                                       bool printSolution,
                                       bool best) const
{
    Solution solution(bcSolution);

    if (printSolution) {
        std::cout << "------------------------------------------ " << std::endl;
        if (best)
            std::cout << "Best found solution of value " << solution.cost << " : " << std::endl;
        else
            std::cout << "New solution of value " << solution.cost << " : " << std::endl;
    }

    solution.feasible = true;

    if (solution.paths.empty())
    {
        solution.feasible = false;
        if (printSolution)
            std::cout << "No path found." << std::endl;
        return false;
    }

    Path & path = solution.paths[0];

    if (path.vertIds.empty())
    {
        solution.feasible = false;
        if (printSolution)
            std::cout << "Path is empty." << std::endl;
        return false;
    }

    // Check start and end
    if (path.vertIds.front() != data.sourceNode)
        solution.feasible = false;

    if (path.vertIds.back() != data.sinkNode)
        solution.feasible = false;

    // Resource accumulators
    std::vector<double> resources(data.nbResources, 0.0);
    double totalCost = 0.0;

    if (printSolution)
        std::cout << "Path " << path.id << " : " << path.vertIds.front();

    // Traverse path
    for (size_t i = 1; i < path.vertIds.size(); ++i)
    {
        int prevNode = path.vertIds[i - 1];
        int currNode = path.vertIds[i];

        // find arc between nodes
        int arcId = -1;
        for (size_t a = 0; a < data.arcs.size(); ++a)
        {
            if (data.arcs[a].fromNode == prevNode &&
                data.arcs[a].toNode == currNode)
            {
                arcId = a;
                break;
            }
        }

        if (arcId == -1)
        {
            solution.feasible = false;
            if (printSolution)
                std::cout << " -> " << currNode << "(invalid arc)";
            continue;
        }

        const Arc & arc = data.arcs[arcId];
        totalCost += arc.cost;

        // update resources
        for (int r = 0; r < data.nbResources; ++r)
        {
            const ResourceSpec & spec = arc.resources[r];
            resources[r] += spec.consumption;

            // check non-disposable resources immediately
            if (!spec.disposable)
            {
                if (resources[r] < spec.lowerBound ||
                    resources[r] > spec.upperBound)
                {
                    solution.feasible = false;
                }
            }
        }

        if (printSolution)
        {
            std::cout << " -> " << currNode << "(";
            for (int r = 0; r < data.nbResources; ++r)
            {
                std::cout << resources[r];
                if (r + 1 < data.nbResources)
                    std::cout << ",";
            }
            std::cout << ")";
        }
    }

    // Final check for disposable resources
    for (int r = 0; r < data.nbResources; ++r)
    {
        // use last arc spec as reference for bounds
        // (assuming consistent bounds across arcs)
        const ResourceSpec & spec =
            data.arcs[path.arcIds.back()].resources[r];

        if (spec.disposable)
        {
            if (resources[r] < spec.lowerBound ||
                resources[r] > spec.upperBound)
            {
                solution.feasible = false;
            }
        }
    }

    if (printSolution)
    {
        std::cout << ", cost = " << totalCost << std::endl;
        std::cout << "Solution is "
                  << (solution.feasible ? "" : "NOT ")
                  << "feasible" << std::endl;
        std::cout << "------------------------------------------ " << std::endl;
    }

    return solution.feasible;
}



bool rcsp::SolutionChecker::operator()(BcSolution new_solution) const
{
	return isFeasible(new_solution, true, false);
}
