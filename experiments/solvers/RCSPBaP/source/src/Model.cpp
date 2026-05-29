/**
 *
 * This file Model.cpp is a part of BaPCod - a generic Branch-And-Price Code.
 * https://bapcod.math.u-bordeaux.fr
 *
 * Inria Bordeaux, All Rights Reserved. 
 * See License.pdf file for license terms.
 * 
 * This file is available only for academic use. 
 * For other uses, please contact stip-bso@inria.fr.
 *
 **/

#include <Parameters.h>

#include "Model.h"
#include "bcModelingLanguageC.hpp"
#include "Data.h"
#include "IrcaSolver.h"


rcsp::Model::Model(const BcInitialisation& bc_init) : BcModel(bc_init, bc_init.instanceFile())
{
    // Objective
    BcObjective objective(*this);
    objective.setStatus(BcObjStatus::minFloat);

    double upperBound = params.cutOffValue();
    if (upperBound != std::numeric_limits<double>::infinity())
        objective <= upperBound + 0.1;
    objective.setArtCostValue(std::abs(upperBound) < 1e4 ? std::abs(upperBound) : 1e4);

    // Master problem
    BcMaster master(*this);

    // Branching
    // BcBranchingConstrArray edgeBranching(master, "EDGE", SelectionStrategy::MostFractional, 1.0);
    // for (const auto& arc : data.arcs)
    //     edgeBranching(arc.fromNode, arc.toNode);

    BcColGenSpArray rcspCGSp(*this);
    // Loop over subproblems (only a single one)

    BcFormulation spForm = rcspCGSp(0);

    // Only one path allowed
    spForm == 1;

    // Arc variables
    BcVarArray xVar(spForm, "ARC");
    xVar.type('I');
    xVar.priorityForMasterBranching(-1);
    xVar.priorityForSubproblemBranching(1.0);
    // xVar.priorityForSubproblemBranching(-1);
    xVar.defineIndexNames(MultiIndexNames('i', 'j'));

    // Link variables to master
    for (const auto& arc : data.arcs)
    {
        BcVar bcVar = xVar(arc.fromNode, arc.toNode);
        objective += arc.cost * bcVar;
        // edgeBranching[arc.fromNode][arc.toNode] += bcVar;
    }

    // Attach RCSP solver to this subproblem
    IrcaSolver solver(spForm);

#ifdef BCP_RCSP_IS_FOUND
        spForm.attach(solver.getOracle());
#endif

    std::cout << "End of Model init" << std::endl;

    // Optional: rank-1 cuts
    // BcLimMemRankOneCutConstrArray limMemRank1Cuts(master);
}
