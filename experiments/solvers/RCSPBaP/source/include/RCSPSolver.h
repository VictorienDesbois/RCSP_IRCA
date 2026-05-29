#ifndef RCSP_IrcaSolver_H
#define RCSP_IrcaSolver_H

#include "InputUser.h"

#include <vector>

#include <bcModelIrcaSolver.hpp>

namespace rcsp
{
	class IrcaSolver : public InputUser
	{
	public:
		IrcaSolver(BcFormulation spForm);
		virtual ~IrcaSolver() {}

#ifdef BCP_RCSP_IS_FOUND
        BcRCSPFunctor * getOracle() { return oracle; }
#endif

	private:
		BcFormulation spForm;

		std::vector<BcVertex> vertices;
		
#ifdef BCP_RCSP_IS_FOUND
        BcRCSPFunctor * oracle;
#endif

        void buildVertices(BcNetwork & network, std::vector<BcNetworkResource> & resources);
		void buildArcs(BcNetwork & network, std::vector<BcNetworkResource> & resources);
	};
}

#endif
