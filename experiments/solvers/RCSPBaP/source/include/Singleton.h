#ifndef RCSP_SINGLETON_H
#define RCSP_SINGLETON_H

#include <stdlib.h>

namespace rcsp
{
	template<typename T>
	class Singleton
	{
	public:
		virtual ~Singleton() {}

		static T& getInstance()
		{
			if (singleton == NULL)
				singleton = new T();
			return *singleton;
		}

		static inline const T& getBuilt()
		{
			return *singleton;
		}

		void destroy()
		{
			delete singleton;
		}

	protected:
		Singleton() {}
		static T* singleton;
	};

	template<typename T>
	T* Singleton<T>::singleton = NULL;
}

#endif
