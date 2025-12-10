
/**
 * The SerialPort class allows several nodes to safely access the same serial port. The issue here
 * is that nodes are separate processes, meaning that not only are they separate threads, they don't
 * access the same shared memory. This means that some nodes might try to write to the serial port
 * at the same time,  which means they'll overwrite half of each other's messages, and the device on
 * the other end will get a garbled mess. And because processes don't share the same memory, using
 * regular mutexes won't work. SerialPort gets around this by locking access to the serial port file
 * with flock().
 *
 * Once a SerialPort object in one node tries to read/write to a serial port, it will lock
 * access to the serial port's file. This means that all other nodes will have to wait their
 * turn. Once the first node unlocks the file, the next node can do their own reading/writing, and
 * so on. The benefit of this scheme is it eliminates the need to have one node that can talk to the
 * serial port. This would require nodes to talk to the serial communication node just to talk to
 * the serial device.
 */

#pragma once

#include <errno.h>
#include <ros/ros.h>
#include <sys/file.h>
#include <termios.h>

using byte = uint8_t;

namespace remora {

/**
 * @brief Used to access a serial port from multiple processes without race conditions.
 */
class SerialPort {
  private:
	int __portFileDesc;				// file descriptor from calling open()
	struct termios __tty;			// required for configuring the uart stuff

	void __configureTermios(speed_t baudrate) {
		// Configuring the UART settings
		__tty.c_cflag &= ~PARENB;				  // disable parity
		__tty.c_cflag &= ~CSTOPB;				  // use only one stop bit
		__tty.c_cflag |= CS8;					  // we are using 8 bits per transmission
		__tty.c_cflag &= ~CRTSCTS;				  // Disable RTS/CTS hardware flow control
		__tty.c_cflag |= CREAD | CLOCAL;		  // Turn on READ & ignore ctrl lines (CLOCAL = 1)
		__tty.c_lflag &= ~ICANON;				  // disables newline char termination
		__tty.c_lflag &= ~ISIG;					  // Disable interpretation of INTR, QUIT and SUSP
		__tty.c_iflag &= ~(IXON | IXOFF | IXANY); // Turn off s/w flow ctrl

		__tty.c_oflag &=
			~OPOST; // Prevent special interpretation of output bytes (e.g. newline chars)
		__tty.c_oflag &= ~ONLCR; // Prevent conversion of newline to carriage return/line feed
		__tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR |
						   ICRNL); // Disable any special handling of received bytes

		// Wait for up to 1s (10 deciseconds), returning as soon as any data is received.
		__tty.c_cc[VTIME] = 10;
		__tty.c_cc[VMIN] = 0;

		// Set in/out baud rate
		cfsetispeed(&__tty, baudrate);
		cfsetospeed(&__tty, baudrate);

		// Save tty settings, also checking for error
		if (tcsetattr(__portFileDesc, TCSANOW, &__tty) != 0) {
			ROS_DEBUG("error %i from tcsetattr: %s", errno, strerror(errno));
		}
	}

  public:
	/**
	 * @brief Create a new instance of a SerialPort, given the port file's name and a baudrate.
	 *
	 * The termios header file provides some constants you can use to define the baudrate for this
	 * class. It's already imported into serialport.h, and they start with B. For instance, if you
	 * want a baudrate of 9600, use "B9600".
	 *
	 * @param port The name of the port, e.g "/dev/ttyACM0" or "/dev/ttyTHS1" on the Jetson
	 * @param baudrate The baud rate you want to use (best to use constants defined by termios.h)
	 */
	SerialPort(const char *port, speed_t baudrate) {
		__portFileDesc = open(port, O_RDWR, 0644);
		if (__portFileDesc < 0) {
			ROS_ERROR("unable to open serial port at '%s' -> %s", port, strerror(errno));
			return;
		}

		if (tcgetattr(__portFileDesc, &__tty) != 0) {
			ROS_DEBUG("error code %i from tcgetattr -> %s", errno, strerror(errno));
			return;
		}

		__configureTermios(baudrate);
	}

	/**
	 * @brief Perform a simple read from the port
	 *
	 * @return The data as an array of bytes. The way you use the data is on a use by use case
	 */
    template <int R>
	std::array<byte, R> readFromPort() {
		std::array<byte, R> output = {0};

		// flock is blocking, so it will wait until file is free
		if (flock(__portFileDesc, LOCK_EX) == -1) {
			ROS_ERROR("locking serial port failed with code %i -> %s", errno, strerror(errno));
			return output;
		}

		if (read(__portFileDesc, reinterpret_cast<void *>(&output), output.size()) == -1) {
			ROS_ERROR("error code %d reading serial port -> %s", errno, strerror(errno));
		}

		// Now we can unlock the file
		if (flock(__portFileDesc, LOCK_UN) == -1) {
			ROS_ERROR("unlocking serial port failed with code %i -> %s", errno, strerror(errno));
		}
		return output;
	}

	/**
	 * @brief Perform a simple write to the port
	 *
	 * @param data The data you wish to send to the serial device. Data must be sent as a stream of
	 * bytes, so make sure you place the bytes in the correct order in the array
	 *
	 * @return The number of bytes written to the port
	 */
    template<int N>
	ssize_t writeToPort(std::array<byte, N> &data) {

		// flock is blocking, so it will wait until file is free
		if (flock(__portFileDesc, LOCK_EX) == -1) {
			ROS_ERROR("locking serial port failed with code %i -> %s", errno, strerror(errno));
			return -1;
		}

		ssize_t nbytes = write(__portFileDesc, reinterpret_cast<void *>(data), N);

		// Now we can unlock the file
		if (flock(__portFileDesc, LOCK_UN) == -1) {
			ROS_ERROR("unlocking serial port failed with code %i -> %s", errno, strerror(errno));
			return -1;
		}

		if (nbytes == -1) {
			ROS_ERROR("failed to write to serial port %i -> %s", errno, strerror(errno));
		}
		return nbytes;
	}

	/**
	 * @brief Write to the serial port and then read from it
	 *
	 * @param data The data you wish to send to the serial device. Data must be sent as a stream of
	 * bytes, so make sure you place the bytes in the correct order in the array
	 *
	 * @return The data as an array of bytes. The way you use the data is on a use by use case
	 */
    template<std::size_t W, std::size_t R>
	std::array<byte, R> writeThenRead(std::array<byte, W> data) {
		std::array<byte, R> output = {0};

		// flock is blocking, so it will wait until file is free
		if (flock(__portFileDesc, LOCK_EX) == -1) {
			ROS_ERROR("locking serial port failed with code %i -> %s", errno, strerror(errno));
			return output;
		}

		ssize_t nbytes = write(__portFileDesc, reinterpret_cast<void *>(&data), W);

		if (nbytes == -1) {
			ROS_ERROR("failed to write to serial port %i -> %s", errno, strerror(errno));
		} else if (read(__portFileDesc, reinterpret_cast<void *>(&output), output.size()) == -1) {
			ROS_ERROR("error code %d reading serial port -> %s", errno, strerror(errno));
		}

		// Now we can unlock the file
		if (flock(__portFileDesc, LOCK_UN) == -1) {
			ROS_ERROR("unlocking serial port failed with code %i -> %s", errno, strerror(errno));
		}
		return output;
	}

	~SerialPort() {
		if (flock(__portFileDesc, LOCK_UN) == -1) {
			ROS_ERROR("unlocking serial port failed with code %i -> %s", errno, strerror(errno));
		}
		close(__portFileDesc);
	}
};

};