#include <gtest/gtest.h>
#include <remora/sysmode.h>
#include <vector>

// Have one SysMode instance update the fields and another read the file afterwards. They should be the same.
TEST(SYS_MODE, SaveState) {
    remora::SystemMode sysmode1("testing.bin");
    sysmode1.reset();
    sysmode1.set(remora::CrashedStuck);
    sysmode1.set(remora::Loiter);
    sysmode1.save();
    remora::SystemMode sysmode2("testing.bin");
    EXPECT_TRUE(sysmode1.to_ulong() == sysmode2.to_ulong());

}


int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}