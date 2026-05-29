#ifndef RCSP_MODEL_H
#define RCSP_MODEL_H

#include <bcModelPointerC.hpp>
#include "InputUser.h"

namespace rcsp
{
	class Model : public BcModel, InputUser
	{
	public:
		Model(const BcInitialisation& bc_init);
		virtual ~Model() {}
	};
}

#endif
