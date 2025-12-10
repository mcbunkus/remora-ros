
#pragma once

#include <chrono>
#include <iostream>

using namespace std::chrono;

namespace remora {
class WatchDogTimer {

	duration<int, std::ratio<1>> _duration;
	time_point<system_clock> _start;

  public:
	WatchDogTimer(duration<int, std::ratio<1>> dur) : _duration(dur) {
		this->ping();
	}

	void ping() {
		_start = system_clock::now();
	}

	bool timedOut() {
		time_point<system_clock> now = system_clock::now();
		return now > (_start + _duration);
	}
};

} // namespace remora
