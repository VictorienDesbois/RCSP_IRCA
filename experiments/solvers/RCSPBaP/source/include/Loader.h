#ifndef RCSP_LOADER_H
#define RCSP_LOADER_H

#include <string>
#include <vector>


namespace rcsp
{
	class Data;
	class Parameters;

	class Loader
	{
	public:
		Loader();

		bool loadData(const std::string & file_name, bool is_classical_rcsp, int source, int target, std::vector<int> resourceLimits);
		bool loadParameters(const std::string & file_name, int argc, char* argv[]);

	private:
		Data & data;
		Parameters & parameters;

		bool _is_classical_rcsp;
		int _source;
		int _target;
		std::vector<int> _resourceLimits;

		bool loadRCSPFile(std::ifstream & ifs);
	};
}

#endif
