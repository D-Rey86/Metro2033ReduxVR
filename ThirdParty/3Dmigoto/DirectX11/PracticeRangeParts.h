#pragma once

namespace PracticeRange {

enum class AttachmentSlot { Feed, Rail, Sight, Muzzle, Laser, Stock, Receiver, Barrel, Pivot, Tank, Battery, Bell, Handle };

struct Attachment {
    const char* label;
    int weapon;
    unsigned short entity;
    unsigned config;
    unsigned table;
    AttachmentSlot slot;
    unsigned short companion;
    bool installedByDefault;
};

constexpr Attachment Attachments[] = {
    {"STANDARD MAGAZINE", 0, 13732, 0x76e6b55a, 0xaa85e0, AttachmentSlot::Feed, 0, true},
    {"EXTENDED MAGAZINE", 0, 13733, 0x4f7286df, 0xaa85e0, AttachmentSlot::Feed, 0, false},
    {"OPTIC RAIL", 0, 13734, 0xcf440776, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 0, 13735, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 0, 13736, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 0, 13737, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"SUPPRESSOR", 0, 13738, 0x1b49735, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 0, 13739, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 0, 13740, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"STANDARD MAGAZINE", 1, 13741, 0x76e6b55a, 0xaa85e0, AttachmentSlot::Feed, 0, true},
    {"EXTENDED MAGAZINE", 1, 13742, 0x4f7286df, 0xaa85e0, AttachmentSlot::Feed, 0, false},
    {"OPTIC RAIL", 1, 13743, 0xcf440776, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 1, 13744, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 1, 13745, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 1, 13746, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"SUPPRESSOR", 1, 13747, 0xd1e3d40, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 1, 13748, 0xed48bba9, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"2X SCOPE", 2, 13749, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 2, 13750, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 2, 13751, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"SUPPRESSOR", 2, 13752, 0x1b49735, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 2, 13753, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 2, 13754, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"OPTIC RAIL", 3, 13755, 0x49bf8626, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 3, 13756, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 3, 13757, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 3, 13758, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"SUPPRESSOR", 3, 13759, 0x9725d7fa, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 3, 13760, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 3, 13761, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"STANDARD STOCK", 4, 13762, 0xa9d3bb8a, 0xaa85e0, AttachmentSlot::Stock, 0, true},
    {"SHOULDER STOCK", 4, 13763, 0xf1565dc7, 0xaa85e0, AttachmentSlot::Stock, 0, false},
    {"OPTIC RAIL", 4, 13764, 0xd67646db, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 4, 13765, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 4, 13766, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 4, 13767, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"SUPPRESSOR", 4, 13768, 0x1b49735, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 4, 13769, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 4, 13770, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"COOLING JACKET", 4, 13771, 0x14b0402b, 0xaa85e0, AttachmentSlot::Receiver, 0, false},
    {"PISTOL GRIP", 5, 13772, 0x6e7242cf, 0xaa85e0, AttachmentSlot::Stock, 0, true},
    {"SHOULDER STOCK", 5, 13773, 0x6647fa04, 0xaa85e0, AttachmentSlot::Stock, 0, false},
    {"OPTIC RAIL", 5, 13774, 0xd67646db, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 5, 13775, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"COMPACT REFLEX SIGHT", 5, 13776, 0x1d8f9dd5, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 5, 13777, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"LONG BARREL", 5, 13778, 0x33a16665, 0xaa85e0, AttachmentSlot::Barrel, 0, false},
    {"SUPPRESSOR", 5, 13779, 0x6388322e, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 5, 13780, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 5, 13781, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"CYLINDER PIVOT", 5, 13782, 0xfa62fb, 0xaa85e0, AttachmentSlot::Pivot, 0, true},
    {"SHORT STOCK", 6, 13783, 0x52e17c03, 0xaa85e0, AttachmentSlot::Stock, 0, true},
    {"FULL STOCK", 6, 13784, 0x2954bd4d, 0xaa85e0, AttachmentSlot::Stock, 0, false},
    {"FOLDING STOCK", 6, 13785, 0x442ad5c9, 0xaa85e0, AttachmentSlot::Stock, 0, false},
    {"LONG BARREL", 6, 13786, 0x59d6656f, 0xaa85e0, AttachmentSlot::Barrel, 0, false},
    {"QUAD BARREL", 6, 13787, 0x761c9ee4, 0xaa85e0, AttachmentSlot::Barrel, 13844, false},
    {"SUPPRESSOR", 6, 13788, 0x8c5ab1f3, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 6, 13789, 0x887dff27, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    // The Shambler rig has no stock socket. Leave the removed entity IDs reserved.
    {"OPTIC RAIL", 7, 13792, 0xcf440776, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"REFLEX SIGHT", 7, 13793, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 7, 13794, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"LONG BARREL", 7, 13795, 0xedbaa894, 0xaa85e0, AttachmentSlot::Barrel, 0, false},
    {"SUPPRESSOR", 7, 13796, 0xc19fdfe4, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"COMPACT SUPPRESSOR", 7, 13797, 0xd2c2de64, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 7, 13798, 0x887dff27, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"AMMO BOX", 9, 13799, 0xdd9d5eb, 0xaa85e0, AttachmentSlot::Feed, 0, true},
    {"AUTOMATIC FIRE", 9, 13800, 0x3f3b57ec, 0xaa85e0, AttachmentSlot::Receiver, 0, false},
    {"COMPENSATOR", 9, 13801, 0x6d213aca, 0xaa85e0, AttachmentSlot::Muzzle, 0, false},
    {"RED LASER", 9, 13802, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 9, 13803, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"STANDARD AIR TANK", 10, 13804, 0x66f99440, 0xaa85e0, AttachmentSlot::Tank, 0, true},
    {"UPGRADED AIR TANK", 10, 13805, 0x42f15e29, 0xaa85e0, AttachmentSlot::Tank, 0, false},
    {"OPTIC RAIL", 10, 13806, 0xd67646db, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 10, 13807, 0xf3da7a78, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"REFLEX SIGHT", 10, 13808, 0x86a5a38e, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 10, 13809, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"RED LASER", 10, 13810, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 10, 13811, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"STANDARD AIR TANK", 11, 13812, 0xa6359d08, 0xaa85e0, AttachmentSlot::Tank, 0, true},
    {"UPGRADED AIR TANK", 11, 13813, 0x69bb4240, 0xaa85e0, AttachmentSlot::Tank, 0, false},
    {"OPTIC RAIL", 11, 13814, 0xd67646db, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"2X SCOPE", 11, 13815, 0x665b2889, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 11, 13816, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"RED LASER", 11, 13817, 0x8fb8d996, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 11, 13818, 0x27d7d003, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"BATTERY", 12, 13819, 0x8eff4650, 0xaa85e0, AttachmentSlot::Battery, 0, true},
    {"CAPACITOR", 12, 13820, 0xeeab07e3, 0xaa85e0, AttachmentSlot::Receiver, 0, false},
    {"OPTIC RAIL", 12, 13821, 0x414ac3fd, 0xaa85e0, AttachmentSlot::Rail, 0, false},
    {"4X SCOPE", 12, 13822, 0x47a5a1b1, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"COMPACT REFLEX SIGHT", 12, 13823, 0x1d8f9dd5, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"NIGHT VISION SIGHT", 12, 13841, 0x37008456, 0xaa85e0, AttachmentSlot::Sight, 0, false},
    {"RED LASER", 12, 13842, 0xffaf0f23, 0xaab4c0, AttachmentSlot::Laser, 0, false},
    {"GREEN LASER", 12, 13843, 0xf25adf4a, 0xaab4c0, AttachmentSlot::Laser, 0, false},
};

constexpr int AttachmentCount = sizeof(Attachments) / sizeof(*Attachments);

}

