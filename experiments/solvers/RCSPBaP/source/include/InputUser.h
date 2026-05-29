#ifndef RCSP_INPUTUSER_H
#define RCSP_INPUTUSER_H

#include "Data.h"
#include "Parameters.h"

namespace rcsp
{
	class InputUser
	{
	protected:
		InputUser() : data(Data::getInstance()), params(Parameters::getInstance()) {}

		const Data & data;
		const Parameters & params;
	};
}

#endif
