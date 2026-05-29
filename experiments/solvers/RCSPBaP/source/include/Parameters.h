#ifndef RCSP_PARAMETERS_H
#define RCSP_PARAMETERS_H

#include "Singleton.h"
#include "bcParameterParserC.hpp"

namespace rcsp
{
	class Parameters : public Singleton<Parameters>, ParameterParser
	{
		friend class Singleton<Parameters>;
	public:
		Parameters();
		virtual ~Parameters() {}

		bool loadParameters(const std::string & parameterFileName, int argc, char* argv[]);

        ApplicationParameter<double> cutOffValue;
        ApplicationParameter<bool> silent;
	};
}

#endif
