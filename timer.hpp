#pragma once 

#include <print>
#include <chrono>

class Timer 
{
	public:
		Timer() : start( std::chrono::high_resolution_clock::now() )
		{
		}
		~Timer() 
		{
			end = std::chrono::high_resolution_clock::now() ;
			duration = end - start ;
		    std::println("time: {}s( {}ms )", duration.count(), duration.count() * 1000.0f);
		}
	private:
		std::chrono::time_point<std::chrono::steady_clock> start , end ;
		std::chrono::duration<float> duration{} ;
} ; 
