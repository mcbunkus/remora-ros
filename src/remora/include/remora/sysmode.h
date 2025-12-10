/**
 * The file defines the SystemManager class, which is basically a bit field with
 * a couple of extra methods. The benefit of a bit field is it is easy to
 * compose multiple booleans into one value. This way more than one state can be
 * "on" at a time, and makes it easier to check which ones are on. Likewise this
 * makes it easier to save, since a bit field is actually just an int.
 *
 * SystemManager inherits from the builtin bitset class, and adds a save method
 * which saves the current modes as an unsigned long to a hardcoded file. That
 * way the current mode persists if the program gets interrupted somehow.
 */

#pragma once

#include "remora/remora.h"
#include <bitset>
#include <boost/filesystem.hpp>
#include <errno.h>
#include <fcntl.h>
#include <mutex>
#include <ros/ros.h>
#include <string>
#include <sys/file.h>
#include <unistd.h>

constexpr size_t SIZE = sizeof(uint64_t);

namespace remora {

class SysModeException : public RemoraException {
	using RemoraException::RemoraException;
};

std::string sysManFile = remora::REMORA_HOME + "/sys.mode";

enum RunMode { Docked, RTL, SearchCapture, Loiter, Avoid, Waypoint, CrashedStuck, NightMode };

class SystemMode : public std::bitset<64> {

	int __file; // system management file descriptor

	inline void __fdIsValidCheck() {
		if (fcntl(this->__file, F_GETFD) == -1 || errno == EBADF)
			throw SysModeException("system management file descriptor is not valid: " + std::string(strerror(errno)));
	}

	inline void __unlock() {
		int rc = lockf(this->__file, F_ULOCK, 0);
		if (rc != 0)
			throw SysModeException("unable to unlock the system management file: " + std::string(strerror(errno)));
	}

	inline void __lock() {
		int rc = lockf(this->__file, F_LOCK, 0);
		if (rc != 0)
			throw SysModeException("unable to lock system management file: " + std::string(strerror(errno)));
	}

	// read the run mode from the file when a system manager instance is created
	void __readSysFile() {

		this->__fdIsValidCheck();
		this->__lock();

		uint64_t fileData;
		lseek(this->__file, 0, SEEK_SET);
		if (read(this->__file, &fileData, 1) < 0) {
			this->__unlock();
			throw SysModeException("could not read system management file: " + std::string(strerror(errno)));
		}

		// now actually save the data to self
		for (size_t i = 0; i < SIZE; i++) {
			(*this)[i] = fileData & (1 << i);
		}

		this->__unlock();
	}

  public:
	SystemMode() {
		// This makes sure that the .remora directory exists before trying to read
		// and write from the sys file in it.
		boost::filesystem::create_directories(remora::REMORA_HOME);

		// open the system management file in read/write mode, creating it if
		// necessary. S_IROTH | S_IWOTH means user can read/write, but everyone else
		// can only read
		__file = open(sysManFile.c_str(), O_RDWR | O_CREAT, 0644);

		this->__fdIsValidCheck();
		this->__readSysFile();
	}

	SystemMode(const std::string filename) {
		// This makes sure that the .remora directory exists before trying to read
		// and write from the sys file in it.
		boost::filesystem::create_directories(remora::REMORA_HOME);
		const std::string path = remora::REMORA_HOME + filename;

		// open the system management file in read/write mode, creating it if
		// necessary.
		__file = open(path.c_str(), O_RDWR | O_CREAT, 0644);

		this->__fdIsValidCheck();
		this->__readSysFile();
	}

	// flock() prevents other processes (i.e other nodes) from trying to
	// read/write from the system management file. This prevents race conditions
	void save() {

		this->__fdIsValidCheck();
		this->__lock();

		uint64_t mode = this->to_ulong();
		lseek(this->__file, 0, SEEK_SET);

		if (write(this->__file, &mode, sizeof(uint64_t)) < 0) {
			ROS_ERROR("could not write to system management file -> %s", strerror(errno));
		}

		this->__unlock();
	}

	// Modified save methods that acts like .set but saves it at the same time
	void save(size_t index, bool value = true) {
		this->set(index, value);
		this->save();
	}

	// Re-read the the system management file and update self
	void update() {
		this->__readSysFile();
	}

	// Make it more convenient to check if a bit is set or not
	bool operator==(size_t position) {
		return this->test(position);
	}
	bool operator!=(size_t position) {
		return !this->test(position);
	}

	~SystemMode() {
		close(this->__file);
	}
}; // namespace remora

} // namespace remora
