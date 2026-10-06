#include "metro_sim_driver/Control.h"
#include <cstdlib>
#include <limits>
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    metro_sim::Control c(42);
    CHECK(c.Read(0).buttons == 0);
    CHECK(!c.Apply("set 41 1 500 1 1 0 0", 100));
    CHECK(!c.Apply("set 42 0 500 1 1 0 0", 100));
    CHECK(!c.Apply("set 42 1 1001 1 1 0 0", 100));
    CHECK(!c.Apply("set 42 1 0 1 1 0 0", 100));
    CHECK(!c.Apply("set 42 1 500 16 1 0 0", 100));
    CHECK(!c.Apply("set 42 1 500 1 nan 0 0", 100));
    CHECK(!c.Apply("set 42 1 500 1 1 1.1 0", 100));
    CHECK(!c.Apply("set 42 1 500 1 1 0 -1.1", 100));
    CHECK(!c.Apply("set 42 1 500 1 1 0 0 garbage", 100));
    CHECK(c.Sequence() == 0);
    CHECK(c.Apply("set 42 1 500 15 1 -1 1", 100));
    CHECK(c.Read(599).buttons == 15);
    CHECK(c.Read(599).trigger == 1 && c.Read(599).x == -1 && c.Read(599).y == 1);
    CHECK(c.Read(600).buttons == 0 && c.Read(600).trigger == 0);
    CHECK(!c.Apply("set 42 1 500 15 1 -1 1", 700));
    CHECK(c.Read(700).buttons == 0);
    CHECK(c.Apply("set 42 2 1000 1 0.5 0 0", 700));
    CHECK(!c.Apply("set 42 3 500 1 2 0 0", 701));
    CHECK(c.Read(701).trigger == 0.5f && c.Sequence() == 2);
    CHECK(c.Apply("set 42 3 1 0 0 0 0", 702));
    CHECK(c.Read(702).buttons == 0 && c.Read(702).trigger == 0);
    CHECK(!c.ReadPose(702).valid);
    CHECK(!c.Apply("pose 41 4 500 .05 -.66 -.18 0",702));
    CHECK(!c.Apply("pose 42 3 500 .05 -.66 -.18 0",702));
    CHECK(!c.Apply("pose 42 4 1001 .05 -.66 -.18 0",702));
    CHECK(!c.Apply("pose 42 4 0 .05 -.66 -.18 0",702));
    CHECK(!c.Apply("pose 42 4 500 nan -.66 -.18 0",702));
    CHECK(!c.Apply("pose 42 4 500 .05 inf -.18 0",702));
    CHECK(!c.Apply("pose 42 4 500 .05 -.66 -2.1 0",702));
    CHECK(!c.Apply("pose 42 4 500 .05 -.66 -.18 3.2",702));
    CHECK(!c.Apply("pose 42 4 500 .05 -.66 -.18 0 extra",702));
    CHECK(c.Sequence()==3&&!c.ReadPose(702).valid);
    CHECK(c.Apply("pose 42 4 500 .05 -.66 -.18 .4",702));
    CHECK(c.ReadPose(1201).valid&&c.ReadPose(1201).x==.05f&&c.ReadPose(1201).yaw==.4f);
    CHECK(!c.ReadPose(1202).valid);
    CHECK(!c.Apply("set 42 4 500 4 0 0 0",703));
    CHECK(c.Apply("set 42 5 100 4 0 0 0",703));
    CHECK(c.Read(802).buttons==4&&c.ReadPose(802).valid);
    CHECK(c.Read(803).buttons==0&&c.ReadPose(803).valid);
    CHECK(c.Apply("pose 42 6 1 0 0 0 0",900));
    CHECK(c.ReadPose(900).valid&&!c.ReadPose(901).valid);
    CHECK(!c.Apply("pose6 41 7 500 0 0 0 0 0 -1.5",901));
    CHECK(!c.Apply("pose6 42 6 500 0 0 0 0 0 -1.5",901));
    CHECK(!c.Apply("pose6 42 7 1001 0 0 0 0 0 -1.5",901));
    CHECK(!c.Apply("pose6 42 7 500 0 0 0 0 nan -1.5",901));
    CHECK(!c.Apply("pose6 42 7 500 0 0 0 0 0 -3.2",901));
    CHECK(!c.Apply("pose6 42 7 500 0 0 0 0 0 -1.5 extra",901));
    CHECK(c.Sequence()==6);
    CHECK(c.Apply("pose6 42 7 500 .2 -.3 -.4 .5 .25 -1.5",901));
    CHECK(c.ReadPose(1400).roll==-1.5f&&c.ReadPose(1400).pitch==.25f);
    CHECK(!c.ReadPose(1401).valid);
    CHECK(c.Apply("pose 42 8 500 .2 -.3 -.4 .5",1401));
    CHECK(c.ReadPose(1401).pitch==0&&c.ReadPose(1401).roll==0);
    puts("PASS: input/pose session, replay, bounds, finite and expiry gates; independent leases");
}
