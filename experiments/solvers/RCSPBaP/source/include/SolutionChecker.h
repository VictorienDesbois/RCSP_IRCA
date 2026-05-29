#ifndef RCSP_SOLUTIONCHECKER_H
#define RCSP_SOLUTIONCHECKER_H

#include <bcModelPointerC.hpp>
#include <bcModelIrcaSolver.hpp>
#include "InputUser.h"

#include <vector>

namespace rcsp
{
    struct Path
    {
        int id;
        double cost;
        std::vector<int> vertIds;
        std::vector<int> arcIds;  // arc indices from data.arcs

        Path(const BcSolution & solution, int id);
    };

    struct Solution
    {
        std::vector<Path> paths;
        double cost;
        bool feasible;

        explicit Solution(const BcSolution & solution);
    };

	class SolutionChecker : public BcSolutionFoundCallback, public InputUser
	{
	public:
		bool isFeasible(const BcSolution& solution, bool printSolution = false, bool best = false) const;
		bool operator()(BcSolution new_solution) const override;
	};
}

#endif
