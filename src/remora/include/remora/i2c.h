#pragma once

#include <array>
#include <errno.h>
#include <exception>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <remora/remora.h>
#include <ros/ros.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace remora {

class I2CFileError : public RemoraException {
	using RemoraException::RemoraException;
};

template <std::size_t N> using i2c_buffer = std::array<uint8_t, N>;

/**
 * An I2C device file wrapper. It locks the device file when reading
 * and writing, so this can be used in more than one node at the same time. I personally prefer this
 * because it removes a single point of failure when using one node to perform all the communication
 * with the SIU.
 */
class I2CDevice {
  private:
	int fileDesc;
	std::string filename;
	uint8_t devAddr;

	template <std::size_t N> inline bool _write(i2c_buffer<N> &buf) {
		return write(this->fileDesc, reinterpret_cast<uint8_t *>(&(buf)), N) == N;
	}

	template <std::size_t N> inline bool _read(i2c_buffer<N> &buf) {
		return read(this->fileDesc, reinterpret_cast<uint8_t *>(&(buf)), N) == N;
	}

	void _lock() {
		if (flock(this->fileDesc, LOCK_EX) < 0) {
			throw I2CFileError("failed to lock I2C file");
		}
	}

	void _unlock() {
		if (flock(this->fileDesc, LOCK_UN) < 0) {
			throw I2CFileError("failed to unlock I2C file");
		}
	}

  public:
	I2CDevice(std::string filename, uint8_t devAddr) : filename(filename), devAddr(devAddr) {}

	void openFile() {
		fileDesc = open(this->filename.c_str(), O_RDWR, 0644);
		if (fileDesc <= 0) {
			throw I2CFileError("failed to open I2C device file: " + this->filename);
		}

		this->setDeviceAddress(devAddr);
	}

	template <std::size_t N> i2c_buffer<N> readRegister(uint8_t reg) {
		i2c_buffer<1> wr_buf = {reg};
		i2c_buffer<N> rd_buf;

		this->_lock();
		this->_write(wr_buf);
		this->_read(rd_buf);
		this->_unlock();

		return rd_buf;
	}

	void setDeviceAddress(uint8_t newAddr) {

		this->_lock();
		if (ioctl(this->fileDesc, I2C_SLAVE, newAddr) < 0)
			throw I2CFileError("failed to set new address");
		this->_unlock();
		this->devAddr = newAddr;
	}

	~I2CDevice() {
		close(fileDesc);
	}
};
} // namespace remora
