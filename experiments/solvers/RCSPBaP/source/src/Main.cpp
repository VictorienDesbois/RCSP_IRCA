/**
 *
 * This file Main.cpp is a part of BaPCod - a generic Branch-And-Price Code.
 * https://bapcod.math.u-bordeaux.fr
 *
 * Inria Bordeaux, All Rights Reserved. 
 * See License.pdf file for license terms.
 * 
 * This file is available only for academic use. 
 * For other uses, please contact stip-bso@inria.fr.
 *
 **/

#include <iostream>
#include <cstdlib>
#include <string>
#include <vector>

#include <bcModelPointerC.hpp>
#include <bcModelMasterC.hpp>

#include "Parameters.h"
#include "Loader.h"

#include "Model.h"
#include "SolutionChecker.h"

using namespace std;



struct CustomArgs
{
    bool hasSource = false;
    bool hasTarget = false;
    int source = -1;
    int target = -1;
    std::vector<int> resourceLimits;
};

static bool parseInt(const char* s, int& out)
{
    if (!s) return false;
    char* end = nullptr;
    long v = std::strtol(s, &end, 10);
    if (*s == '\0' || *end != '\0') return false;
    out = static_cast<int>(v);
    return true;
}

static CustomArgs parseCustomArgs(int argc, char** argv)
{
    CustomArgs args;

    for (int i = 1; i < argc; ++i)
    {
        std::string opt = argv[i];

        if (opt == "--source")
        {
            if (i + 1 < argc && parseInt(argv[i + 1], args.source))
            {
                ++i;
                args.hasSource = true;
            }
            else
            {
                std::cerr << "[Warning] Ignoring invalid or missing value for --source\n";
            }
        }
        else if (opt == "--target")
        {
            if (i + 1 < argc && parseInt(argv[i + 1], args.target))
            {
                ++i;
                args.hasTarget = true;
            }
            else
            {
                std::cerr << "[Warning] Ignoring invalid or missing value for --target\n";
            }
        }
        else if (opt == "--rl" || opt == "--resource-limit")
        {
            bool found = false;

            while (i + 1 < argc && argv[i + 1][0] != '-')
            {
                int v;
                if (parseInt(argv[i + 1], v))
                {
                    args.resourceLimits.push_back(v);
                    ++i;
                    found = true;
                }
                else
                {
                    std::cerr << "[Warning] Skipping invalid resource limit: "
                              << argv[i + 1] << "\n";
                    ++i;
                }
            }

            if (!found)
            {
                std::cerr << "[Warning] --rl provided but no valid values found\n";
            }
        }
    }

    // Optional: global warnings if missing
    if (!args.hasSource)
        std::cerr << "[Info] No --source provided (using default: -1)\n";

    if (!args.hasTarget)
        std::cerr << "[Info] No --target provided (using default: -1)\n";

    return args;
}


int main(int argc, char** argv)
{
	BcInitialisation bapcodInit(argc, argv);

	// classical RCSP parameters (source and target custom + upper bounds on resources)
	CustomArgs custom = parseCustomArgs(argc, argv);

	bool is_classical_rcsp = custom.hasSource && custom.hasTarget && custom.resourceLimits.size() > 0;

	if (is_classical_rcsp) {
		std::cout << "Solving a classical RCSP instance:" << std::endl;
		std::cout << "source = " << custom.source << "\n";
		std::cout << "target = " << custom.target << "\n";

		std::cout << "resource limits: ";
		for (int v : custom.resourceLimits) std::cout << v << ' ';
		std::cout << '\n';	
	}

	// load the instance
	rcsp::Loader loader;
	if (!loader.loadParameters(bapcodInit.configFile(), argc, argv) || 
		!loader.loadData(bapcodInit.instanceFile(), is_classical_rcsp, custom.source, custom.target, custom.resourceLimits) ) {
			return -1;
	}

    rcsp::SolutionChecker * sol_checker = new rcsp::SolutionChecker;

    rcsp::Model model(bapcodInit);
	// model.attach(sol_checker);
	
	BcSolution solution(model.master());
	
	std::cout << "Solver start" << std::endl;
	
	solution = model.solve();

	std::cout << "End of the solving process" << std::endl;

	// Print solution structure
	std::cout << "\n=== Solution Structure ===" << std::endl;
	BcSolution subSol = solution.next();
	if (subSol.defined())
	{
		const BcNetwork network(subSol.formulation().network());
		const std::vector<int> & arcIds = subSol.orderedIds();
		
		std::cout << "Path found with " << arcIds.size() << " arcs:" << std::endl;
		std::cout << "Path: ";
		
		if (!arcIds.empty())
		{
			std::cout << network.getArc(arcIds[0]).tail().ref();
			for (int arcId : arcIds)
			{
				BcArc arc = network.getArc(arcId);
				std::cout << " -> " << arc.head().ref();
			}
		}
		std::cout << std::endl;
		std::cout << "Total cost: " << subSol.cost() << std::endl;
	} else {
		std::cout << "ERROR !!! THERE IS NO SUBSOLUTION" << std::endl;
	}
	std::cout << "==========================\n" << std::endl;

	sol_checker->isFeasible(solution, true, true);

	if (bapcodInit.statFile() != "none")
	{
		std::ofstream fs(bapcodInit.statFile().c_str(), std::ios::app);
        bapcodInit.outputBaPCodStatistics(bapcodInit.instanceFile(), std::cout, fs,
                                          bapcodInit.statFile() + std::string(".out"));
		fs.close();
	}
	else
	{
        bapcodInit.outputBaPCodStatistics(bapcodInit.instanceFile());
    }

	return 0;
}
