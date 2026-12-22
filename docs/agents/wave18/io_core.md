# Wave 18 – io_core

Owned files (touch nothing else): src/pinball/pbinit.cpp, src/pinball/pbtblapi.cpp, src/supt/crypt.cpp, src/toolbox2/tbbfile.cpp, src/toolbox2/tbbmpread.cpp, src/toolbox2/tbpacked.cpp, src/toolbox2/tbsound.cpp, src/toolbox2/tbspans.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/toolbox2/tbpacked.cpp 0x00457f30 0.994 equiv TBFile::ReadPacked   permuter dist 5.99 -> 5.99
    src/toolbox2/tbbfile.cpp 0x0044d8b0 0.978 wip TBBFile::FindChunk   permuter dist 21.79 -> 21.79
    src/supt/crypt.cpp 0x0042c480 0.965 wip CryptRead   permuter dist 35.46 -> 35.46
    src/toolbox2/tbsound.cpp 0x0044c950 0.954 wip TBSoundDeviceDirectStream::Play   permuter dist 46.59 -> 46.59
    src/toolbox2/tbbmpread.cpp 0x0044ed20 0.943 wip TBReadRawBitmap   permuter dist 56.88 -> 56.88
    src/toolbox2/tbbmpread.cpp 0x0044e420 0.930 wip TBBitmapTable::ReadFormat1   permuter dist 70.46 -> 68.57
    src/pinball/pbtblapi.cpp 0x00424fa0 0.922 wip PBRaft_Event   permuter dist 78.40 -> 78.40
    src/toolbox2/tbsound.cpp 0x0044b0b0 0.919 wip TBSoundDeviceDirect::Play   permuter dist 81.71 -> 81.02
    src/pinball/pbinit.cpp 0x00426e90 0.876 wip PBInit_BonusCountDown   permuter dist 124.69 -> 122.85
    src/pinball/pbinit.cpp 0x00426cf0 0.851 equiv PBInit_EndBall   permuter dist 149.58 -> 132.01
    src/pinball/pbinit.cpp 0x00427fd0 0.839 wip PBInit_SetTableMusic   permuter dist 161.23 -> 161.23
    src/pinball/pbtblapi.cpp 0x00425a40 0.832 wip PBApi_NewGame   permuter dist 168.70 -> 168.69
    src/toolbox2/tbspans.cpp 0x00447180 0.566 wip TBBuffer::DrawSpans   permuter dist 434.74 -> 257.19
