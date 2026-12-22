# Wave 18 – physics

Owned files (touch nothing else): src/pinball/pb3d.cpp, src/pinball/pbflip.cpp, src/pinball/pbgrid.cpp, src/pinball/pbmap.cpp, src/pinball/pbphys.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/pinball/pbgrid.cpp 0x00406c80 0.984 wip ClosestPoints   permuter dist 16.52 -> 16.52
    src/pinball/pb3d.cpp 0x00403820 0.974 wip PointInPolygon   permuter dist 26.19 -> 26.19
    src/pinball/pb3d.cpp 0x00401830 0.966 wip PBCamera::SetPos   permuter dist 33.88 -> 33.88
    src/pinball/pb3d.cpp 0x00401a10 0.966 wip PBCamera::SetTarget   permuter dist 33.88 -> 33.88
    src/pinball/pb3d.cpp 0x00401bf0 0.960 wip PBCamera::Zoom   permuter dist 39.84 -> 39.84
    src/pinball/pb3d.cpp 0x00403320 0.958 wip PBCollision::Resolve   permuter dist 42.15 -> 42.15
    src/pinball/pbmap.cpp 0x0042f1e0 0.958 wip PBMap::DrawCircle   permuter dist 42.36 -> 42.36
    src/pinball/pbflip.cpp 0x00404830 0.930 wip NewFlipper   permuter dist 69.74 -> 56.67
    src/pinball/pb3d.cpp 0x00402eb0 0.915 wip DrawBall   permuter dist 84.87 -> 84.87
    src/pinball/pbgrid.cpp 0x004071b0 0.913 wip GridCheckBall   permuter dist 87.29 -> 87.29
    src/pinball/pbphys.cpp 0x00407fc0 0.910 wip FollowWire   permuter dist 90.57 -> 90.57
    src/pinball/pbgrid.cpp 0x00407740 0.852 wip PBBall::GridCheck   permuter dist 148.49 -> 138.36
    src/pinball/pbflip.cpp 0x00406510 0.780 wip SegmentsCross   permuter dist 219.93 -> 194.68
