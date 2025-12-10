#include <gtest/gtest.h>
#include <remora/i2c.h>

// fyi: Jetson uses /dev/i2c-1 for real devices, but /dev/i2c-0 exists on all linux computers
// (vm or not). Right now we're just making sure the proper exceptions are thrown, testing
// connectivity with SIU will come later, so we're using i2c-0 to make sure we can still run these
// tests when developing in a VM

#define DEV_FILE "/dev/i2c-0"

TEST(I2C, NoExceptionOnValidFilenames) {
	remora::I2CDevice i2c(DEV_FILE, 0x00);
	ASSERT_NO_THROW(i2c.openFile());
}

TEST(I2C, ThrowsExceptionOnBadFile) {
	remora::I2CDevice i2c("bad file name", 0x00);
	ASSERT_THROW(i2c.openFile(), remora::I2CFileError);
}

TEST(I2C, ThrowsExceptionOnBadRead) {
	remora::I2CDevice i2c(DEV_FILE, 0x00);
	i2c.openFile();
	ASSERT_THROW(i2c.readRegister<1>(0x00), remora::I2CFileError);
}

TEST(I2C, NoExceptionOnSetDeviceAdress) {
	remora::I2CDevice i2c(DEV_FILE, 0x00);
	i2c.openFile();
	ASSERT_NO_THROW(i2c.setDeviceAddress(0x30));
}

int main(int argc, char **argv) {
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}