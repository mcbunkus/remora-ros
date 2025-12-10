#pragma once

#include <chrono>
#include <map>
#include <ros/ros.h>

using namespace std::chrono;

// This will prevent delta T from growing too large, in case the controller hasn't been called in a
// long time
constexpr double DT_TIMEOUT_PRIMER = 1000.0;
constexpr double I_CLAMP_GAIN = 0.1; // for preventing I term from growing too large

namespace remora {

class PID {

	double _kp, _ki, _kd; // controller gains
	double _setpoint;	  // target for controller
	double _errp;		  // previous error from last call
	double _iterm;		  // previous I term, needed to accumulate
	double _omin, _omax;  // set limits on the output (min and max output)

	time_point<high_resolution_clock> _dtStart;

	double _deltaTime() {
		time_point<high_resolution_clock> now = high_resolution_clock::now();
		double dt = duration<double, std::milli>(now - _dtStart).count();
		if (dt > DT_TIMEOUT_PRIMER)
			dt = DT_TIMEOUT_PRIMER;
		_dtStart = now;
		return dt;
	}

  public:
	PID(double setpoint, double kp, double ki, double kd, double omin, double omax)
		: _setpoint(setpoint), _kp(kp), _ki(ki), _kd(kd), _omin(omin), _omax(omax) {}

	PID(std::map<std::string, double> parms) {
		_setpoint = parms["setpoint"];
		_kp = parms.at("kp");
		_ki = parms.at("ki");
		_kd = parms.at("kd");
		_omin = parms.at("min_output");
		_omax = parms.at("max_output");
	}

	double operator()(double input) {
		double dt = _deltaTime();

		double _err = _setpoint - input;
		_iterm += _err * dt;
		double dterm = (_err - _errp) / dt;

		if (_iterm > _omax * I_CLAMP_GAIN)
			_iterm = _omax * I_CLAMP_GAIN;
		else if (_iterm < _omin * I_CLAMP_GAIN)
			_iterm = _omin * I_CLAMP_GAIN;

		double output = _kp * _err + _ki * _iterm + _kd * dterm;

		// this is to prevent the output from going crazy
		if (output > _omax)
			output = _omax;
		else if (output < _omin)
			output = _omin;

		_errp = _err;

		return output;
	}
};

} // namespace remora